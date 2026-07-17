// Fill out your copyright notice in the Description page of Project Settings.


#include "RateLimiterComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogRateLimiter, Log, All);

URateLimiterComponent::URateLimiterComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void URateLimiterComponent::BeginPlay()
{
	Super::BeginPlay();
}

bool URateLimiterComponent::ConsumeToken(FName ActionName, float MaxTokens, float RefillRate)
{
	const float CurrentTime = GetWorld()->GetTimeSeconds();

	FRateLimiterEntry* Entry = ActionBuckets.Find(ActionName);

	if (Entry == nullptr)
	{
		const float StartTokens = FMath::Max(0.f, MaxTokens - 1.f);
		ActionBuckets.Add(ActionName, FRateLimiterEntry(StartTokens, CurrentTime));

		UE_LOG(LogRateLimiter, Verbose,
			TEXT("[RateLimiter] Action '%s' registered. Tokens after first consume: %.2f / %.2f"),
			*ActionName.ToString(), StartTokens, MaxTokens);

		return true;
	}

	const float Elapsed = CurrentTime - Entry->LastUpdateTime;
	const float Refilled = Entry->CurrentTokens + Elapsed * RefillRate;
	Entry->CurrentTokens  = FMath::Clamp(Refilled, 0.f, MaxTokens);
	Entry->LastUpdateTime = CurrentTime;

	if (Entry->CurrentTokens >= 1.f)
	{
		Entry->CurrentTokens -= 1.f;

		UE_LOG(LogRateLimiter, VeryVerbose,
			TEXT("[RateLimiter] Action '%s' allowed. Tokens remaining: %.2f / %.2f"),
			*ActionName.ToString(), Entry->CurrentTokens, MaxTokens);

		return true;
	}

	UE_LOG(LogRateLimiter, Verbose,
		TEXT("[RateLimiter] Action '%s' REJECTED (bucket empty). Tokens: %.4f / %.2f"),
		*ActionName.ToString(), Entry->CurrentTokens, MaxTokens);

	return false;
}

void URateLimiterComponent::ResetAction(FName ActionName)
{
	ActionBuckets.Remove(ActionName);

	UE_LOG(LogRateLimiter, Verbose,
		TEXT("[RateLimiter] Action '%s' bucket reset."), *ActionName.ToString());
}

void URateLimiterComponent::ResetAll()
{
	ActionBuckets.Empty();

	UE_LOG(LogRateLimiter, Verbose, TEXT("[RateLimiter] All action buckets cleared."));
}
