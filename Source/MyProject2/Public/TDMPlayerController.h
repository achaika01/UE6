// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "MyProject2PlayerController.h"
#include "RateLimiterComponent.h"
#include "TDMPlayerController.generated.h"

/**
 * ATDMPlayerController
 *
 * Extends the base player controller with TDM-specific logic:
 *  - Scoreboard widget creation
 *  - Server_AddKill RPC (rate-limited via URateLimiterComponent)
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

	/** Server RPC to register a kill. Rate-limited to prevent spam. */
	UFUNCTION(Server, Reliable)
	void Server_AddKill();

	/**
	 * Rate-limiter component -- one instance per player, tracks per-action token buckets.
	 * Public so that the owned Character can reach it for per-action rate checks.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="AntiCheat")
	URateLimiterComponent* RateLimiter;

protected:
	virtual void SetupInputComponent() override;

	void RequestAddKill();
};
