// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Library/ALS_CharacterEnumLibrary.h"
#include "ALS_PlayerCameraBehavior.generated.h"

class AALS_BaseCharacter;
class AALS_PlayerController;

/**
 * 相机行为动画实例 (Camera Behavior Anim Instance)
 * 
 * 【3C 设计哲学解析：为什么相机需要一个动画蓝图？】
 * 这是 ALS 相机系统的“大脑”。它运行在 PlayerCameraManager 内部那个隐藏的骨骼网格体上。
 * 它的任务不是“播放动作”，而是“计算参数”。
 * 
 * 数据流向：
 * 1. 角色 (Character) 状态改变时（比如跑改蹲），CameraManager 会把这些状态写入到这个类的变量里。
 * 2. 这个类（在蓝图中）根据状态机的变化，输出多条名为 CameraOffset_Z、CameraFOV 等的【动画曲线】。
 * 3. CameraManager 再通过 GetCameraBehaviorParam 读取这些曲线，应用到真实的物理相机上。
 * 
 * 这种设计的巨大优势：将枯燥的数学插值和代码逻辑，变成了在蓝图里可以直观拖拽的曲线，美术也能轻松调手感。
 */
UCLASS()
class ALSV4L_API UALS_PlayerCameraBehavior : public UAnimInstance
{
	GENERATED_BODY()
public:
	/* p6基于状态机的摄像机 */
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

	UFUNCTION(BlueprintCallable, Category = "ALS|Camera Behavior")
	void UpdateCharacterInfo();
	/* p6基于状态机的摄像机 */

	/**
	 * 【状态转换接口】
	 * 将枚举类型的旋转模式转换为三个独立的布尔值。
	 * 为什么？因为在动画图表 (AnimGraph) 中，使用 bool 值作为状态机连线的切换条件（Transition Rule）
	 * 比使用枚举判断要快得多，也更方便蓝图连线。
	 */
	void SetRotationMode(EALS_RotationMode RotationMode);
	
	// ========================================================================
	// 只读数据区 (Read Only Data)：这些数据由 CameraManager 负责从 Character 身上实时搬运过来。
	// ========================================================================

	/* p6基于状态机的摄像机 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Read Only Data|Character Information")
	TObjectPtr<AALS_BaseCharacter> ControlledCharacter = nullptr;
	/* p6基于状态机的摄像机 */

	/** 角色当前的移动大状态（如：在地面、在空中） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Read Only Data|Character Information")
	EALS_MovementState MovementState;

	/** 角色当前的动作状态（如：翻滚） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Read Only Data|Character Information")
	EALS_MovementAction MovementAction;

	/** 是否处于“看向方向”模式（由 SetRotationMode 设置） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Read Only Data|Character Information")
	bool bLookingDirection = false;

	/** 是否处于“速度方向”模式（由 SetRotationMode 设置） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Read Only Data|Character Information")
	bool bVelocityDirection = false;

	/** 是否处于“瞄准”模式（由 SetRotationMode 设置） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Read Only Data|Character Information")
	bool bAiming = false;

	/** 角色当前的旋转模式 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Read Only Data|Character Information")
	EALS_RotationMode RotationMode;

	/** 角色当前的步态（走、跑、冲刺） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Read Only Data|Character Information")
	EALS_Gait Gait;

	/** 角色当前的姿态（站、蹲） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Read Only Data|Character Information")
	EALS_Stance Stance;

	/*p39第一人称-输入处理[摄像机]*/
	/** 当前的视角模式（第一人称、第三人称），CameraBehavior AnimGraph 用它输出 Weight_FirstPerson 曲线。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Read Only Data|Character Information")
	EALS_ViewMode ViewMode;
	/*p39第一人称-输入处理[摄像机]*/

	/** 越肩视角标记（决定相机偏左还是偏右） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Read Only Data|Character Information")
	bool bRightShoulder = false;

	/** 调试视图开关（强制覆盖当前相机位置以查看角色特定角度） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Read Only Data|Character Information")
	bool bDebugView = false;
};
