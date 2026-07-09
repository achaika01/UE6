// Fill out your copyright notice in the Description page of Project Settings.


#include "WeaponBase.h"
#include "TDMGameState.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerState.h"
#include "MyProject2Character.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"

static TAutoConsoleVariable<int32> CVarShowRewind(
	TEXT("net.ShowRewind"),
	0,
	TEXT("Draw rewound hitboxes on the server when firing.\n")
	TEXT("0: Disable, 1: Enable"),
	ECVF_Cheat);

// Sets default values
AWeaponBase::AWeaponBase()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
}

// Called when the game starts or when spawned
void AWeaponBase::BeginPlay()
{
	Super::BeginPlay();
	
}

// Called every frame
void AWeaponBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

bool AWeaponBase::ServerFireWeapon_Validate(FVector StartLocation, FVector AimDirection, float ClientTimeStamp) {
	if (AimDirection.IsNearlyZero() || !AimDirection.IsNormalized()) return false;

	if (AGameStateBase* GameState = GetWorld()->GetGameState())
	{
		// Reject if more than 250 ms in the past as per assignment. 
		// Also allow a 100ms tolerance for ClientTimeStamp being ahead due to frame time differences.
		if (GameState->GetServerWorldTimeSeconds() - ClientTimeStamp > 0.25f || GameState->GetServerWorldTimeSeconds() < ClientTimeStamp - 0.1f) return false;
	}
	return true;
}

void AWeaponBase::ServerFireWeapon_Implementation(FVector StartLocation, FVector AimDirection, float ClientTimeStamp)
{
	if (AGameStateBase* GameState = GetWorld()->GetGameState())
	{
		AActor* Shooter = GetOwner();
		for (APlayerState* PlayerState : GameState->PlayerArray)
		{
			if (!PlayerState) continue;
			if (AMyProject2Character* TargetCharacter = Cast<AMyProject2Character>(PlayerState->GetPawn()))
			{
				if (TargetCharacter == Shooter) continue;

				FHitboxSnapshot NewerSnapshot;
				FHitboxSnapshot OlderSnapshot;
				bool bFoundSnapshots = false;

				for (int i = 0; i < TargetCharacter->historySnapshots.Num(); i++) {
					FHitboxSnapshot snap = TargetCharacter->historySnapshots[i];
					if (snap.time > ClientTimeStamp) {
						NewerSnapshot = snap;
						if (i > 0) {
							OlderSnapshot = TargetCharacter->historySnapshots[i - 1];
							bFoundSnapshots = true;
						}
						break;
					}

				}

				if (!bFoundSnapshots && TargetCharacter->historySnapshots.Num() > 0) {
					FHitboxSnapshot LastSnap = TargetCharacter->historySnapshots.Last();
					if (ClientTimeStamp >= LastSnap.time) {
						OlderSnapshot = LastSnap;
						NewerSnapshot = LastSnap;
						bFoundSnapshots = true;
					}
				}

				if (bFoundSnapshots) {
					float Alpha = 0.0f;
					if (NewerSnapshot.time > OlderSnapshot.time) {
						Alpha = (ClientTimeStamp - OlderSnapshot.time) / (NewerSnapshot.time - OlderSnapshot.time);
					}

					FTransform InterpolatedHead;
					FTransform InterpolatedBody;

					InterpolatedHead.Blend(OlderSnapshot.headHitbox, NewerSnapshot.headHitbox, Alpha);
					InterpolatedBody.Blend(OlderSnapshot.bodyHitbox, NewerSnapshot.bodyHitbox, Alpha);

					FVector HeadCenter = InterpolatedHead.GetLocation();
					float HeadRadius = 25.0f;

					FVector BodyCenter = InterpolatedBody.GetLocation();
					float BodyRadius = 50.0f;

					float WeaponRange = 100000.0f;
					FVector EndLocation = StartLocation + (AimDirection * WeaponRange);

					if (CVarShowRewind.GetValueOnGameThread() > 0)
					{
						DrawDebugSphere(GetWorld(), HeadCenter, HeadRadius, 16, FColor::Red, false, 3.0f);
						DrawDebugSphere(GetWorld(), BodyCenter, BodyRadius, 16, FColor::Yellow, false, 3.0f);
					}

					float DistToHead = FMath::PointDistToSegment(HeadCenter, StartLocation, EndLocation);
					float DistToBody = FMath::PointDistToSegment(BodyCenter, StartLocation, EndLocation);

					if (DistToHead <= HeadRadius) {
						HitCount++;
						UE_LOG(LogTemp, Warning, TEXT("HIT HEAD! Dist: %.2f / Radius: %.2f"), DistToHead, HeadRadius);
						if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Red, FString::Printf(TEXT("HEADSHOT! (Hit %d)"), HitCount));
						UGameplayStatics::ApplyDamage(TargetCharacter, 20.0f, Shooter->GetInstigatorController(), Shooter, nullptr);
						break;
					}
					else if (DistToBody <= BodyRadius) {
						HitCount++;
						UE_LOG(LogTemp, Warning, TEXT("HIT BODY! Dist: %.2f / Radius: %.2f"), DistToBody, BodyRadius);
						if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Yellow, FString::Printf(TEXT("BODY HIT! (Hit %d)"), HitCount));
						UGameplayStatics::ApplyDamage(TargetCharacter, 20.0f, Shooter->GetInstigatorController(), Shooter, nullptr);
						break;
					}
					else {
						UE_LOG(LogTemp, Warning, TEXT("MISSED! Dist to Head: %.2f, Dist to Body: %.2f"), DistToHead, DistToBody);
					}
				}
			}
		}
	}
}

