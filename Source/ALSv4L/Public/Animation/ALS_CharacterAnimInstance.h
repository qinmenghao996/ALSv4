// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
/* p9移动步幅与走跑混合 */
#include "Library/ALS_AnimationStructLibrary.h"
/* p9移动步幅与走跑混合 */
#include "Library/ALS_CharacterEnumLibrary.h"
#include "ALS_CharacterAnimInstance.generated.h"

class AALS_BaseCharacter;
/* p9移动步幅与走跑混合 */
class UCurveFloat;
/* p9移动步幅与走跑混合 */
/* p15旋转偏移 */
class UCurveVector;
/* p15旋转偏移 */

/**
 * 
 */
UCLASS()
class ALSV4L_API UALS_CharacterAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	/* p2蹲伏与跳跃 */
	UALS_CharacterAnimInstance();

	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	/* p2蹲伏与跳跃 */

	/* p21运动细节-加速动作 */
	/** 由动画蓝图中的 Pivot Notify 事件调用。 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Event")
	void OnPivot();
	/* p21运动细节-加速动作 */

	/*p35 跳跃处理*/
	/** 由 Character 起跳事件调用，对应蓝图里的 BPI Jumped。 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Event")
	void OnJumped();
	/*p35 跳跃处理*/

	/* p23过渡动作 */
	/** 将普通动画序列包装成动态 Montage，并从 Grounded Slot 播放。 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Animation")
	void PlayTransition(const FALS_DynamicMontageParams& Parameters);
	/* p23过渡动作 */

	/*p34 翻滚处理*/
	UFUNCTION(BlueprintCallable, Category = "ALS|Animation")
	void SetGroundedEntryState(EALS_GroundedEntryState NewState);
	/*p34 翻滚处理*/

	/*p32 动态过渡*/
	// 动态过渡的播放入口，对应蓝图 PlayDynamicTransition 自定义事件。
	// ReTriggerDelay 用来模拟蓝图里的 Gate + Delay，避免距离持续超阈值时每帧重复播放 Montage。
	UFUNCTION(BlueprintCallable, Category = "ALS|Animation")
	void PlayDynamicTransition(float ReTriggerDelay, FALS_DynamicMontageParams Parameters);
	/*p32 动态过渡*/

protected:
	/* p9移动步幅与走跑混合 */
	float GetAnimCurveClamped(const FName& Name, float Bias, float ClampMin, float ClampMax) const;
	void UpdateCharacterInfo();
	/* p10移动检测 */
	bool ShouldMoveCheck() const;
	/* p10移动检测 */
	/* p25瞄准与原地旋转 */
	/** 原版条件：瞄准模式或第一人称时，静止状态允许执行 Rotate In Place 检查。 */
	bool CanRotateInPlace() const;

	/*p40瞄准偏移-数据获取*/
	/** 每帧更新瞄准角度、平滑瞄准角度、Aim Offset 采样时间和脊椎旋转。 */
	void UpdateAimingValues(float DeltaSeconds);
	/*p40瞄准偏移-数据获取*/

	/** 静止时根据 AimingAngle.X 判断是否触发 Rotate L / Rotate R，并计算 RotateRate。 */
	void RotateInPlaceCheck();
	/* p25瞄准与原地旋转 */
	/*p31 原地转身*/
	/** Looking Direction 模式下，当前动画姿态是否允许插入一次性 Turn In Place。 */
	bool CanTurnInPlace() const;

	/** 静止时检测镜头和身体 yaw 偏差，满足延迟后触发 TurnInPlace。 */
	void TurnInPlaceCheck(float DeltaSeconds);

	/** 根据目标旋转、当前站姿和角度大小选择 90/180 转身动画，并播放到对应 Slot。 */
	void TurnInPlace(FRotator TargetRotation, float PlayRateScale, float StartTime, bool bOverrideCurrent);
	/*p31 原地转身*/
	/*p32 动态过渡*/
	// 动态过渡只依赖 Enable_Transition 曲线。
	// 该曲线由当前 AnimGraph 状态写入，表示当前姿态是否允许插入 Grounded Slot 过渡动画。
	bool CanDynamicTransition() const;

	// 静止时检查左右脚 IK 骨与虚拟目标骨的距离，超阈值则播放对应动态过渡动画。
	void DynamicTransitionCheck();

	// Timer 回调，对应蓝图 Delay 完成后重新打开 Gate。
	void PlayDynamicTransitionDelay();
	/*p32 动态过渡*/
	void UpdateMovementValues(float DeltaSeconds);
	/*p36 跳跃-状态机-数据获取*/
	void UpdateInAirValues(float DeltaSeconds);
	/*p36 跳跃-状态机-数据获取*/
	/* p15旋转偏移 */
	void UpdateRotationValues();
	/* p15旋转偏移 */
	/* p19 倾斜姿势 */
	FALS_LeanAmount CalculateLeanAmount() const;
	FALS_LeanAmount InterpLeanAmount(const FALS_LeanAmount& Current, const FALS_LeanAmount& Target,
	                                 float DeltaSeconds, float InterpSpeed) const;
	/* p19 倾斜姿势 */
	/*p24脚步锁定*/
	/** 更新左右脚的锁定权重和组件空间锁定目标。 */
	void UpdateFootIK(float DeltaSeconds);

	/** 根据动画曲线捕获脚部锁定点，并在锁定期间持续更新补偿。 */
	void SetFootLocking(float DeltaSeconds, FName EnableFootIKCurve, FName FootLockCurve, FName IKFootBone,
	                    float& CurrentFootLockAlpha, bool& bUseFootLockCurve,
	                    FVector& CurrentFootLockLocation, FRotator& CurrentFootLockRotation);

	/** 抵消角色当前帧的平移和旋转，使锁定目标保持在原来的世界位置。 */
	void SetFootLockOffsets(float DeltaSeconds, FVector& LocalLocation, FRotator& LocalRotation);

	/*p41脚部IK数据获取*/
	/** 根据左右脚的目标偏移选择较低的一侧，并平滑更新盆骨下沉量。 */
	void SetPelvisIKOffset(float DeltaSeconds, const FVector& FootOffsetLTarget, const FVector& FootOffsetRTarget);

	/** 离地等不适合脚部 IK 的状态下，把脚部位置/旋转偏移平滑归零。 */
	void ResetIKOffsets(float DeltaSeconds);

	/** 单脚地面 Trace：计算脚部位置 Offset 和贴合法线的 Rotation Offset。 */
	void SetFootOffsets(float DeltaSeconds, FName EnableFootIKCurve, FName IKFootBone, FName RootBone,
	                    FVector& CurrentLocationTarget, FVector& CurrentLocationOffset,
	                    FRotator& CurrentRotationOffset);
	/*p41脚部IK数据获取*/
	/*p24脚步锁定*/
	/* p12速度混合四方向 */
	FALS_VelocityBlend CalculateVelocityBlend() const;
	FALS_VelocityBlend InterpVelocityBlend(const FALS_VelocityBlend& Current, const FALS_VelocityBlend& Target,
	                                       float DeltaSeconds, float InterpSpeed) const;
	/* p12速度混合四方向 */
	float CalculateWalkRunBlend() const;
	float CalculateStrideBlend() const;
	float CalculateStandingPlayRate() const;
	/*P28 八方向蹲伏蓝图*/
	// 计算蹲伏八方向移动循环的播放速率，对应蓝图里的 CalculateCrouchingPlayRate。
	float CalculateCrouchingPlayRate() const;
	/*P28 八方向蹲伏蓝图*/
	/*p36 跳跃-状态机-数据获取*/
	float CalculateLandPrediction() const;
	FALS_LeanAmount CalculateInAirLeanAmount() const;
	/*p36 跳跃-状态机-数据获取*/
	/* p11冲刺混合 */
	FVector CalculateRelativeAccelerationAmount() const;
	/* p11冲刺混合 */

	/* p21运动细节-加速动作 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Grounded")
	void SetTrackedHipsDirection(EALS_HipsDirection NewHipsDirection);

	void OnPivotDelay();
	/* p21运动细节-加速动作 */

	/*p35 跳跃处理*/
	void OnJumpedDelay();
	/*p35 跳跃处理*/

	/* p13八方向移动 */
	EALS_MovementDirection CalculateMovementDirection() const;
	float CalculateDiagonalScaleAmount() const;
	/* p13八方向移动 */
	/* p9移动步幅与走跑混合 */

	/* p2蹲伏与跳跃 */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Character")
	TObjectPtr<AALS_BaseCharacter> Character;

	/* p9移动步幅与走跑混合 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Character Information", meta = (ShowOnlyInnerProperties))
	FALS_AnimCharacterInformation CharacterInformation;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph - Grounded", meta = (ShowOnlyInnerProperties))
	FALS_AnimGraphGrounded Grounded;

	/*p35 跳跃处理*/
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph - In Air", meta = (ShowOnlyInnerProperties))
	FALS_AnimGraphInAir InAir;
	/*p35 跳跃处理*/

	/*p36 跳跃-状态机-数据获取*/
	// 状态机节点的属性绑定会直接查找这些扁平变量名。
	// 真实数据仍保存在 InAir 中，这里只把 InAir 相关字段提出来给蓝图状态机直接读取。
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph - In Air")
	bool Jumped = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph - In Air")
	float JumpPlayRate = 1.2f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph - In Air")
	float FallSpeed = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph - In Air")
	float LandPrediction = 1.0f;
	/*p36 跳跃-状态机-数据获取*/

	/* p25瞄准与原地旋转 */
	/*p40瞄准偏移-数据获取*/
	/** Aim Offset 和原地旋转共用的瞄准数据。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph - Aiming Values", meta = (ShowOnlyInnerProperties))
	FALS_AnimGraphAimingValues AimingValues;

	/** 平滑后的 AimingAngle，来自 SmoothedAimingRotation，而不是直接来自相机当前旋转。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph - Aiming Values")
	FVector2D SmoothedAimingAngle = FVector2D::ZeroVector;
	/*p40瞄准偏移-数据获取*/

	/** 原地旋转阈值和播放速率映射参数。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Configuration|Rotate In Place", meta = (ShowOnlyInnerProperties))
	FALS_AnimRotateInPlace RotateInPlace;
	/* p25瞄准与原地旋转 */

	/*p31 原地转身*/
	/** Looking Direction 静止时使用的一次性 Turn In Place 参数和动画资产。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Configuration|Turn In Place", meta = (ShowOnlyInnerProperties))
	FALS_AnimTurnInPlace TurnInPlaceValues;
	/*p31 原地转身*/

	/*p32 动态过渡*/
	// 左脚 IK 和左脚虚拟目标骨距离过大时，原项目播放右侧 Transition 动画来调整站姿。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Configuration|Dynamic Transition")
	TObjectPtr<UAnimSequenceBase> TransitionAnim_R = nullptr;

	// 右脚 IK 和右脚虚拟目标骨距离过大时，原项目播放左侧 Transition 动画来调整站姿。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Configuration|Dynamic Transition")
	TObjectPtr<UAnimSequenceBase> TransitionAnim_L = nullptr;
	/*p32 动态过渡*/

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Configuration", meta = (ShowOnlyInnerProperties))
	FALS_AnimConfiguration Config;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph")
	float Stride = 1.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph")
	float WalkRun = 1.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph", meta = (DisplayName = "Stride Blend"))
	float StrideBlend = 1.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph", meta = (DisplayName = "Walk Run Blend"))
	float WalkRunBlend = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph", meta = (DisplayName = "Standing Play Rate"))
	float StandingPlayRate = 1.0f;

	/*P28 八方向蹲伏蓝图*/
	// 给动画蓝图/Linked Anim Graph 读取的蹲伏播放倍率。
	// 实际数值从 Grounded.CrouchingPlayRate 镜像过来，方便蓝图版接线或调试观察。
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph", meta = (DisplayName = "Crouching Play Rate"))
	float CrouchingPlayRate = 1.0f;
	/*P28 八方向蹲伏蓝图*/
	/* p9移动步幅与走跑混合 */

	/* p11冲刺混合 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph", meta = (DisplayName = "Relative Acceleration Amount"))
	FVector RelativeAccelerationAmount = FVector::ZeroVector;
	/* p11冲刺混合 */

	/* p13八方向移动 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph")
	EALS_MovementDirection MovementDirection = EALS_MovementDirection::Forward;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph")
	float DiagonalScaleAmount = 0.0f;
	/* p13八方向移动 */

	/* p15旋转偏移 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph", meta = (DisplayName = "FYaw"))
	float FYaw = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph", meta = (DisplayName = "BYaw"))
	float BYaw = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph", meta = (DisplayName = "LYaw"))
	float LYaw = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph", meta = (DisplayName = "RYaw"))
	float RYaw = 0.0f;
	/* p15旋转偏移 */

	/* p12速度混合四方向 */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "ALS|Anim Graph", meta = (DisplayName = "Velocity Blend"))
	FALS_VelocityBlend VelocityBlend;
	/* p12速度混合四方向 */

	/* p19 倾斜姿势 */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "ALS|Anim Graph", meta = (DisplayName = "Lean Amount"))
	FALS_LeanAmount LeanAmount;
	/* p19 倾斜姿势 */

	/*p24脚步锁定*/
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph - Foot IK", meta = (ShowOnlyInnerProperties))
	FALS_AnimGraphFootIK FootIKValues;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Configuration|Foot IK")
	FName IKFootL_BoneName = TEXT("ik_foot_l");

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Configuration|Foot IK")
	FName IKFootR_BoneName = TEXT("ik_foot_r");
	/*p24脚步锁定*/

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph")
	EALS_Stance Stance = EALS_Stance::Standing;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph")
	EALS_MovementState MovementState = EALS_MovementState::None;

	/*p34 翻滚处理*/
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph")
	EALS_MovementAction MovementAction = EALS_MovementAction::None;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph")
	EALS_GroundedEntryState GroundedEntryState = EALS_GroundedEntryState::None;
	/*p34 翻滚处理*/

	/* p16速度方向 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph")
	EALS_RotationMode RotationMode = EALS_RotationMode::LookingDirection;
	/* p16速度方向 */

	/* p9移动步幅与走跑混合 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Anim Graph")
	EALS_Gait Gait = EALS_Gait::Walking;

		/* p21运动细节-加速动作 */
		FTimerHandle OnPivotTimer;
		/* p21运动细节-加速动作 */

	/*p35 跳跃处理*/
	FTimerHandle OnJumpedTimer;
	/*p35 跳跃处理*/

	/*p32 动态过渡*/
	// C++ 版的 Gate 状态。true 表示当前允许触发一次动态过渡。
	bool bCanPlayDynamicTransition = true;

	// 用 Timer 模拟蓝图 Delay，Delay 到期后重新打开 bCanPlayDynamicTransition。
	FTimerHandle PlayDynamicTransitionTimer;
	/*p32 动态过渡*/

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Blend Curves")
	TObjectPtr<UCurveFloat> StrideBlend_N_Walk = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Blend Curves")
	TObjectPtr<UCurveFloat> StrideBlend_N_Run = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Blend Curves")
	TObjectPtr<UCurveFloat> StrideBlend_C_Walk = nullptr;

	/* p13八方向移动 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Blend Curves")
	TObjectPtr<UCurveFloat> DiagonalScaleAmountCurve = nullptr;
	/* p13八方向移动 */

	/*p36 跳跃-状态机-数据获取*/
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Blend Curves")
	TObjectPtr<UCurveFloat> LandPredictionCurve = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Blend Curves")
	TObjectPtr<UCurveFloat> LeanInAirCurve = nullptr;
	/*p36 跳跃-状态机-数据获取*/

	/* p15旋转偏移 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Blend Curves", meta = (DisplayName = "Yaw Offset FB"))
	TObjectPtr<UCurveVector> YawOffset_FB = nullptr;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Blend Curves", meta = (DisplayName = "Yaw Offset LR"))
	TObjectPtr<UCurveVector> YawOffset_LR = nullptr;
	/* p15旋转偏移 */
	/* p9移动步幅与走跑混合 */
	/* p2蹲伏与跳跃 */
	
	
};
