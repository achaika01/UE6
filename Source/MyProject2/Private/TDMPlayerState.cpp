// Fill out your copyright notice in the Description page of Project Settings.


#include "TDMPlayerState.h"
#include "Net/UnrealNetwork.h"
#include "TDMPlayerController.h"
#include "Kismet/GameplayStatics.h"

void ATDMPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const {
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ATDMPlayerState, TeamId);
	DOREPLIFETIME(ATDMPlayerState, Kills);
	DOREPLIFETIME(ATDMPlayerState, Deaths);
}

void ATDMPlayerState::OnRep_TeamId() {
	UE_LOG(LogTemp, Warning, TEXT("Client OnRep TeamId: %s = %d"), *GetPlayerName(), TeamId);
	OnTeamIdChanged.Broadcast(TeamId);
}

void ATDMPlayerState::OnRep_Kills() {
	UE_LOG(LogTemp, Warning, TEXT("Client OnRep Kills: %s = %d"), *GetPlayerName(), Kills);
	OnKillsChanged.Broadcast(Kills);
}

void ATDMPlayerState::OnRep_Deaths() {
	UE_LOG(LogTemp, Warning, TEXT("Client OnRep Deaths: %s = %d"), *GetPlayerName(), Deaths);
	OnDeathsChanged.Broadcast(Deaths);
}
