// Fill out your copyright notice in the Description page of Project Settings.


#include "MineItem.h"
#include "Components/SphereComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Particles/ParticleSystemComponent.h"
#include "Components/TextBlock.h"
#include "Components/WidgetComponent.h"
#include "Kismet/KismetMathLibrary.h"
#include "SpartaCharacter.h"
#include "Camera/PlayerCameraManager.h"



AMineItem::AMineItem()
{
    ExplosionDelay = 3.f;
    ExplosionRadius = 300.f;
    ExplosionDamage = 30.f;
    bHasFire = false;
    ItemType = "Mine";

    ExplosionCollision = CreateDefaultSubobject<USphereComponent>(TEXT("ExplosionCollision"));
    ExplosionCollision->InitSphereRadius(200.f);
    ExplosionCollision->SetCollisionProfileName(TEXT("OverlapAllDynamic"));
    ExplosionCollision->SetupAttachment(RootComponent);

    MineTimer = CreateDefaultSubobject<UWidgetComponent>(TEXT("Timer"));
    MineTimer->SetupAttachment(StaticMesh);
    MineTimer->SetWidgetSpace(EWidgetSpace::World);

}

void AMineItem::BeginPlay()
{
    Super::BeginPlay();
    UpdateTimer();
}
void AMineItem::ActivateItem(AActor* Activator)
{
    Super::ActivateItem(Activator);
    if (bHasFire)
    {
        GEngine->AddOnScreenDebugMessage(-1, 1, FColor::Magenta,
            FString::Printf(
                TEXT("터질때 까지 : %.1f"), GetWorldTimerManager().GetTimerRemaining(ExplodeTimerHandle)));
        return;
    }
    //게임 월드 -> 타이머 매니저
    //타이머 핸들러
    GetWorld()->GetTimerManager().SetTimer(
        ExplodeTimerHandle,
        this,
        &AMineItem::Explode,
        ExplosionDelay,
        false
    );

    GetWorld()->GetTimerManager().SetTimer(
        CountDown,
        this,
        &AMineItem::UpdateTimer,
        0.1,
        true
    );


    bHasFire = true;
}

void AMineItem::Explode()
{
    GetWorldTimerManager().ClearTimer(CountDown);
    UParticleSystemComponent* Particle =nullptr;
    if (ExplosionParticle)
    {
        Particle = UGameplayStatics::SpawnEmitterAtLocation(
            GetWorld(),
            ExplosionParticle,
            GetActorLocation(),
            GetActorRotation(),
            false
        );
    }
    if (ExplosionSound)
    {
        UGameplayStatics::PlaySoundAtLocation(
            GetWorld(),
            ExplosionSound,
            GetActorLocation()
        );
    }

    TArray<AActor*> OverlappingActors;
    ExplosionCollision->GetOverlappingActors(OverlappingActors);
    for (AActor* Actor : OverlappingActors)
    {
        if (Actor && Actor->ActorHasTag("Player"))
        {
            UGameplayStatics::ApplyDamage(
                Actor,
                ExplosionDamage,
                nullptr,
                this,
                UDamageType::StaticClass()
            );

                GEngine->AddOnScreenDebugMessage(-1, 2.f, FColor::Red,
                FString::Printf(TEXT("Player Damaged %d by MineItem "), ExplosionDamage));
        }
    }
    bHasFire = false;
    DestroyItem();
    if (Particle)
    {
        TWeakObjectPtr<UParticleSystemComponent> WeakParticle = Particle;
        FTimerHandle DestroyParticleTimerHandle;
        
        GetWorld()->GetTimerManager().SetTimer(
            DestroyParticleTimerHandle,
            [WeakParticle]()
            {
                if(WeakParticle.IsValid())
                {
                    WeakParticle->DestroyComponent();
                }
            },
            2.f,
            false
        );
   }
}

void AMineItem::UpdateTimer()
{
    if (!MineTimer) return;

    UUserWidget* MineWidgetInstance = MineTimer->GetUserWidgetObject();
    if (MineWidgetInstance)
    {
        float RemainTime= GetWorldTimerManager().GetTimerRemaining(ExplodeTimerHandle);
        if (RemainTime == -1)
        {
            RemainTime = ExplosionDelay;
        }
        UTextBlock* MineWidgetText = Cast<UTextBlock>(MineWidgetInstance->GetWidgetFromName(TEXT("MineTimer")));
        MineWidgetText->SetText(FText::FromString(FString::Printf(TEXT("%.1f"), RemainTime)));
  

        FVector TargetLocation = UGameplayStatics::GetPlayerCameraManager(GetWorld(), 0)->GetCameraLocation();
        FRotator LookRotation = UKismetMathLibrary::FindLookAtRotation(GetActorLocation(), TargetLocation);
        LookRotation.Pitch = 0.f;
        LookRotation.Roll = 0.f;
        SetActorRotation(LookRotation);
    }
    else
    {
        return;
    }


}


