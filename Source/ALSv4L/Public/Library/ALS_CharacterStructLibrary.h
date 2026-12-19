// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "Materials/MaterialInterface.h"
#include "Library/ALS_CharacterEnumLibrary.h"

#include "ALS_CharacterStructLibrary.generated.h"

class UCurveVector;
class UAnimMontage;
class UAnimSequenceBase;
class UCurveFloat;
class UNiagaraSystem;
class UMaterialInterface;
class USoundBase;
class UPrimitiveComponent;

/*p31 原地转身*/
USTRUCT(BlueprintType)
struct FALS_TurnInPlaceAsset
{
	GENERATED_BODY()

	// 要播放的 Turn In Place 动画序列。
	// 站立使用 ALS_N_TurnIP_*，蹲伏使用 ALS_CLF_TurnIP_*。
	// C++ 版如果这里为空，TurnInPlace 即使条件成立也不会有任何动画表现。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Turn In Place")
	TObjectPtr<UAnimSequenceBase> Animation = nullptr;

	// 该动画本身设计好的旋转角度。
	// 左转为负：L90 = -90、L180 = -180；
	// 右转为正：R90 = 90、R180 = 180。
	// ScaleTurnAngle 开启时会用 TurnAngle / AnimatedAngle 缩放 RotationAmount。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Turn In Place")
	float AnimatedAngle = 0.0f;

	// Dynamic Montage 要播放到的 Slot 名。
	// 必须和 AnimGraph 里的 Slot 节点完全一致：
	// 站立 "(N) Turn/Rotate"，蹲伏 "(CLF) Turn/Rotate"。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Turn In Place")
	FName SlotName = NAME_None;

	// 转身动画播放倍率。蓝图默认 1.2。
	// 这个值不仅影响 Montage 播放速度，也会参与 RotationScale 计算，
	// 让曲线驱动的角色根旋转和动画播放速度保持同步。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Turn In Place")
	float PlayRate = 1.0f;

	// 是否按真实 TurnAngle 缩放 RotationAmount。
	// 站立 TurnIP 默认开启：比如实际偏差 100 度，可以用 90 度动画乘出更接近的旋转量。
	// 蹲伏 TurnIP 默认关闭：保持原动画自身的转身表现，不再按角度二次缩放。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Turn In Place")
	bool ScaleTurnAngle = true;
};
/*p31 原地转身*/

/**
 * 存储组件及其对应的变换信息。常用于攀爬或翻越系统中，记录目标位置和物体。
 */
USTRUCT(BlueprintType)
struct FALS_ComponentAndTransform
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
struct FALS_CameraSettings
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
struct FALS_CameraGaitSettings
{
	GENERATED_BODY()

	// 行走时的摄像机设置
	UPROPERTY(EditAnywhere, Category = "Camera")
	FALS_CameraSettings Walking;

	// 跑步时的摄像机设置
	UPROPERTY(EditAnywhere, Category = "Camera")
	FALS_CameraSettings Running;

	// 冲刺时的摄像机设置
	UPROPERTY(EditAnywhere, Category = "Camera")
	FALS_CameraSettings Sprinting;

	// 蹲伏时的摄像机设置
	UPROPERTY(EditAnywhere, Category = "Camera")
	FALS_CameraSettings Crouching;
};

/**
 * 根据旋转模式（速度方向、观察方向、瞄准）定义的摄像机状态设置。
 */
USTRUCT(BlueprintType)
struct FALS_CameraStateSettings
{
	GENERATED_BODY()

	// 当角色朝向移动速度方向时的摄像机配置
	UPROPERTY(EditAnywhere, Category = "Camera")
	FALS_CameraGaitSettings VelocityDirection;

	// 当角色朝向观察方向时的摄像机配置
	UPROPERTY(EditAnywhere, Category = "Camera")
	FALS_CameraGaitSettings LookingDirection;

	// 当角色处于瞄准模式时的摄像机配置
	UPROPERTY(EditAnywhere, Category = "Camera")
	FALS_CameraGaitSettings Aiming;
};

/**
 * 翻越（Mantle）系统使用的动画资源及配置。
 */
USTRUCT(BlueprintType)
struct FALS_MantleAsset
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
struct FALS_MantleParams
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
struct FALS_MantleTraceSettings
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

/* p8数据驱动的步态切换 */
/**
 * 基础移动设置，包括不同步态下的速度以及旋转曲线。
 */
USTRUCT(BlueprintType)
struct FALS_MovementSettings
{
	GENERATED_BODY()

	// 行走速度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Settings")
	float WalkSpeed = 0.0f;

	// 跑步速度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Settings")
	float RunSpeed = 0.0f;

	// 冲刺速度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Settings")
	float SprintSpeed = 0.0f;

	// 移动曲线：用于处理动态速度变化（如起步速度变化）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Settings")
	TObjectPtr<UCurveVector> MovementCurve = nullptr;

	// 旋转速率曲线：根据当前速度决定角色的旋转灵敏度
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Settings")
	TObjectPtr<UCurveFloat> RotationRateCurve = nullptr;

	// 辅助函数：根据步态枚举获取对应的速度值
	float GetSpeedForGait(const EALS_Gait Gait) const
	{
		switch (Gait)
		{
		case EALS_Gait::Running:
			return RunSpeed;
		case EALS_Gait::Sprinting:
			return SprintSpeed;
		case EALS_Gait::Walking:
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
struct FALS_MovementStanceSettings
{
	GENERATED_BODY()

	// 站立姿态下的移动设置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Settings")
	FALS_MovementSettings Standing;

	// 蹲伏姿态下的移动设置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Settings")
	FALS_MovementSettings Crouching;
};

/**
 * 根据旋转模式定义的综合移动状态设置（通常作为数据表的一行）。
 */
USTRUCT(BlueprintType)
struct FALS_MovementStateSettings : public FTableRowBase
{
	GENERATED_BODY()

	// 速度方向模式（Velocity Direction）下的移动配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Settings")
	FALS_MovementStanceSettings VelocityDirection;

	// 观察方向模式（Looking Direction）下的移动配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Settings")
	FALS_MovementStanceSettings LookingDirection;

	// 瞄准模式（Aiming）下的移动配置
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement Settings")
	FALS_MovementStanceSettings Aiming;
};

/**
 * 原地转动（Rotate In Place）的动画资源及速率配置。
 */
/* p8数据驱动的步态切换 */

USTRUCT(BlueprintType)
struct FALS_RotateInPlaceAsset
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
struct FALS_HitFX : public FTableRowBase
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
	EALS_SpawnType SoundSpawnType = EALS_SpawnType::Location;

	// 如果是附加生成，指定附加规则
	UPROPERTY(EditAnywhere, Category = "Sound", meta = (EditCondition = "SoundSpawnType == EALS_SpawnType::Attached"))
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
	EALS_SpawnType DecalSpawnType = EALS_SpawnType::Location;

	// 贴花附加规则
	UPROPERTY(EditAnywhere, Category = "Decal", meta = (EditCondition = "DecalSpawnType == EALS_SpawnType::Attached"))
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
	EALS_SpawnType NiagaraSpawnType = EALS_SpawnType::Location;

	// 粒子附加规则
	UPROPERTY(EditAnywhere, Category = "Niagara", meta = (EditCondition = "NiagaraSpawnType == EALS_SpawnType::Attached"))
	TEnumAsByte<enum EAttachLocation::Type> NiagaraAttachmentType = EAttachLocation::KeepRelativeOffset;

	// 粒子位置偏移
	UPROPERTY(EditAnywhere, Category = "Niagara")
	FVector NiagaraLocationOffset = FVector::ZeroVector;

	// 粒子旋转偏移
	UPROPERTY(EditAnywhere, Category = "Niagara")
	FRotator NiagaraRotationOffset = FRotator::ZeroRotator;
};
