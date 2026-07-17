// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RateLimiterComponent.generated.h"

USTRUCT(BlueprintType)
struct FRateLimiterEntry
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float CurrentTokens = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float LastUpdateTime = 0.f;

	FRateLimiterEntry() = default;

	FRateLimiterEntry(float InTokens, float InLastUpdateTime)
		: CurrentTokens(InTokens)
		, LastUpdateTime(InLastUpdateTime)
	{}
};

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class MYPROJECT2_API URateLimiterComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URateLimiterComponent();

	UFUNCTION(BlueprintCallable, Category="AntiCheat|RateLimit")
	bool ConsumeToken(FName ActionName, float MaxTokens, float RefillRate);

	UFUNCTION(BlueprintCallable, Category="AntiCheat|RateLimit")
	void ResetAction(FName ActionName);

	UFUNCTION(BlueprintCallable, Category="AntiCheat|RateLimit")
	void ResetAll();

protected:
	virtual void BeginPlay() override;

private:
	TMap<FName, FRateLimiterEntry> ActionBuckets;
};
