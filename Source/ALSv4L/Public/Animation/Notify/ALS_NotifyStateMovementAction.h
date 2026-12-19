// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "Library/ALS_CharacterEnumLibrary.h"
#include "ALS_NotifyStateMovementAction.generated.h"

/**
 * 动作状态动画通知状态 (Movement Action Anim Notify State)
 * 用于在特定的动画蒙太奇片断中更新角色的特殊动作状态（比如：翻滚开始与结束）。
 */
/*p34 翻滚处理*/
UCLASS()
class ALSV4L_API UALS_NotifyStateMovementAction : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration,
	                         const FAnimNotifyEventReference& EventReference) override;

	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	                       const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimNotify")
	EALS_MovementAction MovementAction = EALS_MovementAction::None;
};
/*p34 翻滚处理*/
