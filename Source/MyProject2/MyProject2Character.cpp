// Copyright Epic Games, Inc. All Rights Reserved.

#include "MyProject2Character.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "MyProject2.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "TDMGameState.h"
#include "WeaponBase.h"
#include "Net/UnrealNetwork.h"
#include "DrawDebugHelpers.h"

static TAutoConsoleVariable<int32> CVarAutoStrafe(
	TEXT("net.AutoStrafe"),
	0,
	TEXT("If 1, the character will automatically run right. Useful for solo testing.\n")
	TEXT("0: Disable, 1: Enable"),
	ECVF_Cheat);

AMyProject2Character::AMyProject2Character()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)
}

void AMyProject2Character::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMyProject2Character::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AMyProject2Character::Look);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMyProject2Character::Look);

		//Shooting
		EnhancedInputComponent->BindAction(FireAction, ETriggerEvent::Started, this, &AMyProject2Character::Fire);
	}
	else
	{
		UE_LOG(LogMyProject2, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AMyProject2Character::BeginPlay()
{
	Super::BeginPlay();

	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
		{
			if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
				ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
			{
				if (DefaultMappingContext)
				{
					Subsystem->AddMappingContext(DefaultMappingContext, 0);
				}
			}
		}
	}

	UE_LOG(LogTemp, Warning, TEXT("Character BeginPlay. Controller = %s"),
		*GetNameSafe(GetController()));

	if (HasAuthority()) {
		GetWorld()->GetTimerManager().SetTimer(RecordTimerHandle, this, &AMyProject2Character::RecordHitboxSnapshot, 0.05, true);
		
		if (WeaponClass)
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.Owner = this;
			SpawnParams.Instigator = this;

			EquippedWeapon = GetWorld()->SpawnActor<AWeaponBase>(WeaponClass, GetActorLocation(), GetActorRotation(), SpawnParams);

			if (EquippedWeapon)
			{

				EquippedWeapon->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, FName("hand_r"));
			}
		}
	}
}

void AMyProject2Character::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	////JUST FOR TESTING
	//if (HasAuthority() && IsLocallyControlled())
	//{
	//	DoMove(0.15f, 0.0f);
	//}

	// Draw a constant line from the camera to act as a crosshair
	if (IsLocallyControlled() && FollowCamera)
	{
		FVector StartLoc = FollowCamera->GetComponentLocation();
		FVector AimDir = FollowCamera->GetForwardVector();
		FVector EndLoc = StartLoc + (AimDir * 100000.0f);
		DrawDebugLine(GetWorld(), StartLoc, EndLoc, FColor::Green, false, -1.0f, 0, 1.0f);
	}
}

void AMyProject2Character::RecordHitboxSnapshot() {
	FHitboxSnapshot snapshot;
	if (AGameStateBase* GameState = GetWorld()->GetGameState())
	{
		snapshot.time = GameState->GetServerWorldTimeSeconds();
		snapshot.headHitbox = GetMesh()->GetSocketTransform(FName("head"));
		snapshot.bodyHitbox = GetMesh()->GetSocketTransform(FName("spine_02"));
		historySnapshots.Add(snapshot);

		while (historySnapshots.Num() > 0 && GameState->GetServerWorldTimeSeconds() - historySnapshots[0].time > 1.0f) {
			historySnapshots.RemoveAt(0);
		}
	}
}

void AMyProject2Character::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	// route the input
	DoMove(MovementVector.X, MovementVector.Y);
}

void AMyProject2Character::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// route the input
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void AMyProject2Character::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void AMyProject2Character::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AMyProject2Character::DoJumpStart()
{
	// signal the character to jump
	Jump();
}

void AMyProject2Character::DoJumpEnd()
{
	// signal the character to stop jumping
	StopJumping();
}

void AMyProject2Character::Fire(const FInputActionValue& Value)
{
	UE_LOG(LogTemp, Warning, TEXT("Bang! Fire action triggered."));
	float ClientTime = 0.0f;
	if (AGameStateBase* GameState = GetWorld()->GetGameState())
	{
		ClientTime = GameState->GetServerWorldTimeSeconds();
	}

	FVector StartLoc = FollowCamera->GetComponentLocation();
	FVector AimDir = FollowCamera->GetForwardVector();

	if (EquippedWeapon)
	{
		EquippedWeapon->ServerFireWeapon(StartLoc, AimDir, ClientTime);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Cannot fire: No EquippedWeapon is set!"));
	}
}

void AMyProject2Character::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AMyProject2Character, EquippedWeapon);
}
