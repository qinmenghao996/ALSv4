// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "Library/ALS_CharacterEnumLibrary.h"
#include "ALS_NotifyGroundedEntry.generated.h"

/**
 * 落地入口状态动画通知 (Grounded Entry State Anim Notify)
 * 当角色落地触发特定动画时，更新主动画蓝图中的 GroundedEntryState。
 */
/*p34 翻滚处理*/
UCLASS()
class ALSV4L_API UALS_NotifyGroundedEntry : public UAnimNotify
{
	GENERATED_BODY()

public:
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	                    const FAnimNotifyEventReference& EventReference) override;

	virtual FString GetNotifyName_Implementation() const override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimNotify")
	EALS_GroundedEntryState GroundedEntryState = EALS_GroundedEntryState::None;
};
/*p34 翻滚处理*/
