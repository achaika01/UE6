// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "TDMPlayerState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTeamIdChanged, int32, NewTeamId);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnKillsChanged, int32, NewKills);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDeathsChanged, int32, NewDeaths);

/**
 * 
 */
UCLASS()
class MYPROJECT2_API ATDMPlayerState : public APlayerState
{
	GENERATED_BODY()
public:
	UPROPERTY(BlueprintAssignable, Category = "TDM")
	FOnTeamIdChanged OnTeamIdChanged;

	UPROPERTY(BlueprintAssignable, Category = "TDM")
	FOnKillsChanged OnKillsChanged;

	UPROPERTY(BlueprintAssignable, Category = "TDM")
	FOnDeathsChanged OnDeathsChanged;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_TeamId, Category = "TDM")
	int32 TeamId = 0;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Kills, Category = "TDM")
	int32 Kills = 0;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Deaths, Category = "TDM")
	int32 Deaths = 0;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION()
	void OnRep_TeamId();

	UFUNCTION()
	void OnRep_Kills();

	UFUNCTION()
	void OnRep_Deaths();
	
};
