// Fill out your copyright notice in the Description page of Project Settings.


#include "SpartaCharacter.h"
#include "Components/CapsuleComponent.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "EnhancedInputComponent.h"
#include "SpartaPlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/WidgetComponent.h"
#include "SpartaGameState.h"
#include "Components/TextBlock.h"

// Sets default values
ASpartaCharacter::ASpartaCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	


	SpringArmComp = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArmComp->SetupAttachment(RootComponent);
	SpringArmComp->TargetArmLength = 300.f;
	SpringArmComp->bUsePawnControlRotation = true;


	CameraComp = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	CameraComp->SetupAttachment(SpringArmComp, USpringArmComponent::SocketName);
	CameraComp->bUsePawnControlRotation = false;

	OverHeadWidget = CreateDefaultSubobject<UWidgetComponent>(TEXT("OverHeadWidget"));
	OverHeadWidget->SetupAttachment(GetMesh());
	OverHeadWidget->SetWidgetSpace(EWidgetSpace::Screen);

	NomalSpeed = 600.f;
	SprintSpeedMultiplier = 1.5f;
	SprintSpeed = NomalSpeed * SprintSpeedMultiplier;
	GetCharacterMovement()->MaxWalkSpeed = NomalSpeed;

	MaxHealth = 100.f;
	Health = MaxHealth;
}



// Called when the game starts or when spawned
void ASpartaCharacter::BeginPlay()
{
	Super::BeginPlay();
	UpdateOverheadHp();
	
}

// Called every frame
void ASpartaCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (bCanFly)
	{
		FeverGauge -= DeltaTime;
		if (FeverGauge < 0)
		{
			FeverGauge = 0;
			bCanFly = false;
		}
			
	}

}

void ASpartaCharacter::Move(const FInputActionValue& value)
{
	if (!Controller) { return; }
	
	FVector2D MoveInput = value.Get<FVector2D>();

	if (!FMath::IsNearlyZero(MoveInput.X))
	{
		AddMovementInput(GetActorForwardVector(), MoveInput.X);
	}
	if (!FMath::IsNearlyZero(MoveInput.Y))
	{
		AddMovementInput(GetActorRightVector(), MoveInput.Y);
    }
	GEngine->AddOnScreenDebugMessage(1, 1, FColor::Blue, 
		FString::Printf(TEXT("현재 속도 : %.0f"), GetCharacterMovement()->MaxWalkSpeed));
}

void ASpartaCharacter::Look(const FInputActionValue& value)
{
    FVector2D LookInput = value.Get<FVector2D>();
    if (!FMath::IsNearlyZero(LookInput.Y))
    {
        AddControllerPitchInput(LookInput.Y);
    }
    if (!FMath::IsNearlyZero(LookInput.X))
    {
        AddControllerYawInput(LookInput.X);
    }
}

void ASpartaCharacter::JumpStart(const FInputActionValue& value)
{
	Jump();
}

void ASpartaCharacter::JumpEnd(const FInputActionValue& value)
{
	StopJumping();
}

void ASpartaCharacter::SprintStart(const FInputActionValue& value)
{
	if(GetCharacterMovement())
	{
		GetCharacterMovement()->MaxWalkSpeed = SprintSpeed;
	}
	
}

void ASpartaCharacter::SprintEnd(const FInputActionValue& value)
{
	if (GetCharacterMovement())
	{
		GetCharacterMovement()->MaxWalkSpeed = NomalSpeed;
	}
}

void ASpartaCharacter::FeverTime(const FInputActionValue& value)
{
	GEngine->AddOnScreenDebugMessage(-1, 1, FColor::Blue, TEXT("피버타임"));
}




float ASpartaCharacter::GetHealth() const
{
	return Health;
}

void ASpartaCharacter::AddHealth(float Amount)
{
	Health = FMath::Clamp(Health + Amount, 0.f, MaxHealth);
	UpdateOverheadHp();
	UE_LOG(LogTemp, Warning, TEXT("Health increased to: %f"), Health);
}



// Called to bind functionality to input
void ASpartaCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhacedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (ASpartaPlayerController* PlayerController = Cast<ASpartaPlayerController>(GetController()))
		{
			// 움직이기
			EnhacedInput->BindAction(
				PlayerController->MoveAction,
				ETriggerEvent::Triggered,
				this,
				&ASpartaCharacter::Move);
			// 보기
			EnhacedInput->BindAction(
				PlayerController->LookAction,
				ETriggerEvent::Triggered,
				this,
				&ASpartaCharacter::Look);
			//점프시작
			EnhacedInput->BindAction(
				PlayerController->JumpAction,
				ETriggerEvent::Triggered,
				this,
				&ASpartaCharacter::JumpStart);
			//점프끝
			EnhacedInput->BindAction(
				PlayerController->JumpAction,
				ETriggerEvent::Completed,
				this,
				&ASpartaCharacter::JumpEnd);
			//달리기시작
			EnhacedInput->BindAction(
				PlayerController->SprintAction,
				ETriggerEvent::Triggered,
				this,
				&ASpartaCharacter::SprintStart);
			//달리기끝
			EnhacedInput->BindAction(
				PlayerController->SprintAction,
				ETriggerEvent::Completed,
				this,
				&ASpartaCharacter::SprintEnd);
			EnhacedInput->BindAction(
				PlayerController->FeverAction,
				ETriggerEvent::Started,
				this,
				&ASpartaCharacter::FeverTime);
		}
	}

}

float ASpartaCharacter::TakeDamage(
    float DamageAmount,
    FDamageEvent const& DamageEvent,
    AController* EventInstigator,
    AActor* DamageCauser)
{


    float ActualDamage = // 계산이 끝난 최종 데미지
		Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);

    Health = FMath::Clamp(Health - DamageAmount, 0.f, MaxHealth);
    UE_LOG(LogTemp, Warning, TEXT("Health decreased to: %f"), Health);
	UpdateOverheadHp();
    if (Health <= 0)
    {
        OnDeath();
    }
    return ActualDamage;
}


void ASpartaCharacter::OnDeath()
{
	ASpartaGameState* SpartaGamestate = GetWorld() ? GetWorld()->GetGameState<ASpartaGameState>() : nullptr;
	if (SpartaGamestate)
	{
		SpartaGamestate->OnGameOver();
	}

}

void ASpartaCharacter::UpdateOverheadHp()
{
	if (!OverHeadWidget) return;

	UUserWidget* OverheadWidgetInstance = OverHeadWidget->GetUserWidgetObject();
	if (!OverheadWidgetInstance) return;

	if (UTextBlock* HPText = Cast<UTextBlock>(OverheadWidgetInstance->GetWidgetFromName(TEXT("OverHeadHp"))))
	{
		HPText->SetText(FText::FromString(
			FString::Printf(TEXT("%.0f / %.0f"), Health, MaxHealth)));
	}
}