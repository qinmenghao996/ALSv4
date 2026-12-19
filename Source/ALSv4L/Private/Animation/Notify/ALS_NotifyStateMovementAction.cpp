// Fill out your copyright notice in the Description page of Project Settings.

#include "Animation/Notify/ALS_NotifyStateMovementAction.h"
#include "Character/ALS_BaseCharacter.h"

/*p34 翻滚处理*/
void UALS_NotifyStateMovementAction::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                                  float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (MeshComp && MeshComp->GetOwner())
	{
		AALS_BaseCharacter* Character = Cast<AALS_BaseCharacter>(MeshComp->GetOwner());
		if (Character)
		{
			Character->SetMovementAction(MovementAction);
		}
	}
}

void UALS_NotifyStateMovementAction::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                                const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyEnd(MeshComp, Animation, EventReference);

	if (MeshComp && MeshComp->GetOwner())
	{
		AALS_BaseCharacter* Character = Cast<AALS_BaseCharacter>(MeshComp->GetOwner());
		if (Character && Character->GetMovementAction() == MovementAction)
		{
			Character->SetMovementAction(EALS_MovementAction::None);
		}
	}
}

FString UALS_NotifyStateMovementAction::GetNotifyName_Implementation() const
{
	FString ActionName = UEnum::GetValueAsString(MovementAction);
	ActionName.Split(TEXT("::"), nullptr, &ActionName);
	return FString::Printf(TEXT("MovementAction: %s"), *ActionName);
}
/*p34 翻滚处理*/
