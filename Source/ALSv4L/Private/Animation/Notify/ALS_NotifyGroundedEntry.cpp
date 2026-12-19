// Fill out your copyright notice in the Description page of Project Settings.

#include "Animation/Notify/ALS_NotifyGroundedEntry.h"
#include "Animation/ALS_CharacterAnimInstance.h"

/*p34 翻滚处理*/
void UALS_NotifyGroundedEntry::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
                                      const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(MeshComp, Animation, EventReference);

	if (MeshComp)
	{
		UALS_CharacterAnimInstance* AnimInstance = Cast<UALS_CharacterAnimInstance>(MeshComp->GetAnimInstance());
		if (AnimInstance)
		{
			AnimInstance->SetGroundedEntryState(GroundedEntryState);
		}
	}
}

FString UALS_NotifyGroundedEntry::GetNotifyName_Implementation() const
{
	FString StateName = UEnum::GetValueAsString(GroundedEntryState);
	StateName.Split(TEXT("::"), nullptr, &StateName);
	return FString::Printf(TEXT("GroundedEntryState: %s"), *StateName);
}
/*p34 翻滚处理*/
