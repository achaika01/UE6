// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "MyProject2PlayerController.h"
#include "TDMPlayerController.generated.h"

/**
 * 
 */
UCLASS()
class MYPROJECT2_API ATDMPlayerController : public AMyProject2PlayerController
{
	GENERATED_BODY()
public:
	ATDMPlayerController();

	UPROPERTY(EditDefaultsOnly)
	TSubclassOf<class UUserWidget> ScoreboardWidgetClass;

	UUserWidget* ScoreboardWidget;
	virtual void BeginPlayingState() override;

	UFUNCTION(Server, Reliable)
	void Server_AddKill();

protected:
	virtual void SetupInputComponent() override;

	void RequestAddKill();
	
};
