// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameState.h"
#include "TDMGameState.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTeamScoresChanged, const TArray<int32>&, NewScores);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnRemainingMatchTimeChanged, const FString&, NewTimeStr);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnWinningTeamDeclared, int32, WinningTeamId);

/**
 * 
 */
UCLASS()
class MYPROJECT2_API ATDMGameState : public AGameState
{
	GENERATED_BODY()
public:
	UPROPERTY(BlueprintAssignable, Category = "TDM")
	FOnTeamScoresChanged OnTeamScoresChanged;

	UPROPERTY(BlueprintAssignable, Category = "TDM")
	FOnRemainingMatchTimeChanged OnRemainingMatchTimeChanged;

	UPROPERTY(BlueprintAssignable, Category = "TDM")
	FOnWinningTeamDeclared OnWinningTeamDeclared;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_TeamScores, Category = "TDM")
	TArray<int32> TeamScores;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_RemainingMatchTime, Category = "TDM")
	float RemainingMatchTime = 0;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_WinningTeam, Category = "TDM")
	int32 WinningTeam = -2;

	UFUNCTION(BlueprintCallable, Category = "TDM")
	FString GetFormattedRemainingTime() const;

	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	UFUNCTION()
	void OnRep_TeamScores(); 

	UFUNCTION()
	void OnRep_RemainingMatchTime();

	UFUNCTION()
	void OnRep_WinningTeam();
	
};
