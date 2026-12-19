// Copyright:       Copyright (C) 2022 Doğa Can Yanıkoğlu
// Source Code:     https://github.com/dyanikoglu/ALS-Community


#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Materials/MaterialInterface.h"
#include "Library/ALSCharacterEnumLibrary.h"

#include "ALSCharacterStructLibrary.generated.h"

class UCurveVector;
class UAnimMontage;
class UAnimSequenceBase;
class UCurveFloat;
class UNiagaraSystem;
class UMaterialInterface;
class USoundBase;
class UPrimitiveComponent;

/**
 * 存储组件及其对应的变换信息。常用于攀爬或翻越系统中，记录目标位置和物体。
 */
USTRUCT(BlueprintType)
struct FALSComponentAndTransform
{
	GENERATED_BODY()

	// 目标位置的变换信息（位置、旋转、缩放）
	UPROPERTY(EditAnywhere, Category = "Character Struct Library")
	FTransform Transform = FTransform::Identity;

	// 目标组件（例如攀爬时的墙体组件）
	UPROPERTY(EditAnywhere, Category = "Character Struct Library")
	TObjectPtr<UPrimitiveComponent> Component = nullptr;
};

/**
 * 摄像机基础设置，定义了手臂长度、偏移和延迟速度。
 */
USTRUCT(BlueprintType)
struct FALSCameraSettings
{
	GENERATED_BODY()

	// 摄像机臂（SpringArm）的目标长度
	UPROPERTY(EditAnywhere, Category = "Camera")
	float TargetArmLength = 0.0f;

	// 插槽偏移，用于调整摄像机相对于角色的位置
	UPROPERTY(EditAnywhere, Category = "Camera")
	FVector SocketOffset = FVector::ZeroVector;

	// 摄像机位置滞后速度（Lag Speed）
	UPROPERTY(EditAnywhere, Category = "Camera")
	float LagSpeed = 0.0f;

	// 摄像机旋转滞后速度
	UPROPERTY(EditAnywhere, Category = "Camera")
	float RotationLagSpeed = 0.0f;

	// 是否开启碰撞测试，防止摄像机穿模
	UPROPERTY(EditAnywhere, Category = "Camera")
	bool bDoCollisionTest = true;
};

/**
 * 不同步态（行走、跑步、冲刺、蹲伏）下的摄像机设置。
 */
USTRUCT(BlueprintType)
struct FALSCameraGaitSettings
{
	GENERATED_BODY()

	// 行走时的摄像机设置
	UPROPERTY(EditAnywhere, Category = "Camera")
	FALSCameraSettings Walking;

	// 跑步时的摄像机设置
	UPROPERTY(EditAnywhere, Category = "Camera")
	FALSCameraSettings Running;

	// 冲刺时的摄像机设置
	UPROPERTY(EditAnywhere, Category = "Camera")
	FALSCameraSettings Sprinting;

	// 蹲伏时的摄像机设置
	UPROPERTY(EditAnywhere, Category = "Camera")
	FALSCameraSettings Crouching;
};

/**
 * 根据旋转模式（速度方向、观察方向、瞄准）定义的摄像机状态设置。
 */
USTRUCT(BlueprintType)
struct FALSCameraStateSettings
{
	GENERATED_BODY()

	// 当角色朝向移动速度方向时的摄像机配置
	UPROPERTY(EditAnywhere, Category = "Camera")
	FALSCameraGaitSettings VelocityDirection;

	// 当角色朝向观察方向时的摄像机配置
	UPROPERTY(EditAnywhere, Category = "Camera")
	FALSCameraGaitSettings LookingDirection;

	// 当角色处于瞄准模式时的摄像机配置
	UPROPERTY(EditAnywhere, Category = "Camera")
	FALSCameraGaitSettings Aiming;
};

/**
 * 翻越（Mantle）系统使用的动画资源及配置。
 */
USTRUCT(BlueprintType)
struct FALSMantleAsset
{
	GENERATED_BODY()

	// 翻越时播放的蒙太奇动画
	UPROPERTY(EditAnywhere, Category = "Mantle System")
	TObjectPtr<UAnimMontage> AnimMontage = nullptr;

	// 位置修正曲线，用于在翻越过程中平滑调整角色位置
	UPROPERTY(EditAnywhere, Category = "Mantle System")
	TObjectPtr<UCurveVector> PositionCorrectionCurve = nullptr;

	// 动画开始时的初始偏移量
	UPROPERTY(EditAnywhere, Category = "Mantle System")
	FVector StartingOffset = FVector::ZeroVector;

	// 低矮障碍物的判定高度
	UPROPERTY(EditAnywhere, Category = "Mantle System")
	float LowHeight = 0.0f;

	// 低矮障碍物翻越时的动画播放速率
	UPROPERTY(EditAnywhere, Category = "Mantle System")
	float LowPlayRate = 0.0f;

	// 低矮障碍物翻越时的动画起始时间点
	UPROPERTY(EditAnywhere, Category = "Mantle System")
	float LowStartPosition = 0.0f;

	// 高障碍物的判定高度
	UPROPERTY(EditAnywhere, Category = "Mantle System")
	float HighHeight = 0.0f;

	// 高障碍物翻越时的动画播放速率
	UPROPERTY(EditAnywhere, Category = "Mantle System")
	float HighPlayRate = 0.0f;

	// 高障碍物翻越时的动画起始时间点
	UPROPERTY(EditAnywhere, Category = "Mantle System")
	float HighStartPosition = 0.0f;
};

/**
 * 执行翻越动作时实际使用的参数，通常由系统动态计算生成。
 */
USTRUCT(BlueprintType)
struct FALSMantleParams
{
	GENERATED_BODY()

	// 实际使用的蒙太奇动画
	UPROPERTY(EditAnywhere, Category = "Mantle System")
	TObjectPtr<UAnimMontage> AnimMontage = nullptr;

	// 实际使用的位置修正曲线
	UPROPERTY(EditAnywhere, Category = "Mantle System")
	TObjectPtr<UCurveVector> PositionCorrectionCurve = nullptr;

	// 动画起始位置（秒）
	UPROPERTY(EditAnywhere, Category = "Mantle System")
	float StartingPosition = 0.0f;

	// 动画播放速率
	UPROPERTY(EditAnywhere, Category = "Mantle System")
	float PlayRate = 0.0f;

	// 初始偏移量
	UPROPERTY(EditAnywhere, Category = "Mantle System")
	FVector StartingOffset = FVector::ZeroVector;
};

/**
 * 翻越检测（Trace）的设置，决定了角色能检测到多高或多远的障碍物。
 */
USTRUCT(BlueprintType)
struct FALSMantleTraceSettings
{
	GENERATED_BODY()

	// 允许翻越的最大高度
	UPROPERTY(EditAnywhere, Category = "Mantle System")
	float MaxLedgeHeight = 0.0f;

	// 允许翻越的最小高度
	UPROPERTY(EditAnywhere, Category = "Mantle System")
	float MinLedgeHeight = 0.0f;

	// 检测障碍物的最远距离
	UPROPERTY(EditAnywhere, Category = "Mantle System")
	float ReachDistance = 0.0f;

	// 向前检测时的球体半径
	UPROPERTY(EditAnywhere, Category = "Mantle System")
	float ForwardTraceRadius = 0.0f;

	// 向下检测时的球体半径（用于精确确定障碍物顶部位置）
	UPROPERTY(EditAnywhere, Category = "Mantle System")
	float DownwardTraceRadius = 0.0f;
};

/**
 * 基础移动设置，包括不同步态下的速度以及旋转曲线。
 */
USTRUCT(BlueprintType)
struct FALSMovementSettings
{
	GENERATED_BODY()

	// 行走速度
	UPROPERTY(EditAnywhere, Category = "Movement Settings")
	float WalkSpeed = 0.0f;

	// 跑步速度
	UPROPERTY(EditAnywhere, Category = "Movement Settings")
	float RunSpeed = 0.0f;

	// 冲刺速度
	UPROPERTY(EditAnywhere, Category = "Movement Settings")
	float SprintSpeed = 0.0f;

	// 移动曲线：用于处理动态速度变化（如起步速度变化）
	UPROPERTY(EditAnywhere, Category = "Movement Settings")
	TObjectPtr<UCurveVector> MovementCurve = nullptr;

	// 旋转速率曲线：根据当前速度决定角色的旋转灵敏度
	UPROPERTY(EditAnywhere, Category = "Movement Settings")
	TObjectPtr<UCurveFloat> RotationRateCurve = nullptr;

	// 辅助函数：根据步态枚举获取对应的速度值
	float GetSpeedForGait(const EALSGait Gait) const
	{
		switch (Gait)
		{
		case EALSGait::Running:
			return RunSpeed;
		case EALSGait::Sprinting:
			return SprintSpeed;
		case EALSGait::Walking:
			return WalkSpeed;
		default:
			return RunSpeed;
		}
	}
};

/**
 * 定义不同姿态（站立、蹲伏）下的移动设置。
 */
USTRUCT(BlueprintType)
struct FALSMovementStanceSettings
{
	GENERATED_BODY()

	// 站立姿态下的移动设置
	UPROPERTY(EditAnywhere, Category = "Movement Settings")
	FALSMovementSettings Standing;

	// 蹲伏姿态下的移动设置
	UPROPERTY(EditAnywhere, Category = "Movement Settings")
	FALSMovementSettings Crouching;
};

/**
 * 根据旋转模式定义的综合移动状态设置（通常作为数据表的一行）。
 */
USTRUCT(BlueprintType)
struct FALSMovementStateSettings : public FTableRowBase
{
	GENERATED_BODY()

	// 速度方向模式（Velocity Direction）下的移动配置
	UPROPERTY(EditAnywhere, Category = "Movement Settings")
	FALSMovementStanceSettings VelocityDirection;

	// 观察方向模式（Looking Direction）下的移动配置
	UPROPERTY(EditAnywhere, Category = "Movement Settings")
	FALSMovementStanceSettings LookingDirection;

	// 瞄准模式（Aiming）下的移动配置
	UPROPERTY(EditAnywhere, Category = "Movement Settings")
	FALSMovementStanceSettings Aiming;
};

/**
 * 原地转动（Rotate In Place）的动画资源及速率配置。
 */
USTRUCT(BlueprintType)
struct FALSRotateInPlaceAsset
{
	GENERATED_BODY()

	// 播放的动画序列
	UPROPERTY(EditAnywhere, Category = "Rotation System")
	TObjectPtr<UAnimSequenceBase> Animation = nullptr;

	// 动画播放所在的插槽名称
	UPROPERTY(EditAnywhere, Category = "Rotation System")
	FName SlotName = NAME_None;

	// 缓慢转身时的转动速率
	UPROPERTY(EditAnywhere, Category = "Rotation System")
	float SlowTurnRate = 90.0f;

	// 快速转身时的转动速率
	UPROPERTY(EditAnywhere, Category = "Rotation System")
	float FastTurnRate = 90.0f;

	// 缓慢转身时的动画播放速率
	UPROPERTY(EditAnywhere, Category = "Rotation System")
	float SlowPlayRate = 1.0f;

	// 快速转身时的动画播放速率
	UPROPERTY(EditAnywhere, Category = "Rotation System")
	float FastPlayRate = 1.0f;
};

/**
 * 击中/脚步特效（Hit FX）配置。根据物理材质表面类型触发不同的音效、贴花或粒子效果。
 */
USTRUCT(BlueprintType)
struct FALSHitFX : public FTableRowBase
{
	GENERATED_BODY()

	// 关联的物理表面类型
	UPROPERTY(EditAnywhere, Category = "Surface")
	TEnumAsByte<enum EPhysicalSurface> SurfaceType = EPhysicalSurface::SurfaceType_Default;

	// 播放的音效资源
	UPROPERTY(EditAnywhere, Category = "Sound")
	TSoftObjectPtr<USoundBase> Sound = nullptr;

	// 音效生成类型（位置点生成或附加到物体）
	UPROPERTY(EditAnywhere, Category = "Sound")
	EALSSpawnType SoundSpawnType = EALSSpawnType::Location;

	// 如果是附加生成，指定附加规则
	UPROPERTY(EditAnywhere, Category = "Sound", meta = (EditCondition = "SoundSpawnType == EALSSpawnType::Attached"))
	TEnumAsByte<enum EAttachLocation::Type> SoundAttachmentType = EAttachLocation::KeepRelativeOffset;

	// 音效位置偏移
	UPROPERTY(EditAnywhere, Category = "Sound")
	FVector SoundLocationOffset = FVector::ZeroVector;

	// 音效旋转偏移
	UPROPERTY(EditAnywhere, Category = "Sound")
	FRotator SoundRotationOffset = FRotator::ZeroRotator;

	// 贴花材质资源
	UPROPERTY(EditAnywhere, Category = "Decal")
	TSoftObjectPtr<UMaterialInterface> DecalMaterial = nullptr;

	// 贴花生成类型
	UPROPERTY(EditAnywhere, Category = "Decal")
	EALSSpawnType DecalSpawnType = EALSSpawnType::Location;

	// 贴花附加规则
	UPROPERTY(EditAnywhere, Category = "Decal", meta = (EditCondition = "DecalSpawnType == EALSSpawnType::Attached"))
	TEnumAsByte<enum EAttachLocation::Type> DecalAttachmentType = EAttachLocation::KeepRelativeOffset;

	// 贴花持续时间
	UPROPERTY(EditAnywhere, Category = "Decal")
	float DecalLifeSpan = 10.0f;

	// 贴花大小
	UPROPERTY(EditAnywhere, Category = "Decal")
	FVector DecalSize = FVector::ZeroVector;

	// 贴花位置偏移
	UPROPERTY(EditAnywhere, Category = "Decal")
	FVector DecalLocationOffset = FVector::ZeroVector;

	// 贴花旋转偏移
	UPROPERTY(EditAnywhere, Category = "Decal")
	FRotator DecalRotationOffset = FRotator::ZeroRotator;

	// Niagara粒子系统资源
	UPROPERTY(EditAnywhere, Category = "Niagara")
	TSoftObjectPtr<UNiagaraSystem> NiagaraSystem = nullptr;

	// 粒子生成类型
	UPROPERTY(EditAnywhere, Category = "Niagara")
	EALSSpawnType NiagaraSpawnType = EALSSpawnType::Location;

	// 粒子附加规则
	UPROPERTY(EditAnywhere, Category = "Niagara", meta = (EditCondition = "NiagaraSpawnType == EALSSpawnType::Attached"))
	TEnumAsByte<enum EAttachLocation::Type> NiagaraAttachmentType = EAttachLocation::KeepRelativeOffset;

	// 粒子位置偏移
	UPROPERTY(EditAnywhere, Category = "Niagara")
	FVector NiagaraLocationOffset = FVector::ZeroVector;

	// 粒子旋转偏移
	UPROPERTY(EditAnywhere, Category = "Niagara")
	FRotator NiagaraRotationOffset = FRotator::ZeroRotator;
};
