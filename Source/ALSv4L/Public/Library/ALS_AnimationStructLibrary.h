#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimSequenceBase.h"
#include "ALS_CharacterEnumLibrary.h"
#include "ALS_CharacterStructLibrary.h"
#include "ALS_AnimationStructLibrary.generated.h"




USTRUCT(BlueprintType)
struct FALS_DynamicMontageParams
{
	GENERATED_BODY()
	// - `Animation`：要播放的动画序列
	// - `BlendInTime`：进入动画的混合时间
	// - `BlendOutTime`：退出动画的混合时间
	// - `PlayRate`：播放速率
	// - `StartTime`：从动画第几秒开始播放
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ALS|Dynamic Transition")
	TObjectPtr<UAnimSequenceBase> Animation = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ALS|Dynamic Transition")
	float BlendInTime = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ALS|Dynamic Transition")
	float BlendOutTime = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ALS|Dynamic Transition")
	float PlayRate = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ALS|Dynamic Transition")
	float StartTime = 0.0f;
};

/**
 * 角色动画信息结构体：包含动画实例（AnimInstance）所需的各类角色状态数据。
 * 通常在每一帧从角色（Character）更新到动画实例中。
 */
USTRUCT(BlueprintType)
struct FALS_AnimCharacterInformation
{
	GENERATED_BODY()

	/*p40瞄准偏移-数据获取*/
	// 瞄准旋转：角色的观察或瞄准方向。
	// AnimInstance 会用它和 CharacterActorRotation 做 Delta，得到 Aim Offset 的相对角度。
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Character Information")
	FRotator AimingRotation = FRotator::ZeroRotator;
	/*p40瞄准偏移-数据获取*/

	// 角色 Actor 的当前旋转
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Character Information")
	FRotator CharacterActorRotation = FRotator::ZeroRotator;

	// 角色当前速度向量
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Character Information")
	FVector Velocity = FVector::ZeroVector;

	// 角色当前加速度向量
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Character Information")
	FVector Acceleration = FVector::ZeroVector;

	// 角色当前的移动输入向量（Input Vector）
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Character Information")
	FVector MovementInput = FVector::ZeroVector;

	// 角色当前是否正在移动（Speed > 阈值）
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Character Information")
	bool bIsMoving = false;

	// 角色当前是否有有效的移动输入
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Character Information")
	bool bHasMovementInput = false;

	// 角色当前的水平移动速率（Speed）
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Character Information")
	float Speed = 0.0f;

	// 移动输入强度（通常为 0 到 1）
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Character Information")
	float MovementInputAmount = 0.0f;

	/*p40瞄准偏移-数据获取*/
	// 瞄准偏航速率：玩家镜头 yaw 的变化速度。
	// 后续原地转身/旋转会用它控制动画播放速率。
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Character Information")
	float AimYawRate = 0.0f;
	/*p40瞄准偏移-数据获取*/

	// 当前视角模式。
	// 原版 ALS 的 CanRotateInPlace 条件是：
	// RotationMode == Aiming || ViewMode == FirstPerson。
	// 因此 AnimInstance 需要同步 Character 的 ViewMode，才能在第一人称下也执行原地旋转检查。
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Character Information")
	EALS_ViewMode ViewMode = EALS_ViewMode::ThirdPerson;
};

/* p19 倾斜姿势 */
USTRUCT(BlueprintType)
struct FALS_LeanAmount
{
	GENERATED_BODY()

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "ALS|Anim Graph - Grounded")
	float LR = 0.0f;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "ALS|Anim Graph - Grounded")
	float FB = 0.0f;
};
/* p19 倾斜姿势 */

/*p35 跳跃处理*/
USTRUCT(BlueprintType)
struct FALS_AnimGraphInAir
{
	GENERATED_BODY()

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - In Air")
	bool bJumped = false;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - In Air")
	float JumpPlayRate = 1.2f;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - In Air")
	float FallSpeed = 0.0f;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - In Air")
	float LandPrediction = 1.0f;
};
/*p35 跳跃处理*/

/* p25瞄准与原地旋转 */
/*p40瞄准偏移-数据获取*/
/**
 * Aim Offset 和 Rotate In Place 共用的瞄准数据。
 *
 * 本章 RotateInPlaceCheck 只直接使用 AimingAngle.X，
 * 但原版 ALS 会在同一阶段一起计算 AimSweepTime、SpineRotation 和三个 YawTime，
 * 后续接 Aim Offset 时可以直接复用这些值。
 */
USTRUCT(BlueprintType)
struct FALS_AnimGraphAimingValues
{
	GENERATED_BODY()

	// 平滑后的瞄准旋转。
	// 直接使用 AimingRotation 会让 Aim Offset 完全跟随镜头瞬间跳变；
	// 先插值再计算角度，可以让上半身瞄准过渡更柔和。
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Aiming Values")
	FRotator SmoothedAimingRotation = FRotator::ZeroRotator;

	// 脊椎附加旋转。
	// ALS 会把 yaw 偏移分摊给脊椎，让角色看向侧面时上半身扭转更自然。
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Aiming Values")
	FRotator SpineRotation = FRotator::ZeroRotator;

	// 当前瞄准角度：AimingRotation - CharacterActorRotation。
	// X = Yaw，表示镜头/瞄准方向相对角色身体朝向的左右偏差；
	// Y = Pitch，表示镜头上下俯仰。
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Aiming Values")
	FVector2D AimingAngle = FVector2D::ZeroVector;

	// Pitch 映射出来的 Aim Offset 输入时间。
	// Pitch -90~90 映射到 1~0，匹配 ALS 原版 Aim Sweep 的采样方向。
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Aiming Values")
	float AimSweepTime = 0.5f;

	// Velocity Direction 模式下，根据移动输入方向计算出来的 yaw offset 时间。
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Aiming Values")
	float InputYawOffsetTime = 0.0f;

	// 三个 YawTime 用于 Aim Offset 在大角度左右切换时平滑过渡。
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Aiming Values")
	float ForwardYawTime = 0.0f;

	// 左侧 Aim Offset 采样时间，使用平滑后的 yaw 计算。
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Aiming Values")
	float LeftYawTime = 0.0f;

	// 右侧 Aim Offset 采样时间，使用平滑后的 yaw 计算。
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Aiming Values")
	float RightYawTime = 0.0f;
};
/*p40瞄准偏移-数据获取*/
/* p25瞄准与原地旋转 */

/*p24脚步锁定*/
/**
 * 脚步 IK 运行数据。
 * P24 先计算脚锁权重和锁定目标；P41 扩展脚底位置/旋转偏移以及盆骨补偿。
 */
USTRUCT(BlueprintType)
struct FALS_AnimGraphFootIK
{
	GENERATED_BODY()

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Foot IK")
	float FootLock_L_Alpha = 0.0f;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Foot IK")
	float FootLock_R_Alpha = 0.0f;

	// 原版使用该标记控制 FootLock 曲线何时开始和继续参与计算。
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Foot IK")
	bool bUseFootLockCurve_L = false;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Foot IK")
	bool bUseFootLockCurve_R = false;

	// 锁定目标均保存为 SkeletalMeshComponent 的组件空间变换。
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Foot IK")
	FVector FootLock_L_Location = FVector::ZeroVector;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Foot IK")
	FVector FootLock_R_Location = FVector::ZeroVector;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Foot IK")
	FRotator FootLock_L_Rotation = FRotator::ZeroRotator;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Foot IK")
	FRotator FootLock_R_Rotation = FRotator::ZeroRotator;

	/*p41脚部IK数据获取*/
	// 脚底贴地的位置偏移。它不是世界坐标，而是 AnimGraph 在原动画基础上额外叠加的修正量。
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Foot IK")
	FVector FootOffset_L_Location = FVector::ZeroVector;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Foot IK")
	FVector FootOffset_R_Location = FVector::ZeroVector;

	// 脚底贴合地面法线的旋转偏移，由 SetFootOffsets 根据 ImpactNormal 计算。
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Foot IK")
	FRotator FootOffset_L_Rotation = FRotator::ZeroRotator;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Foot IK")
	FRotator FootOffset_R_Rotation = FRotator::ZeroRotator;

	// 盆骨补偿负责跟随更低的那只脚下沉，避免 Two Bone IK 为了够地面把腿拉长。
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Foot IK")
	FVector PelvisOffset = FVector::ZeroVector;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Foot IK")
	float PelvisAlpha = 0.0f;
	/*p41脚部IK数据获取*/
};
/*p24脚步锁定*/

/* p12速度混合四方向 */
/**
 * 速度混合权重结构体 (Velocity Blend)
 * 用于控制动画蓝图中前进(F)、后退(B)、向左(L)、向右(R)四个方向动画的混合权重。
 */
USTRUCT(BlueprintType)
struct FALS_VelocityBlend
{
	GENERATED_BODY()

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "ALS|Anim Graph - Grounded")
	float F = 0.0f;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "ALS|Anim Graph - Grounded")
	float B = 0.0f;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "ALS|Anim Graph - Grounded")
	float L = 0.0f;

	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "ALS|Anim Graph - Grounded")
	float R = 0.0f;
};
/* p12速度混合四方向 */

/**
 * 陆地运动下的动画图表参数。
 */
USTRUCT(BlueprintType)
struct FALS_AnimGraphGrounded
{
	GENERATED_BODY()

	/* p21运动细节-加速动作 */
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "ALS|Anim Graph - Grounded")
	EALS_HipsDirection TrackedHipsDirection = EALS_HipsDirection::F;
	/* p21运动细节-加速动作 */

	/* p10移动检测 */
	// 是否应该播放移动循环动画
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Grounded")
	bool bShouldMove = false;
	/* p10移动检测 */

	/* p25瞄准与原地旋转 */
	// 是否播放向左原地旋转。
	// 当 AimingAngle.X 小于 RotateMinThreshold 时置为 true。
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Grounded")
	bool bRotateL = false;

	// 是否播放向右原地旋转。
	// 当 AimingAngle.X 大于 RotateMaxThreshold 时置为 true。
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Grounded")
	bool bRotateR = false;

	// 原地旋转动画播放倍率。
	// 玩家镜头转得越快，AimYawRate 越大，RotateRate 也越大。
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Grounded")
	float RotateRate = 1.0f;
	/* p25瞄准与原地旋转 */

	/*p31 原地转身*/
	// Turn In Place 播放 Slot 动画时写入的旋转缩放值。
	// 本值不是直接旋转角色，而是交给 AnimGraph：
	// NotMoving 状态中的 Modify Curve 会把 RotationScale 写进 RotationAmount 曲线。
	// Character 侧的地面旋转更新再读取 RotationAmount，最终用曲线驱动 Actor 根旋转。
	// 这样转身动画、转身角度和真实角色朝向可以保持同步。
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Grounded")
	float RotationScale = 0.0f;
	/*p31 原地转身*/

	/* p21运动细节-加速动作 */
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadWrite, Category = "ALS|Anim Graph - Grounded")
	bool bPivot = false;
	/* p21运动细节-加速动作 */

	// 行走与跑步的混合值（0 代表行走，1 代表跑步）
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Grounded")
	float WalkRunBlend = 0.0f;

	// 站立姿态下的动画播放速率
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Grounded")
	float StandingPlayRate = 1.0f;

	/*P28 八方向蹲伏蓝图*/
	// 蹲伏姿态下的动画播放速率。
	// 蹲伏八方向状态机会把这个值接到每个蹲伏移动 Sequence Player 的 Play Rate，
	// 让蹲伏动画循环速度跟角色真实移动速度同步，避免脚步滑动。
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Grounded")
	float CrouchingPlayRate = 1.0f;
	/*P28 八方向蹲伏蓝图*/

	// 步幅混合值（用于根据速度缩放步幅动画）
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Anim Graph - Grounded")
	float StrideBlend = 1.0f;
};

/*p31 原地转身*/
/**
 * Looking Direction 模式下的一次性 Turn In Place 配置。
 *
 * 与 p25 的 RotateInPlace 不同：
 * - RotateInPlace：Aiming 模式下持续驱动 Rotate L / Rotate R 状态。
 * - TurnInPlace：Looking Direction 静止时，通过 Slot 播放一次性 90/180 转身动画。
 */
USTRUCT(BlueprintType)
struct FALS_AnimTurnInPlace
{
	GENERATED_BODY()

	// 镜头/目标方向和角色身体方向的最小 yaw 偏差。
	// 只有 Abs(AimingAngle.X) 大于该值时，才开始累计 Turn In Place 延迟。
	// 低于这个角度时只用上半身 Aim Offset 表现，不播放整身转身动画。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Turn In Place")
	float TurnCheckMinAngle = 45.0f;

	// 90 度和 180 度转身动画的分界。
	// Abs(TurnAngle) 小于它选 L/R90，否则选 L/R180。
	// 默认 130：大角度背身才切 180，普通侧向偏转使用 90 动画。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Turn In Place")
	float Turn180Threshold = 130.0f;

	// 镜头 yaw 速度上限。
	// 玩家还在快速甩镜头时不触发 Turn In Place，等镜头稳定后再转身。
	// 这能避免镜头刚扫过阈值时角色立刻误转。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Turn In Place")
	float AimYawRateLimit = 50.0f;

	// 已经持续满足转身条件的时间。
	// 条件中断或不能 TurnInPlace 时清零。
	// 蓝图版里的 Elapsed Delay Time，对应 TurnInPlaceCheck 中的累计计时。
	UPROPERTY(VisibleDefaultsOnly, BlueprintReadOnly, Category = "ALS|Turn In Place")
	float ElapsedDelayTime = 0.0f;

	// 偏差角度较小时使用的延迟。
	// 配合 MaxAngleDelay 做 MapRangeClamped，让不同偏转角有不同等待时间。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Turn In Place")
	float MinAngleDelay = 0.0f;

	// 偏差角度接近 180 时使用的延迟。
	// 蓝图中 Abs(AimingAngle.X) 从 TurnCheckMinAngle 到 180 映射到 Min/Max Delay。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Turn In Place")
	float MaxAngleDelay = 0.75f;

	// 站立 90/180 左右转身资源。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Turn In Place")
	FALS_TurnInPlaceAsset N_TurnIP_L90;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Turn In Place")
	FALS_TurnInPlaceAsset N_TurnIP_R90;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Turn In Place")
	FALS_TurnInPlaceAsset N_TurnIP_L180;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Turn In Place")
	FALS_TurnInPlaceAsset N_TurnIP_R180;

	// 蹲伏 90/180 左右转身资源。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Turn In Place")
	FALS_TurnInPlaceAsset CLF_TurnIP_L90;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Turn In Place")
	FALS_TurnInPlaceAsset CLF_TurnIP_R90;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Turn In Place")
	FALS_TurnInPlaceAsset CLF_TurnIP_L180;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Turn In Place")
	FALS_TurnInPlaceAsset CLF_TurnIP_R180;
};
/*p31 原地转身*/

/* p25瞄准与原地旋转 */
/**
 * Rotate In Place 的阈值和播放速率配置。
 *
 * 逻辑关系：
 * AimingAngle.X < RotateMinThreshold -> Rotate L
 * AimingAngle.X > RotateMaxThreshold -> Rotate R
 * AimYawRate 90~270 -> RotateRate 1.15~3.0
 */
USTRUCT(BlueprintType)
struct FALS_AnimRotateInPlace
{
	GENERATED_BODY()

	// 左转触发阈值。AimingAngle.X 小于该值时触发 Rotate L。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Rotate In Place")
	float RotateMinThreshold = -50.0f;

	// 右转触发阈值。AimingAngle.X 大于该值时触发 Rotate R。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Rotate In Place")
	float RotateMaxThreshold = 50.0f;

	// AimYawRate 映射输入范围最小值。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Rotate In Place")
	float AimYawRateMinRange = 90.0f;

	// AimYawRate 映射输入范围最大值。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Rotate In Place")
	float AimYawRateMaxRange = 270.0f;

	// RotateRate 最小播放速率。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Rotate In Place")
	float MinPlayRate = 1.15f;

	// RotateRate 最大播放速率。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Rotate In Place")
	float MaxPlayRate = 3.0f;
};
/* p25瞄准与原地旋转 */

/**
 * 动画系统的主配置参数。
 */
USTRUCT(BlueprintType)
struct FALS_AnimConfiguration
{
	GENERATED_BODY()

	// 动画中预定义的行走速度（用于同步）
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Main Configuration")
	float AnimatedWalkSpeed = 150.0f;

	// 动画中预定义的跑步速度
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Main Configuration")
	float AnimatedRunSpeed = 350.0f;

	// 动画中预定义的冲刺速度
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Main Configuration")
	float AnimatedSprintSpeed = 600.0f;

	/*P28 八方向蹲伏蓝图*/
	// 动画中预定义的蹲伏移动速度。
	// CrouchingPlayRate 会用真实 Speed / AnimatedCrouchSpeed，
	// 让蹲伏八方向循环动画的播放速度匹配胶囊体实际移动速度。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Main Configuration")
	float AnimatedCrouchSpeed = 150.0f;
	/*P28 八方向蹲伏蓝图*/

	/* p12速度混合四方向 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Main Configuration")
	float VelocityBlendInterpSpeed = 12.0f;
	/* p12速度混合四方向 */

	/* p19 倾斜姿势 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Main Configuration")
	float GroundedLeanInterpSpeed = 4.0f;
	/* p19 倾斜姿势 */

	/*p36 跳跃-状态机-数据获取*/
	// 空中倾斜的插值速度，对应蓝图 UpdateInAirValues 里的 In Air Lean Interp Speed。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Main Configuration")
	float InAirLeanInterpSpeed = 4.0f;
	/*p36 跳跃-状态机-数据获取*/

	/* p21运动细节-加速动作 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Main Configuration")
	float TriggerPivotSpeedLimit = 200.0f;
	/* p21运动细节-加速动作 */

	/*p32 动态过渡*/
	// 动态过渡触发阈值。
	// 蓝图版会比较 ik_foot_l/r 与 VB foot_target_l/r 的组件空间距离：
	// 当脚 IK 骨和虚拟目标骨距离超过该值，说明当前静止姿态已经跟地面/IK 修正拉开得太多，
	// 需要播放一个短的过渡 Montage，让脚步和身体姿态重新贴合。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Main Configuration")
	float DynamicTransitionThreshold = 8.0f;
	/*p32 动态过渡*/

	/*p41脚部IK数据获取*/
	// 脚底到 IK 脚骨/脚参考点的高度。脚骨不在脚底，所以 Trace 命中点需要这段高度补偿。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Main Configuration")
	float FootHeight = 13.5f;

	// 从脚水平位置向上、向下检测地面的距离。上方确保脚在台阶/坡面上也能找到起点，下方决定最大找地距离。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Main Configuration")
	float IK_TraceDistanceAboveFoot = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Main Configuration")
	float IK_TraceDistanceBelowFoot = 45.0f;
	/*p41脚部IK数据获取*/

	/*p40瞄准偏移-数据获取*/
	// SmoothedAimingRotation 追随真实 AimingRotation 的插值速度。
	// 数值越大，上半身瞄准响应越快；数值越小，过渡越柔。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Main Configuration")
	float SmoothedAimingRotationInterpSpeed = 10.0f;

	// Velocity Direction 模式下 InputYawOffsetTime 的插值速度。
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Main Configuration")
	float InputYawOffsetInterpSpeed = 8.0f;
	/*p40瞄准偏移-数据获取*/
};
