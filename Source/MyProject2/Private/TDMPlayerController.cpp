// Copyright Epic Games, Inc. All Rights Reserved.

#include "TDMPlayerController.h"
#include "Blueprint/UserWidget.h"
#include "UObject/ConstructorHelpers.h"
#include "InputMappingContext.h"
#include "TDMPlayerState.h"
#include "TDMGameState.h"
#include "RateLimiterComponent.h"
#include "MyProject2.h"
#include "CombatCharacter.h"

// ─────────────────────────────────────────────────────────────────────────────
// Rate-limit configuration for Server_AddKill
// Bucket holds up to 3 tokens (burst allowance) and refills at 0.5 tokens/s
// i.e. one kill every ~2 seconds at sustained rate, with a small burst window.
// ─────────────────────────────────────────────────────────────────────────────
static constexpr float KillRateMax    = 3.f;   // max burst
static constexpr float KillRefillRate = 0.5f;  // tokens per second

ATDMPlayerController::ATDMPlayerController()
{
    // Load Scoreboard widget class
    static ConstructorHelpers::FClassFinder<UUserWidget> ScoreboardWidgetOb(
        TEXT("/Game/ThirdPerson/Blueprints/WBP_Scoreboard.WBP_Scoreboard_C"));
    if (ScoreboardWidgetOb.Class != nullptr)
    {
        ScoreboardWidgetClass = ScoreboardWidgetOb.Class;
    }

    // Load Default Input Mapping Context
    static ConstructorHelpers::FObjectFinder<UInputMappingContext> DefaultIMCOb(
        TEXT("/Game/Input/IMC_Default.IMC_Default"));
    if (DefaultIMCOb.Succeeded())
    {
        DefaultMappingContexts.Add(DefaultIMCOb.Object);
    }

    // Load MouseLook Input Mapping Context
    static ConstructorHelpers::FObjectFinder<UInputMappingContext> MouseLookIMCOb(
        TEXT("/Game/Input/IMC_MouseLook.IMC_MouseLook"));
    if (MouseLookIMCOb.Succeeded())
    {
        MobileExcludedMappingContexts.Add(MouseLookIMCOb.Object);
    }

    // Create the rate-limiter component with the correct U-prefixed type
    RateLimiter = CreateDefaultSubobject<URateLimiterComponent>(TEXT("RateLimiter"));
}

void ATDMPlayerController::BeginPlayingState()
{
    Super::BeginPlayingState();

    if (IsLocalPlayerController())
    {
        if (ScoreboardWidgetClass)
        {
            ScoreboardWidget = CreateWidget<UUserWidget>(this, ScoreboardWidgetClass);
            if (ScoreboardWidget)
            {
                ScoreboardWidget->AddToViewport();
            }
        }
    }
}

void ATDMPlayerController::SetupInputComponent()
{
    Super::SetupInputComponent();

    if (InputComponent)
    {
        InputComponent->BindKey(EKeys::K, IE_Pressed, this, &ATDMPlayerController::RequestAddKill);
    }
}

void ATDMPlayerController::RequestAddKill()
{
    if (HasAuthority())
    {
        ATDMPlayerState* KillerState = GetPlayerState<ATDMPlayerState>();
        if (!KillerState) return;

        ATDMGameState* TDMGameState = GetWorld()->GetGameState<ATDMGameState>();
        if (!TDMGameState) return;

        UE_LOG(LogTemp, Warning, TEXT("Simulate Kill: Killer %s (Team %d)"),
            *KillerState->GetPlayerName(), KillerState->TeamId);

        // Find a victim from the opposing team
        ATDMPlayerState* VictimState = nullptr;
        for (APlayerState* PS : TDMGameState->PlayerArray)
        {
            ATDMPlayerState* TargetPS = Cast<ATDMPlayerState>(PS);
            if (TargetPS)
            {
                UE_LOG(LogTemp, Warning, TEXT("  Checking candidate: %s (Team %d)"),
                    *TargetPS->GetPlayerName(), TargetPS->TeamId);
                if (TargetPS != KillerState && TargetPS->TeamId != KillerState->TeamId)
                {
                    if (!VictimState)
                    {
                        VictimState = TargetPS;
                    }
                }
            }
        }

        // Increment killer stats
        KillerState->Kills++;
        KillerState->OnRep_Kills();

        // Increment team score
        if (TDMGameState->TeamScores.IsValidIndex(KillerState->TeamId))
        {
            TDMGameState->TeamScores[KillerState->TeamId]++;
            TDMGameState->OnRep_TeamScores();
        }

        // If an opposing player exists, record their death
        if (VictimState)
        {
            UE_LOG(LogTemp, Warning, TEXT("  Found Victim: %s (Team %d) -> Incrementing Deaths"),
                *VictimState->GetPlayerName(), VictimState->TeamId);
            VictimState->Deaths++;
            VictimState->OnRep_Deaths();
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("  No opposing player found for victim"));
        }
    }
    else
    {
        Server_AddKill();
    }
}

void ATDMPlayerController::Server_AddKill_Implementation()
{
    // 1. Impossible Target Claim Validation
    // A player cannot claim a kill if they do not have a possessed pawn or are dead.
    ACombatCharacter* CombatChar = Cast<ACombatCharacter>(GetPawn());
    if (!CombatChar || !CombatChar->IsAlive())
    {
        const FString PlayerName = GetPlayerState<APlayerState>() ? GetPlayerState<APlayerState>()->GetPlayerName() : TEXT("Unknown");
        UE_LOG(LogAntiCheat, Warning, TEXT("Time: %.3f | Player: %s | Action: Server_AddKill | Reason: Impossible Target Claim (Dead or No Pawn)"),
            GetWorld()->GetTimeSeconds(), *PlayerName);
        return;
    }

    // 2. Rate limiting
    // Reject rapid-fire RPC spam before touching any game state.
    if (RateLimiter && !RateLimiter->ConsumeToken(FName("AddKill"), KillRateMax, KillRefillRate))
    {
        const FString PlayerName = GetPlayerState<APlayerState>()
            ? GetPlayerState<APlayerState>()->GetPlayerName()
            : TEXT("Unknown");

        UE_LOG(LogAntiCheat, Warning, TEXT("Time: %.3f | Player: %s | Action: Server_AddKill | Reason: Rate Limit Exceeded"),
            GetWorld()->GetTimeSeconds(), *PlayerName);

        return; // drop the request; do not change game state
    }
    // ── End rate limiting ─────────────────────────────────────────────────────

    RequestAddKill();
}
