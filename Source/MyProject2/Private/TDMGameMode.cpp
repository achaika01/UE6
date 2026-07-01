// Fill out your copyright notice in the Description page of Project Settings.


#include "TDMGameMode.h"
#include "TDMGameState.h"
#include "TDMPlayerState.h"
#include "UObject/ConstructorHelpers.h"
#include "TDMPlayerController.h"

ATDMGameMode::ATDMGameMode() {
    GameStateClass = ATDMGameState::StaticClass();
    PlayerStateClass = ATDMPlayerState::StaticClass();

    static ConstructorHelpers::FClassFinder<APawn> PlayerPawnBPClass(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter.BP_ThirdPersonCharacter_C"));
    if (PlayerPawnBPClass.Class != nullptr)
    {
        DefaultPawnClass = PlayerPawnBPClass.Class;
    }
    static ConstructorHelpers::FClassFinder<APlayerController> PlayerControllerBPClass(TEXT("/Game/ThirdPerson/Blueprints/BP_ThirdPersonPlayerController.BP_ThirdPersonPlayerController_C"));
    if (PlayerControllerBPClass.Class != nullptr)
    {
        PlayerControllerClass = PlayerControllerBPClass.Class;
    }
    else
    {
        PlayerControllerClass = ATDMPlayerController::StaticClass();
    }
}

int32 ATDMGameMode::GetTeamWithFewerMembers() const {
	ATDMGameState* TDMGameState = GetGameState<ATDMGameState>();
	if (!TDMGameState) return 0;

	int32 Team0Count = 0;
	int32 Team1Count = 0;

    for (APlayerState* PS : TDMGameState->PlayerArray)
    {
        ATDMPlayerState* TDMPlayerState = Cast<ATDMPlayerState>(PS);
        if (TDMPlayerState)
        {
            if (TDMPlayerState->TeamId == 0)
            {
                Team0Count++;
            }
            else if (TDMPlayerState->TeamId == 1)
            {
                Team1Count++;
            }
        }
    }

    return (Team0Count <= Team1Count) ? 0 : 1;
}

void ATDMGameMode::PostLogin(APlayerController* NewPlayer)
{
    Super::PostLogin(NewPlayer);
    UE_LOG(LogTemp, Warning, TEXT("PostLogin"));

    APawn* Pawn = NewPlayer->GetPawn();
    UE_LOG(LogTemp, Warning, TEXT("Pawn = %s"), *GetNameSafe(Pawn))

    ATDMPlayerState* NewPlayerState = NewPlayer->GetPlayerState<ATDMPlayerState>();
    if (NewPlayerState)
    {
        int32 TargetTeamId = GetTeamWithFewerMembers();
        NewPlayerState->TeamId = TargetTeamId;
        NewPlayerState->OnRep_TeamId(); // Invoke manually on the server to update the host's HUD

        UE_LOG(LogTemp, Log, TEXT("Player %s added to command # %d"), *NewPlayerState->GetPlayerName(), TargetTeamId);
    }
}

void ATDMGameMode::ScoreKill(APlayerController* victimController, APlayerController* killerController) {
    ATDMPlayerState* VictimState = victimController->GetPlayerState<ATDMPlayerState>();
    ATDMPlayerState* KillerState = killerController->GetPlayerState<ATDMPlayerState>();

    if (VictimState == nullptr || KillerState == nullptr || VictimState == KillerState) return;

    KillerState->Kills += 1;
    KillerState->OnRep_Kills(); // Invoke manually on the server to update the host's HUD

    VictimState->Deaths += 1;
    VictimState->OnRep_Deaths(); // Invoke manually on the server to update the host's HUD

    ATDMGameState* TDMGameState = GetGameState<ATDMGameState>();

    if (TDMGameState != nullptr) {
        TDMGameState->TeamScores[KillerState->TeamId]++;
        TDMGameState->OnRep_TeamScores(); // Invoke manually on the server to update the host's HUD
    }
}

void ATDMGameMode::BeginPlay() {
    Super::BeginPlay();

    UE_LOG(LogTemp, Warning, TEXT("TDMGameMode BeginPlay"));

    ATDMGameState* TDMGameState = GetGameState<ATDMGameState>();
    if (TDMGameState != nullptr) {
        TDMGameState->RemainingMatchTime = 120;
        GetWorldTimerManager().SetTimer(MatchTimerHandle, this, &ATDMGameMode::UpdateMatchTimer, 1.0f, true);
    }
}

void ATDMGameMode::UpdateMatchTimer() {
    UE_LOG(LogTemp, Warning, TEXT("Timer %f"),
        GetGameState<ATDMGameState>()->RemainingMatchTime);
    ATDMGameState* TDMGameState = GetGameState<ATDMGameState>();
    if (!TDMGameState) return;

    TDMGameState->RemainingMatchTime--;
    TDMGameState->OnRep_RemainingMatchTime(); // Invoke manually on the server to update the host's HUD

    if (TDMGameState->RemainingMatchTime <= 0) {
        GetWorldTimerManager().ClearTimer(MatchTimerHandle);

        int32 Winner = -1; // Default to Draw
        if (TDMGameState->TeamScores.Num() >= 2) {
            int32 Score0 = TDMGameState->TeamScores[0];
            int32 Score1 = TDMGameState->TeamScores[1];
            if (Score0 > Score1) {
                Winner = 0;
            } else if (Score1 > Score0) {
                Winner = 1;
            }
        }
        TDMGameState->WinningTeam = Winner;
        TDMGameState->OnRep_WinningTeam(); // Manual trigger for Server HUD

        Super::EndMatch();
    }
}

