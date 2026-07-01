// Fill out your copyright notice in the Description page of Project Settings.


#include "TDMPlayerController.h"
#include "Blueprint/UserWidget.h"
#include "UObject/ConstructorHelpers.h"
#include "InputMappingContext.h"
#include "TDMPlayerState.h"
#include "TDMGameState.h"

ATDMPlayerController::ATDMPlayerController() {
    // Load Scoreboard widget class
    static ConstructorHelpers::FClassFinder<UUserWidget> ScoreboardWidgetOb(TEXT("/Game/ThirdPerson/Blueprints/WBP_Scoreboard.WBP_Scoreboard_C"));
    if (ScoreboardWidgetOb.Class != nullptr) {
        ScoreboardWidgetClass = ScoreboardWidgetOb.Class;
    }

    // Load Default Input Mapping Context
    static ConstructorHelpers::FObjectFinder<UInputMappingContext> DefaultIMCOb(TEXT("/Game/Input/IMC_Default.IMC_Default"));
    if (DefaultIMCOb.Succeeded()) {
        DefaultMappingContexts.Add(DefaultIMCOb.Object);
    }

    // Load MouseLook Input Mapping Context
    static ConstructorHelpers::FObjectFinder<UInputMappingContext> MouseLookIMCOb(TEXT("/Game/Input/IMC_MouseLook.IMC_MouseLook"));
    if (MouseLookIMCOb.Succeeded()) {
        MobileExcludedMappingContexts.Add(MouseLookIMCOb.Object);
    }
}

void ATDMPlayerController::BeginPlayingState() {
	Super::BeginPlayingState();

    if (IsLocalPlayerController()) {
        if (ScoreboardWidgetClass) {
            ScoreboardWidget = CreateWidget<UUserWidget>(this, ScoreboardWidgetClass);

            if (ScoreboardWidget) {
                ScoreboardWidget->AddToViewport();
            }
        }
    }
}

void ATDMPlayerController::SetupInputComponent() {
    Super::SetupInputComponent();

    if (InputComponent) {
        InputComponent->BindKey(EKeys::K, IE_Pressed, this, &ATDMPlayerController::RequestAddKill);
    }
}

void ATDMPlayerController::RequestAddKill() {
    if (HasAuthority()) {
        ATDMPlayerState* KillerState = GetPlayerState<ATDMPlayerState>();
        if (!KillerState) return;

        ATDMGameState* TDMGameState = GetWorld()->GetGameState<ATDMGameState>();
        if (!TDMGameState) return;

        UE_LOG(LogTemp, Warning, TEXT("Simulate Kill: Killer %s (Team %d)"), *KillerState->GetPlayerName(), KillerState->TeamId);

        // Find a victim from the opposing team
        ATDMPlayerState* VictimState = nullptr;
        for (APlayerState* PS : TDMGameState->PlayerArray) {
            ATDMPlayerState* TargetPS = Cast<ATDMPlayerState>(PS);
            if (TargetPS) {
                UE_LOG(LogTemp, Warning, TEXT("  Checking candidate: %s (Team %d)"), *TargetPS->GetPlayerName(), TargetPS->TeamId);
                if (TargetPS != KillerState && TargetPS->TeamId != KillerState->TeamId) {
                    if (!VictimState) {
                        VictimState = TargetPS;
                    }
                }
            }
        }

        // Increment killer stats
        KillerState->Kills++;
        KillerState->OnRep_Kills();

        // Increment team score
        if (TDMGameState->TeamScores.IsValidIndex(KillerState->TeamId)) {
            TDMGameState->TeamScores[KillerState->TeamId]++;
            TDMGameState->OnRep_TeamScores();
        }

        // If an opposing player exists, record their death
        if (VictimState) {
            UE_LOG(LogTemp, Warning, TEXT("  Found Victim: %s (Team %d) -> Incrementing Deaths"), *VictimState->GetPlayerName(), VictimState->TeamId);
            VictimState->Deaths++;
            VictimState->OnRep_Deaths();
        } else {
            UE_LOG(LogTemp, Warning, TEXT("  No opposing player found for victim"));
        }
    } else {
        Server_AddKill();
    }
}

void ATDMPlayerController::Server_AddKill_Implementation() {
    RequestAddKill();
}

