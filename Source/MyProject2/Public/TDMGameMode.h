// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "TDMGameMode.generated.h"

/**
 * 
 */
UCLASS()
class MYPROJECT2_API ATDMGameMode : public AGameMode
{
	GENERATED_BODY()
private:
	int32 GetTeamWithFewerMembers() const;
	void UpdateMatchTimer();
	FTimerHandle MatchTimerHandle;
protected:
	virtual void PostLogin(APlayerController* NewPlayer) override;
public:
	ATDMGameMode();
	void ScoreKill(APlayerController* victimController, APlayerController* killerController);
	virtual void BeginPlay() override;
	
};
