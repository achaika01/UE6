// Fill out your copyright notice in the Description page of Project Settings.


#include "TDMGameState.h"
#include "Net/UnrealNetwork.h"

void ATDMGameState::BeginPlay() {
	Super::BeginPlay();
	TeamScores.SetNum(2);
}

void ATDMGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const {
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDMGameState, TeamScores)
	DOREPLIFETIME(ATDMGameState, RemainingMatchTime)
	DOREPLIFETIME(ATDMGameState, WinningTeam)
}

void ATDMGameState::OnRep_TeamScores() {
	UE_LOG(LogTemp, Warning, TEXT("Client OnRep TeamScores: Team 0 = %d, Team 1 = %d"), TeamScores.Num() > 0 ? TeamScores[0] : 0, TeamScores.Num() > 1 ? TeamScores[1] : 0);
	OnTeamScoresChanged.Broadcast(TeamScores);
}

FString ATDMGameState::GetFormattedRemainingTime() const {
	FString DisplayStr;
	if (RemainingMatchTime > 0) {
		int32 TotalSeconds = FMath::Max(0, FMath::FloorToInt(RemainingMatchTime));
		int32 Minutes = TotalSeconds / 60;
		int32 Seconds = TotalSeconds % 60;
		DisplayStr = FString::Printf(TEXT("%02d:%02d"), Minutes, Seconds);
	} else {
		if (WinningTeam == -1) {
			DisplayStr = TEXT("IT'S A DRAW!");
		} else if (WinningTeam >= 0) {
			DisplayStr = FString::Printf(TEXT("TEAM %d WINS!"), WinningTeam);
		} else {
			DisplayStr = TEXT("00:00");
		}
	}
	return DisplayStr;
}

void ATDMGameState::OnRep_RemainingMatchTime() {
	UE_LOG(LogTemp, Warning, TEXT("Client OnRep RemainingMatchTime: %f"), RemainingMatchTime);
	OnRemainingMatchTimeChanged.Broadcast(GetFormattedRemainingTime());
}

void ATDMGameState::OnRep_WinningTeam() {
	UE_LOG(LogTemp, Warning, TEXT("Client OnRep WinningTeam: %d"), WinningTeam);
	OnWinningTeamDeclared.Broadcast(WinningTeam);

	// Force update the timer block to show the winner message immediately
	if (RemainingMatchTime <= 0) {
		OnRep_RemainingMatchTime();
	}
}

