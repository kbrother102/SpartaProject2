// Fill out your copyright notice in the Description page of Project Settings.


#include "SpartaGameInstance.h"

USpartaGameInstance::USpartaGameInstance()
{
    TotalScore = 0;
    CurrentLevelIndex = 0;
}

void USpartaGameInstance::AddtoScore(int32 Amount)
{
    TotalScore += Amount;
    UE_LOG(LogTemp, Warning, TEXT("TotalScore = %d"), TotalScore);
}
