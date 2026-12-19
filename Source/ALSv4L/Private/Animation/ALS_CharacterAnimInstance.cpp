// Fill out your copyright notice in the Description page of Project Settings.


#include "Animation/ALS_CharacterAnimInstance.h"

#include "Character/ALS_BaseCharacter.h"
/*p36 跳跃-状态机-数据获取*/
#include "Components/CapsuleComponent.h"
/*p36 跳跃-状态机-数据获取*/
/* p13八方向移动 */
#include "Library/ALS_MathLibrary.h"
/* p13八方向移动 */
/* p9移动步幅与走跑混合 */
#include "Components/SkeletalMeshComponent.h"
#include "Curves/CurveFloat.h"
/* p15旋转偏移 */
#include "Curves/CurveVector.h"
/* p15旋转偏移 */
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

static const FName NAME_BasePose_CLF(TEXT("BasePose_CLF"));
static const FName NAME_W_Gait(TEXT("W_Gait"));
/* p9移动步幅与走跑混合 */

/* p23过渡动作 */
static const FName NAME_GroundedSlot(TEXT("Grounded Slot"));
/* p23过渡动作 */

/*p36 跳跃-状态机-数据获取*/
static const FName NAME_Mask_LandPrediction(TEXT("Mask_LandPrediction"));
/*p36 跳跃-状态机-数据获取*/

/*p31 原地转身*/
// NotMoving 状态里的 Modify Curve 会写入 Enable_Transition。
// TurnInPlace 只在这条曲线接近 1 时允许触发，避免在不适合的状态插入转身 Montage。
static const FName NAME_Enable_Transition(TEXT("Enable_Transition"));
/*p31 原地转身*/

/*p32 动态过渡*/
// 动态过渡比较的是 IK 脚骨与虚拟目标骨的组件空间距离。
// 这两个虚拟骨来自 ALS 原骨架：脚 IK 表示当前实际被 IK 拉到的位置，
// VB foot_target 表示动画姿态原本期望的脚部目标。
static const FName NAME_VB_foot_target_l(TEXT("VB foot_target_l"));
static const FName NAME_VB_foot_target_r(TEXT("VB foot_target_r"));
/*p32 动态过渡*/

namespace
{
/*p31 原地转身*/
void AssignTurnInPlaceAsset(FALS_TurnInPlaceAsset& Asset, UAnimSequenceBase* Animation, float AnimatedAngle,
                            const FName& SlotName, bool bScaleTurnAngle)
{
	// 蓝图版的 ALS Turn In Place 变量默认值：
	// Animation 指向具体 TurnIP 序列，AnimatedAngle 保存该动画设计旋转角度，
	// SlotName 决定 Dynamic Montage 播放到哪个 NotMoving Slot，
	// ScaleTurnAngle 决定是否按真实 TurnAngle 缩放 RotationAmount。
	Asset.Animation = Animation;
	Asset.AnimatedAngle = AnimatedAngle;
	Asset.SlotName = SlotName;
	Asset.PlayRate = 1.2f;
	Asset.ScaleTurnAngle = bScaleTurnAngle;
}

void EnsureTurnInPlaceAsset(FALS_TurnInPlaceAsset& Asset, const TCHAR* AnimationPath, float AnimatedAngle,
                            const FName& SlotName, bool bScaleTurnAngle)
{
	// 已经保存过的 AnimBP 子类可能保留了旧的空结构体默认值，C++ 构造函数不会总是覆盖它。
	// 因此运行时再兜底一次：只要关键字段缺失，就补回蓝图版默认值。
	if (Asset.Animation && !Asset.SlotName.IsNone() && FMath::Abs(Asset.AnimatedAngle) > UE_SMALL_NUMBER)
	{
		return;
	}

	AssignTurnInPlaceAsset(Asset, LoadObject<UAnimSequenceBase>(nullptr, AnimationPath), AnimatedAngle, SlotName, bScaleTurnAngle);
}

void EnsureTurnInPlaceDefaults(FALS_AnimTurnInPlace& TurnInPlaceValues)
{
	// C++ 版复刻蓝图默认值：
	// 站立使用 (N) Turn/Rotate Slot，并开启 ScaleTurnAngle；
	// 蹲伏使用 (CLF) Turn/Rotate Slot，并关闭 ScaleTurnAngle。
	// 资产仍然从原插件内容读取，不修改 Plugins 原项目。
	static const FName NTurnSlot(TEXT("(N) Turn/Rotate"));
	static const FName CLFTurnSlot(TEXT("(CLF) Turn/Rotate"));

	EnsureTurnInPlaceAsset(
		TurnInPlaceValues.N_TurnIP_L90,
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/CharacterAssets/MannequinSkeleton/AnimationExamples/Base/TurnInPlace/ALS_N_TurnIP_L90.ALS_N_TurnIP_L90"),
		-90.0f,
		NTurnSlot,
		true);
	EnsureTurnInPlaceAsset(
		TurnInPlaceValues.N_TurnIP_R90,
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/CharacterAssets/MannequinSkeleton/AnimationExamples/Base/TurnInPlace/ALS_N_TurnIP_R90.ALS_N_TurnIP_R90"),
		90.0f,
		NTurnSlot,
		true);
	EnsureTurnInPlaceAsset(
		TurnInPlaceValues.N_TurnIP_L180,
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/CharacterAssets/MannequinSkeleton/AnimationExamples/Base/TurnInPlace/ALS_N_TurnIP_L180.ALS_N_TurnIP_L180"),
		-180.0f,
		NTurnSlot,
		true);
	EnsureTurnInPlaceAsset(
		TurnInPlaceValues.N_TurnIP_R180,
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/CharacterAssets/MannequinSkeleton/AnimationExamples/Base/TurnInPlace/ALS_N_TurnIP_R180.ALS_N_TurnIP_R180"),
		180.0f,
		NTurnSlot,
		true);

	EnsureTurnInPlaceAsset(
		TurnInPlaceValues.CLF_TurnIP_L90,
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/CharacterAssets/MannequinSkeleton/AnimationExamples/Base/TurnInPlace/ALS_CLF_TurnIP_L90.ALS_CLF_TurnIP_L90"),
		-90.0f,
		CLFTurnSlot,
		false);
	EnsureTurnInPlaceAsset(
		TurnInPlaceValues.CLF_TurnIP_R90,
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/CharacterAssets/MannequinSkeleton/AnimationExamples/Base/TurnInPlace/ALS_CLF_TurnIP_R90.ALS_CLF_TurnIP_R90"),
		90.0f,
		CLFTurnSlot,
		false);
	EnsureTurnInPlaceAsset(
		TurnInPlaceValues.CLF_TurnIP_L180,
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/CharacterAssets/MannequinSkeleton/AnimationExamples/Base/TurnInPlace/ALS_CLF_TurnIP_L180.ALS_CLF_TurnIP_L180"),
		-180.0f,
		CLFTurnSlot,
		false);
	EnsureTurnInPlaceAsset(
		TurnInPlaceValues.CLF_TurnIP_R180,
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/CharacterAssets/MannequinSkeleton/AnimationExamples/Base/TurnInPlace/ALS_CLF_TurnIP_R180.ALS_CLF_TurnIP_R180"),
		180.0f,
		CLFTurnSlot,
		false);
}
/*p31 原地转身*/

/*p32 动态过渡*/
void EnsureDynamicTransitionAsset(TObjectPtr<UAnimSequenceBase>& Asset, const TCHAR* AnimationPath)
{
	// 和 TurnInPlace 一样，AnimBP 子类可能缓存旧默认值。
	// 这里用运行时兜底保证 C++ 版没有手填蓝图默认值时，也能找到原 ALS 插件里的动态过渡动画。
	if (Asset)
	{
		return;
	}

	Asset = LoadObject<UAnimSequenceBase>(nullptr, AnimationPath);
}

void EnsureDynamicTransitionDefaults(TObjectPtr<UAnimSequenceBase>& TransitionAnim_R,
                                     TObjectPtr<UAnimSequenceBase>& TransitionAnim_L)
{
	// 原项目的两个动态过渡资源：
	// - ALS_N_Transition_R：左脚偏差大时播放，用另一侧动作把重心和脚位带回合理姿态。
	// - ALS_N_Transition_L：右脚偏差大时播放。
	// 资源只从 Plugins 内容读取，不修改原项目。
	EnsureDynamicTransitionAsset(
		TransitionAnim_R,
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/CharacterAssets/MannequinSkeleton/AnimationExamples/Base/Transitions/ALS_N_Transition_R.ALS_N_Transition_R"));
	EnsureDynamicTransitionAsset(
		TransitionAnim_L,
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/CharacterAssets/MannequinSkeleton/AnimationExamples/Base/Transitions/ALS_N_Transition_L.ALS_N_Transition_L"));
}

FALS_DynamicMontageParams MakeDynamicTransitionParams(UAnimSequenceBase* Animation)
{
	// 对齐蓝图 DynamicTransitionCheck 里 PlayDynamicTransition 节点上的默认参数：
	// Blend In / Out = 0.2，PlayRate = 1.5，StartTime = 0.8。
	// StartTime 从 0.8 秒开始播，是为了截取过渡动画中真正用于“换脚/补姿态”的片段。
	FALS_DynamicMontageParams Params;
	Params.Animation = Animation;
	Params.BlendInTime = 0.2f;
	Params.BlendOutTime = 0.2f;
	Params.PlayRate = 1.5f;
	Params.StartTime = 0.8f;
	return Params;
}
/*p32 动态过渡*/

/*p36 跳跃-状态机-数据获取*/
void EnsureBlendCurveAsset(TObjectPtr<UCurveFloat>& Asset, const TCHAR* CurvePath)
{
	// AnimBP 子类可能缓存旧默认值；如果曲线没有手动指定，就从 ALS 插件内容只读加载。
	if (Asset)
	{
		return;
	}

	Asset = LoadObject<UCurveFloat>(nullptr, CurvePath);
}

void EnsureInAirCurveDefaults(TObjectPtr<UCurveFloat>& LandPredictionCurve,
                              TObjectPtr<UCurveFloat>& LeanInAirCurve)
{
	EnsureBlendCurveAsset(
		LandPredictionCurve,
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/Data/Curves/AnimationBlendCurves/LandPredictionBlend.LandPredictionBlend"));
	EnsureBlendCurveAsset(
		LeanInAirCurve,
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/Data/Curves/AnimationBlendCurves/LeanInAirAmount.LeanInAirAmount"));
}
/*p36 跳跃-状态机-数据获取*/

}

/*p24脚步锁定*/
static const FName NAME_Enable_FootIK_L(TEXT("Enable_FootIK_L"));
static const FName NAME_Enable_FootIK_R(TEXT("Enable_FootIK_R"));
static const FName NAME_FootLock_L(TEXT("FootLock_L"));
static const FName NAME_FootLock_R(TEXT("FootLock_R"));
static const FName NAME_RotationAmount(TEXT("RotationAmount"));
/*p24脚步锁定*/
/*p41脚部IK数据获取*/
static const FName NAME_ALS_RootBone(TEXT("root"));
/*p41脚部IK数据获取*/

/* p2蹲伏与跳跃 */
UALS_CharacterAnimInstance::UALS_CharacterAnimInstance()
{
	/*p31 原地转身*/
	// C++ 类变量不会自动继承你蓝图变量里的默认资产。
	// 如果这些默认值不填，TurnInPlace 会选到空 TargetTurnAsset，随后因为 Animation 为空直接 return，
	// 表现就是 CanTurnInPlace / TurnInPlaceCheck 都可能成立，但没有播放任何自转动画。
	// 所以这里显式把蓝图版 8 个 TurnIP 变量默认值写进 C++。
	static const FName NTurnSlot(TEXT("(N) Turn/Rotate"));
	static const FName CLFTurnSlot(TEXT("(CLF) Turn/Rotate"));

	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> NTurnIPL90(
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/CharacterAssets/MannequinSkeleton/AnimationExamples/Base/TurnInPlace/ALS_N_TurnIP_L90.ALS_N_TurnIP_L90"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> NTurnIPR90(
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/CharacterAssets/MannequinSkeleton/AnimationExamples/Base/TurnInPlace/ALS_N_TurnIP_R90.ALS_N_TurnIP_R90"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> NTurnIPL180(
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/CharacterAssets/MannequinSkeleton/AnimationExamples/Base/TurnInPlace/ALS_N_TurnIP_L180.ALS_N_TurnIP_L180"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> NTurnIPR180(
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/CharacterAssets/MannequinSkeleton/AnimationExamples/Base/TurnInPlace/ALS_N_TurnIP_R180.ALS_N_TurnIP_R180"));

	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> CLFTurnIPL90(
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/CharacterAssets/MannequinSkeleton/AnimationExamples/Base/TurnInPlace/ALS_CLF_TurnIP_L90.ALS_CLF_TurnIP_L90"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> CLFTurnIPR90(
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/CharacterAssets/MannequinSkeleton/AnimationExamples/Base/TurnInPlace/ALS_CLF_TurnIP_R90.ALS_CLF_TurnIP_R90"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> CLFTurnIPL180(
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/CharacterAssets/MannequinSkeleton/AnimationExamples/Base/TurnInPlace/ALS_CLF_TurnIP_L180.ALS_CLF_TurnIP_L180"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> CLFTurnIPR180(
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/CharacterAssets/MannequinSkeleton/AnimationExamples/Base/TurnInPlace/ALS_CLF_TurnIP_R180.ALS_CLF_TurnIP_R180"));

	AssignTurnInPlaceAsset(TurnInPlaceValues.N_TurnIP_L90, NTurnIPL90.Object, -90.0f, NTurnSlot, true);
	AssignTurnInPlaceAsset(TurnInPlaceValues.N_TurnIP_R90, NTurnIPR90.Object, 90.0f, NTurnSlot, true);
	AssignTurnInPlaceAsset(TurnInPlaceValues.N_TurnIP_L180, NTurnIPL180.Object, -180.0f, NTurnSlot, true);
	AssignTurnInPlaceAsset(TurnInPlaceValues.N_TurnIP_R180, NTurnIPR180.Object, 180.0f, NTurnSlot, true);

	// 原版蓝图里蹲伏 TurnIP 的 Scale Turn Angle 默认关闭。
	AssignTurnInPlaceAsset(TurnInPlaceValues.CLF_TurnIP_L90, CLFTurnIPL90.Object, -90.0f, CLFTurnSlot, false);
	AssignTurnInPlaceAsset(TurnInPlaceValues.CLF_TurnIP_R90, CLFTurnIPR90.Object, 90.0f, CLFTurnSlot, false);
	AssignTurnInPlaceAsset(TurnInPlaceValues.CLF_TurnIP_L180, CLFTurnIPL180.Object, -180.0f, CLFTurnSlot, false);
	AssignTurnInPlaceAsset(TurnInPlaceValues.CLF_TurnIP_R180, CLFTurnIPR180.Object, 180.0f, CLFTurnSlot, false);
	EnsureTurnInPlaceDefaults(TurnInPlaceValues);
	/*p31 原地转身*/

	/*p32 动态过渡*/
	// C++ 类变量不会自动拥有蓝图里 TransitionAnim_R/L 的默认资产。
	// 这里显式绑定原 ALS 动态过渡动画，否则 DynamicTransitionCheck 条件成立也只会播放空 Montage。
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> TransitionR(
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/CharacterAssets/MannequinSkeleton/AnimationExamples/Base/Transitions/ALS_N_Transition_R.ALS_N_Transition_R"));
	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> TransitionL(
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/CharacterAssets/MannequinSkeleton/AnimationExamples/Base/Transitions/ALS_N_Transition_L.ALS_N_Transition_L"));
	TransitionAnim_R = TransitionR.Object;
	TransitionAnim_L = TransitionL.Object;
	EnsureDynamicTransitionDefaults(TransitionAnim_R, TransitionAnim_L);
	/*p32 动态过渡*/

	/*p36 跳跃-状态机-数据获取*/
	// 蓝图版在变量默认值里指定这两条曲线：
	// LandPredictionBlend：根据落地 Trace 的 Hit.Time 输出落地预判权重。
	// LeanInAirAmount：根据 FallSpeed 调整空中倾斜倍率。
	static ConstructorHelpers::FObjectFinder<UCurveFloat> LandPredictionBlend(
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/Data/Curves/AnimationBlendCurves/LandPredictionBlend.LandPredictionBlend"));
	static ConstructorHelpers::FObjectFinder<UCurveFloat> LeanInAirAmount(
		TEXT("/ALSV4_CPP/AdvancedLocomotionV4/Data/Curves/AnimationBlendCurves/LeanInAirAmount.LeanInAirAmount"));
	LandPredictionCurve = LandPredictionBlend.Object;
	LeanInAirCurve = LeanInAirAmount.Object;
	EnsureInAirCurveDefaults(LandPredictionCurve, LeanInAirCurve);
	/*p36 跳跃-状态机-数据获取*/

}

void UALS_CharacterAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	/*p31 原地转身*/
	// AnimBP 子类可能缓存了旧默认值；初始化时再兜底一次，确保运行时能选到有效 Turn Asset。
	EnsureTurnInPlaceDefaults(TurnInPlaceValues);
	/*p31 原地转身*/

	/*p32 动态过渡*/
	// AnimBP 子类同样可能缓存空的 TransitionAnim_R/L；初始化阶段再兜底一次。
	EnsureDynamicTransitionDefaults(TransitionAnim_R, TransitionAnim_L);
	bCanPlayDynamicTransition = true;
	/*p32 动态过渡*/

	/*p36 跳跃-状态机-数据获取*/
	// 和前面动态过渡资源一样，初始化阶段再兜底一次，保证 p36 的空中数据曲线有效。
	EnsureInAirCurveDefaults(LandPredictionCurve, LeanInAirCurve);
	/*p36 跳跃-状态机-数据获取*/

	Character = Cast<AALS_BaseCharacter>(TryGetPawnOwner());
	/*p35 跳跃处理*/
	if (Character)
	{
		Character->OnJumpedDelegate.AddUniqueDynamic(this, &UALS_CharacterAnimInstance::OnJumped);
	}
	/*p35 跳跃处理*/
}

void UALS_CharacterAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	if (!Character)
	{
		Character = Cast<AALS_BaseCharacter>(TryGetPawnOwner());
		/*p35 跳跃处理*/
		if (Character)
		{
			Character->OnJumpedDelegate.AddUniqueDynamic(this, &UALS_CharacterAnimInstance::OnJumped);
		}
		/*p35 跳跃处理*/
	}

	// DeltaSeconds 为 0 时跳过，避免插值和速率计算出现无意义更新。
	if (!Character || DeltaSeconds == 0.0f)
	{
		return;
	}

	/* p9移动步幅与走跑混合 */
	// 从 Character 同步速度、输入、瞄准旋转、状态枚举等数据。
	UpdateCharacterInfo();

	/* p25瞄准与原地旋转 */
	/*p40瞄准偏移-数据获取*/
	// 本章核心之一：每帧先更新瞄准角度。
	// RotateInPlaceCheck 后面会使用 AimingValues.AimingAngle.X 判断左右原地旋转。
	UpdateAimingValues(DeltaSeconds);
	/*p40瞄准偏移-数据获取*/
	/* p25瞄准与原地旋转 */

	/*p24脚步锁定*/
	// 与原版 ALS 一致，脚锁数据在通用动画更新阶段每帧计算，不依赖 ShouldMove。
	UpdateFootIK(DeltaSeconds);
	/*p24脚步锁定*/

	if (MovementState == EALS_MovementState::Grounded)
	{
		/* p10移动检测 */
		const bool bPreviousShouldMove = Grounded.bShouldMove;
		Grounded.bShouldMove = ShouldMoveCheck();

		// 从静止切到移动时，清掉原地旋转标记。
		// 否则刚开始移动的那一帧可能残留 RotateL / RotateR。
		if (!bPreviousShouldMove && Grounded.bShouldMove)
		{
			Grounded.bRotateL = false;
			Grounded.bRotateR = false;
			/*p31 原地转身*/
			// 对应蓝图 ML_DoWhile 的 Change to True：
			// 只要从静止进入移动，就清掉本章 Turn In Place 的延迟计时。
			TurnInPlaceValues.ElapsedDelayTime = 0.0f;
			/*p31 原地转身*/
		}

		if (Grounded.bShouldMove)
		{
			UpdateMovementValues(DeltaSeconds);
			/* p15旋转偏移 */
			UpdateRotationValues();
			/* p15旋转偏移 */
		}
		/* p25瞄准与原地旋转 */
		else
		{
			// 静止状态才执行 Rotate In Place。
			// 移动时身体朝向由移动旋转逻辑处理，不在这里触发原地旋转动画。
			if (CanRotateInPlace())
			{
				RotateInPlaceCheck();
			}
			else
			{
				Grounded.bRotateL = false;
				Grounded.bRotateR = false;
			}
			/*p31 原地转身*/
			// Turn In Place 是 Looking Direction 静止时的一次性转身逻辑。
			// 它和上面的 RotateInPlaceCheck 分开：
			// - RotateInPlaceCheck：Aiming 模式下持续驱动 Rotate L / Rotate R 状态。
			// - TurnInPlaceCheck：Looking Direction 模式下延迟触发一次性 Turn Montage。
			// 蓝图里这部分在 ML_DoWhile 的 While False 分支后执行：
			// 角色不移动时，先检查 Aiming 的 RotateInPlace，再检查 LookingDirection 的 TurnInPlace。
			if (CanTurnInPlace())
			{
				TurnInPlaceCheck(DeltaSeconds);
			}
			else
			{
				TurnInPlaceValues.ElapsedDelayTime = 0.0f;
			}
			/*p31 原地转身*/

			/*p32 动态过渡*/
			// 蓝图里 DynamicTransitionCheck 放在 ML_DoWhile 的 While False 分支，
			// 也就是角色 Grounded 且 NotMoving 时执行。
			// 它解决的不是转身，而是静止时地面起伏导致 IK 脚位和动画原脚位偏差过大的问题。
			if (CanDynamicTransition())
			{
				DynamicTransitionCheck();
			}
			/*p32 动态过渡*/
		}
		/* p25瞄准与原地旋转 */
		/* p10移动检测 */
	}
	else
	{
		// 非 Grounded 状态不执行本章的原地旋转。
		Grounded.bShouldMove = false;
		Grounded.bRotateL = false;
		Grounded.bRotateR = false;
		/*p31 原地转身*/
		TurnInPlaceValues.ElapsedDelayTime = 0.0f;
		/*p31 原地转身*/

		/*p36 跳跃-状态机-数据获取*/
		// 对应 AnimBP 的 Switch on MovementState -> In Air 分支。
		// 只有空中状态才持续计算下落速度、落地预判和空中倾斜。
		if (MovementState == EALS_MovementState::InAir)
		{
			UpdateInAirValues(DeltaSeconds);
		}
		/*p36 跳跃-状态机-数据获取*/
	}
	/* p9移动步幅与走跑混合 */
}
/* p2蹲伏与跳跃 */

/* p21运动细节-加速动作 */
void UALS_CharacterAnimInstance::SetTrackedHipsDirection(EALS_HipsDirection NewHipsDirection)
{
	Grounded.TrackedHipsDirection = NewHipsDirection;
}

void UALS_CharacterAnimInstance::OnPivot()
{
	Grounded.bPivot = CharacterInformation.Speed < Config.TriggerPivotSpeedLimit;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			OnPivotTimer,
			this,
			&UALS_CharacterAnimInstance::OnPivotDelay,
			0.1f,
			false);
	}
}

void UALS_CharacterAnimInstance::OnPivotDelay()
{
	Grounded.bPivot = false;
}
/* p21运动细节-加速动作 */

/*p35 跳跃处理*/
void UALS_CharacterAnimInstance::OnJumped()
{
	InAir.bJumped = true;
	InAir.JumpPlayRate =
		FMath::GetMappedRangeValueClamped<float, float>({0.0f, 600.0f}, {1.2f, 1.5f}, CharacterInformation.Speed);
	/*p36 跳跃-状态机-数据获取*/
	Jumped = InAir.bJumped;
	JumpPlayRate = InAir.JumpPlayRate;
	/*p36 跳跃-状态机-数据获取*/

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			OnJumpedTimer,
			this,
			&UALS_CharacterAnimInstance::OnJumpedDelay,
			0.1f,
			false);
	}
}

void UALS_CharacterAnimInstance::OnJumpedDelay()
{
	InAir.bJumped = false;
	/*p36 跳跃-状态机-数据获取*/
	Jumped = InAir.bJumped;
	/*p36 跳跃-状态机-数据获取*/
}
/*p35 跳跃处理*/

/* p23过渡动作 */
void UALS_CharacterAnimInstance::PlayTransition(const FALS_DynamicMontageParams& Parameters)
{
	if (!Parameters.Animation)
	{
		return;
	}

	PlaySlotAnimationAsDynamicMontage(
		Parameters.Animation,
		NAME_GroundedSlot,
		Parameters.BlendInTime,
		Parameters.BlendOutTime,
		Parameters.PlayRate,
		1,
		0.0f,
		Parameters.StartTime);
}
/* p23过渡动作 */

/*p34 翻滚处理*/
void UALS_CharacterAnimInstance::SetGroundedEntryState(EALS_GroundedEntryState NewState)
{
	GroundedEntryState = NewState;
}
/*p34 翻滚处理*/

/*p32 动态过渡*/
void UALS_CharacterAnimInstance::PlayDynamicTransition(float ReTriggerDelay, FALS_DynamicMontageParams Parameters)
{
	// 对应蓝图 PlayDynamicTransition：
	// Sequence 的一路进入 Gate，另一路用 Delay 控制 Gate 何时重新打开。
	// C++ 版用 bCanPlayDynamicTransition 表示 Gate 是否打开，用 Timer 表示 ReTriggerDelay 冷却。
	if (!bCanPlayDynamicTransition || !Parameters.Animation)
	{
		return;
	}

	bCanPlayDynamicTransition = false;
	PlayTransition(Parameters);

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			PlayDynamicTransitionTimer,
			this,
			&UALS_CharacterAnimInstance::PlayDynamicTransitionDelay,
			ReTriggerDelay,
			false);
	}
	else
	{
		bCanPlayDynamicTransition = true;
	}
}

void UALS_CharacterAnimInstance::PlayDynamicTransitionDelay()
{
	// Timer 到期后重新打开 Gate。
	// 如果地形/IK 偏差仍然超过阈值，下一次 DynamicTransitionCheck 才允许再次触发。
	bCanPlayDynamicTransition = true;
}
/*p32 动态过渡*/

/* p9移动步幅与走跑混合 */
float UALS_CharacterAnimInstance::GetAnimCurveClamped(const FName& Name, float Bias, float ClampMin,
                                                      float ClampMax) const
{
	return FMath::Clamp(GetCurveValue(Name) + Bias, ClampMin, ClampMax);
}

void UALS_CharacterAnimInstance::UpdateCharacterInfo()
{
	/*p40瞄准偏移-数据获取*/
	Character->GetEssentialValue(
		CharacterInformation.Velocity,
		CharacterInformation.Acceleration,
		CharacterInformation.MovementInput,
		CharacterInformation.bIsMoving,
		CharacterInformation.bHasMovementInput,
		CharacterInformation.Speed,
		CharacterInformation.MovementInputAmount,
		CharacterInformation.AimingRotation,
		CharacterInformation.AimYawRate);
	/*p40瞄准偏移-数据获取*/

	CharacterInformation.CharacterActorRotation = Character->GetActorRotation();
	// 本章新增：同步第一/第三人称状态，用于 CanRotateInPlace。
	CharacterInformation.ViewMode = Character->GetViewMode();

	/* p16速度方向 */
	Character->GetCurrentStates(MovementState, Stance, Gait, RotationMode);
	/*p34 翻滚处理*/
	MovementAction = Character->GetMovementAction();
	/*p34 翻滚处理*/
	/* p16速度方向 */
}

/* p10移动检测 */
bool UALS_CharacterAnimInstance::ShouldMoveCheck() const
{
	return (CharacterInformation.bIsMoving && CharacterInformation.bHasMovementInput) ||
		CharacterInformation.Speed > 150.0f;
}
/* p10移动检测 */

/* p25瞄准与原地旋转 */
bool UALS_CharacterAnimInstance::CanRotateInPlace() const
{
	// 原版 ALS 逻辑：
	// 1. Aiming 模式允许 Rotate In Place；
	// 2. FirstPerson 也允许 Rotate In Place。
	// 第一人称下即使不是 Aiming，也需要身体能跟随视角修正。
	return RotationMode == EALS_RotationMode::Aiming ||
		CharacterInformation.ViewMode == EALS_ViewMode::FirstPerson;
}

/*p31 原地转身*/
bool UALS_CharacterAnimInstance::CanTurnInPlace() const
{
	// 对应蓝图 CanTurnInPlace：
	// RotationMode == LookingDirection && ViewMode == ThirdPerson && Enable_Transition > 0.99。
	//
	// 注意它和 CanRotateInPlace 的用途不同：
	// CanRotateInPlace 只服务 Aiming 模式下的持续 Rotate L / Rotate R；
	// CanTurnInPlace 服务 Looking Direction 静止时的一次性 Turn Montage。
	//
	// Enable_Transition 来自 AnimGraph 当前状态的曲线修改。
	// 只有 NotMoving 这类允许插入转身动画的状态把它写到 1 时，C++ 才会继续检测转身。
	return RotationMode == EALS_RotationMode::LookingDirection &&
		CharacterInformation.ViewMode == EALS_ViewMode::ThirdPerson &&
		GetCurveValue(NAME_Enable_Transition) >= 0.99f;
}
/*p31 原地转身*/

/*p32 动态过渡*/
bool UALS_CharacterAnimInstance::CanDynamicTransition() const
{
	// 对应蓝图 CanDynamicTransition：
	// GetCurveValue("Enable_Transition") > 0.99。
	// Enable_Transition 由当前 AnimGraph 状态写入，只有 NotMoving 等允许过渡的姿态会给到 1。
	// 这样动态过渡不会插进移动循环、空中、布娃娃等不该播放 Grounded Slot 的状态。
	return GetCurveValue(NAME_Enable_Transition) >= 0.99f;
}

void UALS_CharacterAnimInstance::DynamicTransitionCheck()
{
	EnsureDynamicTransitionDefaults(TransitionAnim_R, TransitionAnim_L);

	USkeletalMeshComponent* MeshComponent = GetOwningComponent();
	if (!MeshComponent)
	{
		return;
	}

	// 蓝图 DynamicTransitionCheck 的 Then 0：
	// 比较 ik_foot_l 与 VB foot_target_l 的组件空间距离。
	// 如果距离大于 DynamicTransitionThreshold，说明左脚 IK 被地面拉开的幅度较大。
	// 原项目这里播放 TransitionAnim_R，用右侧过渡动作修正整体站姿。
	const FVector LeftIKLocation = MeshComponent->GetSocketTransform(IKFootL_BoneName, RTS_Component).GetLocation();
	const FVector LeftTargetLocation = MeshComponent->GetSocketTransform(NAME_VB_foot_target_l, RTS_Component).GetLocation();
	const float LeftFootDistance = FVector::Distance(LeftIKLocation, LeftTargetLocation);

	if (LeftFootDistance > Config.DynamicTransitionThreshold)
	{
		PlayDynamicTransition(0.1f, MakeDynamicTransitionParams(TransitionAnim_R));
	}

	// 蓝图 DynamicTransitionCheck 的 Then 1：
	// 比较 ik_foot_r 与 VB foot_target_r 的组件空间距离。
	// 右脚偏差过大时播放 TransitionAnim_L，和原项目保持一致。
	const FVector RightIKLocation = MeshComponent->GetSocketTransform(IKFootR_BoneName, RTS_Component).GetLocation();
	const FVector RightTargetLocation = MeshComponent->GetSocketTransform(NAME_VB_foot_target_r, RTS_Component).GetLocation();
	const float RightFootDistance = FVector::Distance(RightIKLocation, RightTargetLocation);

	if (RightFootDistance > Config.DynamicTransitionThreshold)
	{
		PlayDynamicTransition(0.1f, MakeDynamicTransitionParams(TransitionAnim_L));
	}
}
/*p32 动态过渡*/

void UALS_CharacterAnimInstance::UpdateAimingValues(float DeltaSeconds)
{
	/*p40瞄准偏移-数据获取*/
	// 先平滑 AimingRotation。
	// 这样 Aim Offset 不会完全跟着相机瞬间跳变。
	AimingValues.SmoothedAimingRotation = FMath::RInterpTo(
		AimingValues.SmoothedAimingRotation,
		CharacterInformation.AimingRotation,
		DeltaSeconds,
		Config.SmoothedAimingRotationInterpSpeed);

	// 计算真实瞄准角度：
	// 镜头/瞄准方向 - 角色身体方向 = 相对瞄准偏角。
	FRotator Delta = CharacterInformation.AimingRotation - CharacterInformation.CharacterActorRotation;
	Delta.Normalize();

	// X 保存 Yaw，控制左右；Y 保存 Pitch，控制上下。
	AimingValues.AimingAngle.X = Delta.Yaw;
	AimingValues.AimingAngle.Y = Delta.Pitch;

	// 再计算平滑版瞄准角度，用于 Aim Offset 的左右/前向时间。
	Delta = AimingValues.SmoothedAimingRotation - CharacterInformation.CharacterActorRotation;
	Delta.Normalize();
	SmoothedAimingAngle.X = Delta.Yaw;
	SmoothedAimingAngle.Y = Delta.Pitch;

	if (RotationMode != EALS_RotationMode::VelocityDirection)
	{
		// 非速度方向模式下，使用 Pitch 驱动 Aim Offset 上下扫动。
		// Pitch -90~90 映射到 1~0，匹配 ALS 原版 Aim Sweep 的采样方向。
		AimingValues.AimSweepTime = FMath::GetMappedRangeValueClamped<float, float>(
			{-90.0f, 90.0f},
			{1.0f, 0.0f},
			AimingValues.AimingAngle.Y);

		// 把 yaw 偏移分摊到脊椎上。
		// 除以 4 是 ALS 的经验值，让扭身更柔和。
		AimingValues.SpineRotation.Roll = 0.0f;
		AimingValues.SpineRotation.Pitch = 0.0f;
		AimingValues.SpineRotation.Yaw = AimingValues.AimingAngle.X / 4.0f;
	}
	else if (CharacterInformation.bHasMovementInput)
	{
		// Velocity Direction 模式下，不直接用瞄准方向驱动身体；
		// 而是根据移动输入方向计算输入 yaw offset。
		Delta = CharacterInformation.MovementInput.ToOrientationRotator() - CharacterInformation.CharacterActorRotation;
		Delta.Normalize();

		// 输入方向相对身体方向的 yaw 偏差，映射为 0~1 的采样时间。
		const float InputYawOffsetTarget = FMath::GetMappedRangeValueClamped<float, float>(
			{-180.0f, 180.0f},
			{0.0f, 1.0f},
			Delta.Yaw);

		AimingValues.InputYawOffsetTime = FMath::FInterpTo(
			AimingValues.InputYawOffsetTime,
			InputYawOffsetTarget,
			DeltaSeconds,
			Config.InputYawOffsetInterpSpeed);
	}

	// 将平滑后的 yaw 拆成三个时间值。
	// 这些值用于 Aim Offset 在大角度左右切换时平滑过渡。
	AimingValues.LeftYawTime = FMath::GetMappedRangeValueClamped<float, float>(
		{0.0f, 180.0f},
		{0.5f, 0.0f},
		FMath::Abs(SmoothedAimingAngle.X));

	AimingValues.RightYawTime = FMath::GetMappedRangeValueClamped<float, float>(
		{0.0f, 180.0f},
		{0.5f, 1.0f},
		FMath::Abs(SmoothedAimingAngle.X));

	AimingValues.ForwardYawTime = FMath::GetMappedRangeValueClamped<float, float>(
		{-180.0f, 180.0f},
		{0.0f, 1.0f},
		SmoothedAimingAngle.X);
	/*p40瞄准偏移-数据获取*/
}

void UALS_CharacterAnimInstance::RotateInPlaceCheck()
{
	// AimingAngle.X 是镜头方向相对角色身体方向的 yaw 差。
	// 小于 -50，说明镜头明显偏到角色左侧，需要左转。
	Grounded.bRotateL = AimingValues.AimingAngle.X < RotateInPlace.RotateMinThreshold;

	// 大于 50，说明镜头明显偏到角色右侧，需要右转。
	Grounded.bRotateR = AimingValues.AimingAngle.X > RotateInPlace.RotateMaxThreshold;

	if (Grounded.bRotateL || Grounded.bRotateR)
	{
		// 根据 AimYawRate 动态调整原地旋转动画播放速度。
		// 镜头转得慢：AimYawRate 接近 90，播放速率接近 1.15；
		// 镜头转得快：AimYawRate 接近 270，播放速率接近 3.0。
		Grounded.RotateRate = FMath::GetMappedRangeValueClamped<float, float>(
			{RotateInPlace.AimYawRateMinRange, RotateInPlace.AimYawRateMaxRange},
			{RotateInPlace.MinPlayRate, RotateInPlace.MaxPlayRate},
			CharacterInformation.AimYawRate);
	}
}
/* p25瞄准与原地旋转 */

/*p31 原地转身*/
void UALS_CharacterAnimInstance::TurnInPlaceCheck(float DeltaSeconds)
{
	// 对应蓝图左侧 Branch：
	// Abs(AimingAngle.X) > TurnCheckMinAngle && AimYawRate < AimYawRateLimit。
	// 前者保证镜头和身体的 yaw 偏差足够大，后者保证玩家已经停止快速甩镜头。
	// 这里必须用 Abs，因为左转偏角为负、右转偏角为正，触发条件只关心偏差大小。
	const float AbsAimAngle = FMath::Abs(AimingValues.AimingAngle.X);
	if (AbsAimAngle <= TurnInPlaceValues.TurnCheckMinAngle ||
		CharacterInformation.AimYawRate >= TurnInPlaceValues.AimYawRateLimit)
	{
		TurnInPlaceValues.ElapsedDelayTime = 0.0f;
		return;
	}

	// 条件持续成立才累计时间；只要中途条件断开，上面就会清零。
	TurnInPlaceValues.ElapsedDelayTime += DeltaSeconds;

	// 对应蓝图 Map Range Clamped：
	// 角度刚超过阈值时使用 MinAngleDelay，角度接近 180 时使用 MaxAngleDelay。
	// 这样小角度偏头不会马上转，大角度背身会更快触发。
	// 如果条件中途断开，ElapsedDelayTime 会被上面的分支清零，相当于蓝图重新等待。
	const float DelayTime = FMath::GetMappedRangeValueClamped<float, float>(
		{TurnInPlaceValues.TurnCheckMinAngle, 180.0f},
		{TurnInPlaceValues.MinAngleDelay, TurnInPlaceValues.MaxAngleDelay},
		AbsAimAngle);

	if (TurnInPlaceValues.ElapsedDelayTime > DelayTime)
	{
		// 只把 AimingRotation 的 Yaw 作为目标方向，避免 Pitch/Roll 干扰角色地面转身。
		FRotator TurnTargetRotation = CharacterInformation.AimingRotation;
		TurnTargetRotation.Roll = 0.0f;
		TurnTargetRotation.Pitch = 0.0f;

		TurnInPlace(TurnTargetRotation, 1.0f, 0.0f, false);
	}
}

void UALS_CharacterAnimInstance::TurnInPlace(FRotator TargetRotation, float PlayRateScale, float StartTime,
                                             bool bOverrideCurrent)
{
	EnsureTurnInPlaceDefaults(TurnInPlaceValues);

	// Step 1：计算本次需要补齐的 yaw。
	// TargetRotation 通常来自 AimingRotation；ActorRotation 是角色身体当前朝向。
	// Delta.Normalize 会把 yaw 规整到 -180~180，方便后面用正负判断左右。
	FRotator Delta = TargetRotation - CharacterInformation.CharacterActorRotation;
	Delta.Normalize();
	const float TurnAngle = Delta.Yaw;

	// Step 2：根据站姿、左右方向、角度大小选择 Turn Asset。
	// TurnAngle < 0 表示目标在身体左侧，TurnAngle > 0 表示目标在身体右侧。
	// 站立和蹲伏使用不同资源，Slot 也不同：
	// Standing -> N_TurnIP_* -> "(N) Turn/Rotate"；
	// Crouching -> CLF_TurnIP_* -> "(CLF) Turn/Rotate"。
	FALS_TurnInPlaceAsset TargetTurnAsset;
	const bool bUse90DegreeTurn = FMath::Abs(TurnAngle) < TurnInPlaceValues.Turn180Threshold;
	const bool bTurnLeft = TurnAngle < 0.0f;

	if (Stance == EALS_Stance::Standing)
	{
		if (bUse90DegreeTurn)
		{
			TargetTurnAsset = bTurnLeft ? TurnInPlaceValues.N_TurnIP_L90 : TurnInPlaceValues.N_TurnIP_R90;
		}
		else
		{
			TargetTurnAsset = bTurnLeft ? TurnInPlaceValues.N_TurnIP_L180 : TurnInPlaceValues.N_TurnIP_R180;
		}
	}
	else
	{
		if (bUse90DegreeTurn)
		{
			TargetTurnAsset = bTurnLeft ? TurnInPlaceValues.CLF_TurnIP_L90 : TurnInPlaceValues.CLF_TurnIP_R90;
		}
		else
		{
			TargetTurnAsset = bTurnLeft ? TurnInPlaceValues.CLF_TurnIP_L180 : TurnInPlaceValues.CLF_TurnIP_R180;
		}
	}

	// Step 3：播放到对应 Turn/Rotate Slot。
	// 蓝图里是 Override || !IsPlayingSlotAnimation；这里保持同样语义。
	// 如果同一个 Slot 动画已经在播，且外部没有要求强制覆盖，就不重复播放。
	if (!TargetTurnAsset.Animation || TargetTurnAsset.SlotName.IsNone())
	{
		UE_LOG(LogTemp, Warning, TEXT("TurnInPlace skipped: Missing turn asset. Stance=%d TurnAngle=%.2f Use90=%d TurnLeft=%d Animation=%s Slot=%s"),
		       static_cast<int32>(Stance),
		       TurnAngle,
		       bUse90DegreeTurn,
		       bTurnLeft,
		       *GetNameSafe(TargetTurnAsset.Animation),
		       *TargetTurnAsset.SlotName.ToString());
		return;
	}

	if (!bOverrideCurrent && IsPlayingSlotAnimation(TargetTurnAsset.Animation, TargetTurnAsset.SlotName))
	{
		return;
	}

	PlaySlotAnimationAsDynamicMontage(
		TargetTurnAsset.Animation,
		TargetTurnAsset.SlotName,
		0.2f,
		0.2f,
		TargetTurnAsset.PlayRate * PlayRateScale,
		1,
		0.0f,
		StartTime);

	// Step 4：计算 RotationScale。
	// AnimGraph 的 NotMoving 状态会把 RotationScale 写进 RotationAmount 曲线，
	// Character 侧再读取 RotationAmount 做根旋转。
	if (TargetTurnAsset.ScaleTurnAngle)
	{
		// 站立 TurnIP 默认开启 ScaleTurnAngle。
		// 例：实际 TurnAngle 是 100 度，使用 90 度动画，则 RotationScale 约等于 100/90*PlayRate，
		// 让曲线驱动的根旋转补齐真实目标角度。
		const float SafeAnimatedAngle = FMath::Abs(TargetTurnAsset.AnimatedAngle) > UE_SMALL_NUMBER
			                                ? TargetTurnAsset.AnimatedAngle
			                                : (TurnAngle < 0.0f ? -UE_SMALL_NUMBER : UE_SMALL_NUMBER);
		Grounded.RotationScale = (TurnAngle / SafeAnimatedAngle) * TargetTurnAsset.PlayRate * PlayRateScale;
	}
	else
	{
		// 蹲伏 TurnIP 默认关闭 ScaleTurnAngle。
		// 此时按动画原本曲线量旋转，只乘播放速率，保持蹲伏转身动画自己的表现。
		Grounded.RotationScale = TargetTurnAsset.PlayRate * PlayRateScale;
	}
}
/*p31 原地转身*/

void UALS_CharacterAnimInstance::UpdateMovementValues(float DeltaSeconds)
{
	/* p12速度混合四方向 */
	VelocityBlend = InterpVelocityBlend(
		VelocityBlend,
		CalculateVelocityBlend(),
		DeltaSeconds,
		Config.VelocityBlendInterpSpeed);
	/* p12速度混合四方向 */

	/* p13八方向移动 */
	DiagonalScaleAmount = CalculateDiagonalScaleAmount();
	MovementDirection = CalculateMovementDirection();
	/* p13八方向移动 */

	Grounded.WalkRunBlend = CalculateWalkRunBlend();
	Grounded.StrideBlend = CalculateStrideBlend();
	Grounded.StandingPlayRate = CalculateStandingPlayRate();
	/*P28 八方向蹲伏蓝图*/
	// 蹲伏八方向状态机使用独立的播放倍率。
	// 它和 StandingPlayRate 分开计算，因为蹲伏动画有自己的设计速度 AnimatedCrouchSpeed。
	Grounded.CrouchingPlayRate = CalculateCrouchingPlayRate();
	/*P28 八方向蹲伏蓝图*/
	/* p11冲刺混合 */
	RelativeAccelerationAmount = CalculateRelativeAccelerationAmount();
	/* p11冲刺混合 */

	/* p19 倾斜姿势 */
	LeanAmount = InterpLeanAmount(
		LeanAmount,
		CalculateLeanAmount(),
		DeltaSeconds,
		Config.GroundedLeanInterpSpeed);
	/* p19 倾斜姿势 */

	WalkRunBlend = Grounded.WalkRunBlend;
	StrideBlend = Grounded.StrideBlend;
	StandingPlayRate = Grounded.StandingPlayRate;
	/*P28 八方向蹲伏蓝图*/
	// 保留一个扁平变量，方便 AnimGraph 或 Linked Anim Graph 像蓝图版一样直接取值。
	CrouchingPlayRate = Grounded.CrouchingPlayRate;
	/*P28 八方向蹲伏蓝图*/

	WalkRun = WalkRunBlend;
	Stride = StrideBlend;
}

/*p36 跳跃-状态机-数据获取*/
void UALS_CharacterAnimInstance::UpdateInAirValues(float DeltaSeconds)
{
	// 对应蓝图 UpdateInAirValues：
	// 1. 记录当前 Z 速度，给跳跃/下落/落地状态机判断上升和下落阶段。
	InAir.FallSpeed = CharacterInformation.Velocity.Z;
	/*p36 跳跃-状态机-数据获取*/
	FallSpeed = InAir.FallSpeed;
	/*p36 跳跃-状态机-数据获取*/

	// 2. 通过朝速度方向的胶囊扫掠预测可行走落点，用于提前混合落地准备动作。
	InAir.LandPrediction = CalculateLandPrediction();
	/*p36 跳跃-状态机-数据获取*/
	LandPrediction = InAir.LandPrediction;
	/*p36 跳跃-状态机-数据获取*/

	// 3. 根据本地速度计算空中倾斜目标，再用独立的 InAirLeanInterpSpeed 平滑到当前 LeanAmount。
	LeanAmount = InterpLeanAmount(
		LeanAmount,
		CalculateInAirLeanAmount(),
		DeltaSeconds,
		Config.InAirLeanInterpSpeed);
}
/*p36 跳跃-状态机-数据获取*/

/* p15旋转偏移 */
void UALS_CharacterAnimInstance::UpdateRotationValues()
{
	if (!Character)
	{
		FYaw = 0.0f;
		BYaw = 0.0f;
		LYaw = 0.0f;
		RYaw = 0.0f;
		return;
	}

	const FRotator VelocityRotation = CharacterInformation.Velocity.ToOrientationRotator();
	FRotator Delta = VelocityRotation - CharacterInformation.CharacterActorRotation;
	Delta.Normalize();

	if (YawOffset_FB)
	{
		const FVector YawOffsetFB = YawOffset_FB->GetVectorValue(Delta.Yaw);
		FYaw = YawOffsetFB.X;
		BYaw = YawOffsetFB.Y;
	}
	else
	{
		FYaw = 0.0f;
		BYaw = 0.0f;
	}

	if (YawOffset_LR)
	{
		const FVector YawOffsetLR = YawOffset_LR->GetVectorValue(Delta.Yaw);
		LYaw = YawOffsetLR.X;
		RYaw = YawOffsetLR.Y;
	}
	else
	{
		LYaw = 0.0f;
		RYaw = 0.0f;
	}
}
/* p15旋转偏移 */

/*p24脚步锁定*/
void UALS_CharacterAnimInstance::UpdateFootIK(float DeltaSeconds)
{
	/*p41脚部IK数据获取*/
	FVector FootOffsetLTarget = FVector::ZeroVector;
	FVector FootOffsetRTarget = FVector::ZeroVector;
	/*p41脚部IK数据获取*/

	SetFootLocking(
		DeltaSeconds,
		NAME_Enable_FootIK_L,
		NAME_FootLock_L,
		IKFootL_BoneName,
		FootIKValues.FootLock_L_Alpha,
		FootIKValues.bUseFootLockCurve_L,
		FootIKValues.FootLock_L_Location,
		FootIKValues.FootLock_L_Rotation);

	SetFootLocking(
		DeltaSeconds,
		NAME_Enable_FootIK_R,
		NAME_FootLock_R,
		IKFootR_BoneName,
		FootIKValues.FootLock_R_Alpha,
		FootIKValues.bUseFootLockCurve_R,
		FootIKValues.FootLock_R_Location,
		FootIKValues.FootLock_R_Rotation);

	/*p41脚部IK数据获取*/
	// 原版 ALS 会在脚锁之后更新脚底 Offset。空中时让 IK 平滑回零；非 Ragdoll 的其他状态继续刷新地面数据。
	if (MovementState == EALS_MovementState::InAir)
	{
		SetPelvisIKOffset(DeltaSeconds, FVector::ZeroVector, FVector::ZeroVector);
		ResetIKOffsets(DeltaSeconds);
	}
	else if (MovementState != EALS_MovementState::Ragdoll)
	{
		SetFootOffsets(
			DeltaSeconds,
			NAME_Enable_FootIK_L,
			IKFootL_BoneName,
			NAME_ALS_RootBone,
			FootOffsetLTarget,
			FootIKValues.FootOffset_L_Location,
			FootIKValues.FootOffset_L_Rotation);

		SetFootOffsets(
			DeltaSeconds,
			NAME_Enable_FootIK_R,
			IKFootR_BoneName,
			NAME_ALS_RootBone,
			FootOffsetRTarget,
			FootIKValues.FootOffset_R_Location,
			FootIKValues.FootOffset_R_Rotation);

		SetPelvisIKOffset(DeltaSeconds, FootOffsetLTarget, FootOffsetRTarget);
	}
	/*p41脚部IK数据获取*/
}

void UALS_CharacterAnimInstance::SetFootLocking(
	float DeltaSeconds,
	FName EnableFootIKCurve,
	FName FootLockCurve,
	FName IKFootBone,
	float& CurrentFootLockAlpha,
	bool& bUseFootLockCurve,
	FVector& CurrentFootLockLocation,
	FRotator& CurrentFootLockRotation)
{
	// Enable_FootIK_L/R 是脚部 IK 总开关。关闭时原版直接跳过该脚的锁定更新。
	if (GetCurveValue(EnableFootIKCurve) <= 0.0f)
	{
		return;
	}

	float FootLockCurveValue = 0.0f;

	if (bUseFootLockCurve)
	{
		// 本地自主代理进行动画驱动转身时暂时不继续使用锁脚曲线，避免脚锁与 RotationAmount 冲突。
		bUseFootLockCurve =
			FMath::Abs(GetCurveValue(NAME_RotationAmount)) <= 0.001f ||
			Character->GetLocalRole() != ROLE_AutonomousProxy;

		// 原版会按动画更新频率修正曲线值，避免 Update Rate Optimization 降频后锁定权重失真。
		const USkeletalMeshComponent* MeshComponent = GetSkelMeshComponent();
		const int32 UpdateRate =
			MeshComponent && MeshComponent->AnimUpdateRateParams
				? FMath::Max(MeshComponent->AnimUpdateRateParams->UpdateRate, 1)
				: 1;
		FootLockCurveValue = GetCurveValue(FootLockCurve) / static_cast<float>(UpdateRate);
	}
	else
	{
		// 曲线必须先完整达到 1，才允许进入锁定流程，避免在落脚混合途中捕获错误位置。
		bUseFootLockCurve = GetCurveValue(FootLockCurve) >= 0.99f;
	}

	// 锁定可以瞬间建立；解除时允许 Alpha 随曲线逐渐下降。
	if (FootLockCurveValue >= 0.99f || FootLockCurveValue < CurrentFootLockAlpha)
	{
		CurrentFootLockAlpha = FootLockCurveValue;
	}

	// 完全锁定时捕获 ik_foot_l/r 当前的组件空间位置和旋转，作为后续补偿的基准。
	if (CurrentFootLockAlpha >= 0.99f)
	{
		if (const USkeletalMeshComponent* OwningComponent = GetOwningComponent())
		{
			const FTransform FootTransform =
				OwningComponent->GetSocketTransform(IKFootBone, RTS_Component);
			CurrentFootLockLocation = FootTransform.GetLocation();
			CurrentFootLockRotation = FootTransform.Rotator();
		}
	}

	// 只要锁定仍有权重，就持续抵消角色当前帧的平移和旋转。
	if (CurrentFootLockAlpha > 0.0f)
	{
		SetFootLockOffsets(DeltaSeconds, CurrentFootLockLocation, CurrentFootLockRotation);
	}
}

void UALS_CharacterAnimInstance::SetFootLockOffsets(
	float DeltaSeconds,
	FVector& LocalLocation,
	FRotator& LocalRotation)
{
	if (!Character)
	{
		return;
	}

	const UCharacterMovementComponent* CharacterMovement = Character->GetCharacterMovement();
	if (!CharacterMovement)
	{
		return;
	}

	FRotator RotationDifference = FRotator::ZeroRotator;

	// 使用 Actor 当前旋转与 CharacterMovement 上次更新旋转的差，得到本帧地面旋转量。
	if (CharacterMovement->IsMovingOnGround())
	{
		RotationDifference =
			CharacterInformation.CharacterActorRotation - CharacterMovement->GetLastUpdateRotation();
		RotationDifference.Normalize();
	}

	const USkeletalMeshComponent* OwningComponent = GetOwningComponent();
	if (!OwningComponent)
	{
		return;
	}

	// Velocity * DeltaSeconds 是本帧世界位移；转到组件空间后才能与锁定位置相减。
	const FVector LocationDifference =
		OwningComponent->GetComponentRotation().UnrotateVector(
			CharacterInformation.Velocity * DeltaSeconds);

	// 角色向前移动多少，脚的组件空间目标就反向移动多少；同时绕 DownVector 抵消 Yaw 旋转。
	LocalLocation =
		(LocalLocation - LocationDifference).RotateAngleAxis(
			RotationDifference.Yaw,
			FVector::DownVector);

	// 抵消角色本帧旋转，使脚的目标世界朝向保持不变。
	LocalRotation = LocalRotation - RotationDifference;
	LocalRotation.Normalize();
}
/*p24脚步锁定*/

/*p41脚部IK数据获取*/
void UALS_CharacterAnimInstance::SetPelvisIKOffset(
	float DeltaSeconds,
	const FVector& FootOffsetLTarget,
	const FVector& FootOffsetRTarget)
{
	// Pelvis Alpha 是左右脚 IK 开关的平均值。两只脚都不参与 IK 时，盆骨补偿也应该关闭。
	FootIKValues.PelvisAlpha =
		(GetCurveValue(NAME_Enable_FootIK_L) + GetCurveValue(NAME_Enable_FootIK_R)) / 2.0f;

	if (FootIKValues.PelvisAlpha <= 0.0f)
	{
		FootIKValues.PelvisOffset = FVector::ZeroVector;
		return;
	}

	// 盆骨照顾更低的脚。否则脚能贴到低处，但腿会被 Two Bone IK 拉长去够目标。
	const FVector PelvisTarget =
		FootOffsetLTarget.Z < FootOffsetRTarget.Z ? FootOffsetLTarget : FootOffsetRTarget;

	const float InterpSpeed = PelvisTarget.Z > FootIKValues.PelvisOffset.Z ? 10.0f : 15.0f;
	FootIKValues.PelvisOffset =
		FMath::VInterpTo(FootIKValues.PelvisOffset, PelvisTarget, DeltaSeconds, InterpSpeed);
}

void UALS_CharacterAnimInstance::ResetIKOffsets(float DeltaSeconds)
{
	FootIKValues.FootOffset_L_Location =
		FMath::VInterpTo(FootIKValues.FootOffset_L_Location, FVector::ZeroVector, DeltaSeconds, 15.0f);
	FootIKValues.FootOffset_R_Location =
		FMath::VInterpTo(FootIKValues.FootOffset_R_Location, FVector::ZeroVector, DeltaSeconds, 15.0f);

	FootIKValues.FootOffset_L_Rotation =
		FMath::RInterpTo(FootIKValues.FootOffset_L_Rotation, FRotator::ZeroRotator, DeltaSeconds, 15.0f);
	FootIKValues.FootOffset_R_Rotation =
		FMath::RInterpTo(FootIKValues.FootOffset_R_Rotation, FRotator::ZeroRotator, DeltaSeconds, 15.0f);
}

void UALS_CharacterAnimInstance::SetFootOffsets(
	float DeltaSeconds,
	FName EnableFootIKCurve,
	FName IKFootBone,
	FName RootBone,
	FVector& CurrentLocationTarget,
	FVector& CurrentLocationOffset,
	FRotator& CurrentRotationOffset)
{
	if (GetCurveValue(EnableFootIKCurve) <= 0.0f)
	{
		CurrentLocationTarget = FVector::ZeroVector;
		CurrentLocationOffset = FVector::ZeroVector;
		CurrentRotationOffset = FRotator::ZeroRotator;
		return;
	}

	USkeletalMeshComponent* OwningComponent = GetOwningComponent();
	UWorld* World = GetWorld();
	UCharacterMovementComponent* CharacterMovement = Character ? Character->GetCharacterMovement() : nullptr;

	if (!OwningComponent || !World || !CharacterMovement)
	{
		CurrentLocationTarget = FVector::ZeroVector;
		CurrentLocationOffset = FVector::ZeroVector;
		CurrentRotationOffset = FRotator::ZeroRotator;
		return;
	}

	// X/Y 用脚 IK 骨，Z 用 root：脚动画会上下摆，用 root 高度能让 Trace 起点更稳定。
	FVector IKFootFloorLocation = OwningComponent->GetSocketLocation(IKFootBone);
	IKFootFloorLocation.Z = OwningComponent->GetSocketLocation(RootBone).Z;

	const FVector TraceStart =
		IKFootFloorLocation + FVector(0.0f, 0.0f, Config.IK_TraceDistanceAboveFoot);
	const FVector TraceEnd =
		IKFootFloorLocation - FVector(0.0f, 0.0f, Config.IK_TraceDistanceBelowFoot);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(Character);

	FHitResult HitResult;
	World->LineTraceSingleByChannel(
		HitResult,
		TraceStart,
		TraceEnd,
		ECC_Visibility,
		QueryParams);

	FRotator TargetRotationOffset = FRotator::ZeroRotator;
	CurrentLocationTarget = FVector::ZeroVector;

	if (HitResult.bBlockingHit && CharacterMovement->IsWalkable(HitResult))
	{
		const FVector ImpactPoint = HitResult.ImpactPoint;
		const FVector ImpactNormal = HitResult.ImpactNormal;

		// 这是“偏移量”公式，不是世界位置：
		// 命中点沿地面法线抬高 FootHeight 后，减去平地时脚参考点应在的位置。
		CurrentLocationTarget =
			(ImpactPoint + ImpactNormal * Config.FootHeight) -
			(IKFootFloorLocation + FVector::UpVector * Config.FootHeight);

		// 让脚的 Up 方向追地面法线。Roll 看 YZ 平面；Pitch 看 XZ 平面且 UE Pitch 方向需要取反。
		TargetRotationOffset.Pitch =
			-FMath::RadiansToDegrees(FMath::Atan2(ImpactNormal.X, ImpactNormal.Z));
		TargetRotationOffset.Roll =
			FMath::RadiansToDegrees(FMath::Atan2(ImpactNormal.Y, ImpactNormal.Z));
	}

	const float LocationInterpSpeed =
		CurrentLocationOffset.Z > CurrentLocationTarget.Z ? 30.0f : 15.0f;
	CurrentLocationOffset =
		FMath::VInterpTo(CurrentLocationOffset, CurrentLocationTarget, DeltaSeconds, LocationInterpSpeed);

	CurrentRotationOffset =
		FMath::RInterpTo(CurrentRotationOffset, TargetRotationOffset, DeltaSeconds, 30.0f);
}
/*p41脚部IK数据获取*/

/**
 * 计算走跑混合权重 (Walk/Run Blend)
 * 逻辑：根据当前的步态 (Gait) 返回 0 或 1。
 * 0 代表行走 (Walking)，1 代表跑步 (Running) 或冲刺 (Sprinting)。
 * 该值在动画蓝图的混合空间中用于在走和跑动画之间进行切换。
 */
float UALS_CharacterAnimInstance::CalculateWalkRunBlend() const
{
	return Gait == EALS_Gait::Walking ? 0.0f : 1.0f;
}

/* p12速度混合四方向 */
/**
 * 计算速度混合权重 (Calculate Velocity Blend)
 * 
 * 目的：
 * 该函数计算角色在局部空间四个方向（前 F、后 B、左 L、右 R）的动画权重比例。
 * 它是 ALS 抛弃传统 BlendSpace 2D，改用手动混合多方向动画的核心逻辑。
 * 
 * 核心逻辑分解：
 * 1. 空间转换：利用 UnrotateVector 将世界坐标系的速度方向转换为角色局部坐标系。
 *    这样无论角色面朝哪，我们都能知道它是在往自己的“左前方”还是“右后方”跑。
 * 
 * 2. ALS 独有的归一化算法（Manhattan Normalization）：
 *    传统的归一化使用平方根计算长度（Euclidean），对角线方向分量约为 0.707。
 *    而 ALS 使用各轴绝对值之和 (Abs(X) + Abs(Y) + Abs(Z))。
 *    - 为什么要这样做？：为了确保在对角线移动时，两个方向的权重加起来精确等于 1.0（例如 0.5 + 0.5）。
 *    - 这样在动画蓝图中混合“前跑”和“左跑”时，总权重不会超标，动画表现更平衡，不会出现滑步或过载。
 * 
 * 3. 通道映射：
 *    - X 轴正部映射到 F (Forward)
 *    - X 轴负部映射到 B (Backward)
 *    - Y 轴负部映射到 L (Left)
 *    - Y 轴正部映射到 R (Right)
 */
FALS_VelocityBlend UALS_CharacterAnimInstance::CalculateVelocityBlend() const
{
	// 第一步：获取局部速度方向向量。GetSafeNormal 确保向量有效且长度为 1。
	// CharacterInformation.Velocity 是世界空间的移动速度
	// UnrotateVector 将其转换到角色的局部坐标系（相对于角色当前的朝向）
	// GetSafeNormal(0.1f) 确保即使速度很慢也能拿到一个单位方向向量，防止除零错误
	const FVector LocalRelativeVelocityDirection =
		CharacterInformation.CharacterActorRotation.UnrotateVector(
			CharacterInformation.Velocity.GetSafeNormal(0.1f));

	// 第二步：计算绝对值总和。这是解决对角线混合不均的关键。
	// 计算局部向量 X, Y, Z 三个轴绝对值的总和。
	// 在传统的 Normalize 中，向量长度是用平方根算的，但在 ALS 这里用的是绝对值相加。
	// 目的：为了让对角线移动时（如 X=0.7, Y=0.7），两轴权重加起来刚好等于 1.0 (0.5 + 0.5)。
	const float Sum = FMath::Abs(LocalRelativeVelocityDirection.X) +
		FMath::Abs(LocalRelativeVelocityDirection.Y) +
		FMath::Abs(LocalRelativeVelocityDirection.Z);

	// 第三步：如果角色没动（Sum 为 0），返回全 0 的结构体。
	if (Sum <= UE_SMALL_NUMBER)
	{
		return FALS_VelocityBlend();
	}

	// 第四步：执行 ALS 归一化。
	const FVector RelativeDirection = LocalRelativeVelocityDirection / Sum;

	// 第五步：将向量分量拆分到 F/B/L/R 四个变量中。
	FALS_VelocityBlend Result;
	// X 正向为前 (0 到 1)
	Result.F = FMath::Clamp(RelativeDirection.X, 0.0f, 1.0f);
	// X 负向取绝对值为后 (0 到 1)
	Result.B = FMath::Abs(FMath::Clamp(RelativeDirection.X, -1.0f, 0.0f));
	// Y 负向取绝对值为左 (0 到 1)
	Result.L = FMath::Abs(FMath::Clamp(RelativeDirection.Y, -1.0f, 0.0f));
	// Y 正向为右 (0 到 1)
	Result.R = FMath::Clamp(RelativeDirection.Y, 0.0f, 1.0f);
	
	return Result;
}

/**
 * 速度混合值的平滑插值 (Interp Velocity Blend)
 * 
 * 作用：
 * 防止权重值瞬间跳变。例如角色从“全速向前”切换到“全速向左”，如果没有插值，
 * 动画会瞬间从前跑切到左跑。通过插值，动画会平滑地经过“左前”过渡。
 * 
 * 参数：
 * - Current: 当前帧的混合权重
 * - Target: 由 CalculateVelocityBlend 计算出的理想目标权重
 * - InterpSpeed: 插值速度（Config 中默认为 12.0），决定了反应的灵敏度。
 */
FALS_VelocityBlend UALS_CharacterAnimInstance::InterpVelocityBlend(const FALS_VelocityBlend& Current,
                                                                   const FALS_VelocityBlend& Target,
                                                                   float DeltaSeconds,
                                                                   float InterpSpeed) const
{
	FALS_VelocityBlend Result;
	// 对四个通道分别进行独立插值
	Result.F = FMath::FInterpTo(Current.F, Target.F, DeltaSeconds, InterpSpeed);
	Result.B = FMath::FInterpTo(Current.B, Target.B, DeltaSeconds, InterpSpeed);
	Result.L = FMath::FInterpTo(Current.L, Target.L, DeltaSeconds, InterpSpeed);
	Result.R = FMath::FInterpTo(Current.R, Target.R, DeltaSeconds, InterpSpeed);
	return Result;
}
/* p12速度混合四方向 */

/**
 * 计算步幅混合权重 (Stride Blend)
 * 逻辑：根据速度动态缩放动画的步幅，防止低速移动时出现“滑步”现象。
 * 1. 考虑骨骼网格体的缩放 (MeshScaleZ)。
 * 2. 从对应的曲线资源中获取行走、跑步、蹲伏下的步幅系数值。
 * 3. 使用动画曲线 W_Gait 在走和跑的步幅值之间进行线性插值。
 * 4. 最后根据是否处于蹲伏状态 (BasePose_CLF) 混合出最终的步幅系数。
 */
float UALS_CharacterAnimInstance::CalculateStrideBlend() const
{
	const USkeletalMeshComponent* OwningComponent = GetOwningComponent();
	const float MeshScaleZ = OwningComponent ? FMath::Max(OwningComponent->GetComponentScale().Z, UE_SMALL_NUMBER) : 1.0f;
	
	// 根据速度和缩放计算曲线采样时间
	const float CurveTime = CharacterInformation.Speed / MeshScaleZ;

	// 从步幅曲线中采样
	const float WalkValue = StrideBlend_N_Walk ? StrideBlend_N_Walk->GetFloatValue(CurveTime) : 1.0f;
	const float RunValue = StrideBlend_N_Run ? StrideBlend_N_Run->GetFloatValue(CurveTime) : 1.0f;
	const float CrouchValue = StrideBlend_C_Walk ? StrideBlend_C_Walk->GetFloatValue(CharacterInformation.Speed) : WalkValue;

	// 根据 W_Gait 曲线在行走和跑步步幅间插值 (W_Gait 在走跑切换时会平滑变化)
	const float ClampedGait = GetAnimCurveClamped(NAME_W_Gait, -1.0f, 0.0f, 1.0f);
	const float LerpedStrideBlend = FMath::Lerp(WalkValue, RunValue, ClampedGait);

	// 根据是否蹲伏混合最终值，并确保不为 0
	return FMath::Max(FMath::Lerp(LerpedStrideBlend, CrouchValue, GetCurveValue(NAME_BasePose_CLF)), UE_SMALL_NUMBER);
}

/**
 * 计算站立状态下的动画播放速率 (Standing Play Rate)
 * 逻辑：确保动画播放速度与角色的实际移动速度匹配，消除视觉上的平移。
 * 1. 获取角色实际速度与动画预设速度 (AnimatedWalk/Run/SprintSpeed) 的比值。
 * 2. 使用 W_Gait 曲线在走、跑、冲刺的速率比值间进行插值。
 * 3. 关键点：除以 StrideBlend。如果步幅减小了，播放速率必须相应增加才能匹配移动距离。
 * 4. 考虑网格体缩放，并将结果限制在 0.0 到 3.0 之间。
 */
float UALS_CharacterAnimInstance::CalculateStandingPlayRate() const
{
	const USkeletalMeshComponent* OwningComponent = GetOwningComponent();
	const float MeshScaleZ = OwningComponent ? FMath::Max(OwningComponent->GetComponentScale().Z, UE_SMALL_NUMBER) : 1.0f;
	const float SafeStrideBlend = FMath::Max(Grounded.StrideBlend, UE_SMALL_NUMBER);
	const float AnimatedWalkSpeed = FMath::Max(Config.AnimatedWalkSpeed, UE_SMALL_NUMBER);
	const float AnimatedRunSpeed = FMath::Max(Config.AnimatedRunSpeed, UE_SMALL_NUMBER);
	const float AnimatedSprintSpeed = FMath::Max(Config.AnimatedSprintSpeed, UE_SMALL_NUMBER);

	// 计算基础速率比值（实际速度 / 动画设计速度）
	const float LerpedSpeed = FMath::Lerp(
		CharacterInformation.Speed / AnimatedWalkSpeed,
		CharacterInformation.Speed / AnimatedRunSpeed,
		GetAnimCurveClamped(NAME_W_Gait, -1.0f, 0.0f, 1.0f));

	// 进一步混合冲刺阶段的速率
	const float SprintAffectedSpeed = FMath::Lerp(
		LerpedSpeed,
		CharacterInformation.Speed / AnimatedSprintSpeed,
		GetAnimCurveClamped(NAME_W_Gait, -2.0f, 0.0f, 1.0f));

	// 最终速率 = (插值后的速率比值 / 步幅系数) / 缩放
	return FMath::Clamp((SprintAffectedSpeed / SafeStrideBlend) / MeshScaleZ, 0.0f, 3.0f);
}

/*P28 八方向蹲伏蓝图*/
/**
 * 计算蹲伏状态下的动画播放速率 (Crouching Play Rate)
 *
 * 对应本章蓝图：
 * Speed / Animated Crouch Speed / Stride Blend / Mesh Scale Z -> Clamp
 *
 * 公式拆开理解：
 * 1. Speed / AnimatedCrouchSpeed：
 *    角色真实速度与蹲伏动画设计速度的比例。速度越快，动画播放越快。
 * 2. / Grounded.StrideBlend：
 *    步幅被压缩时，如果播放速率不补偿，脚步会显得拖慢；除以步幅可以抵消这部分影响。
 * 3. / MeshScaleZ：
 *    角色网格缩放会改变视觉上的步长，原项目会把缩放也纳入播放速率计算。
 * 4. Clamp：
 *    原项目 C++ 将蹲伏播放速率限制在 0~2，避免异常速度把动画播放倍率拉得过高。
 */
float UALS_CharacterAnimInstance::CalculateCrouchingPlayRate() const
{
	const USkeletalMeshComponent* OwningComponent = GetOwningComponent();
	const float MeshScaleZ = OwningComponent ? FMath::Max(OwningComponent->GetComponentScale().Z, UE_SMALL_NUMBER) : 1.0f;
	const float SafeStrideBlend = FMath::Max(Grounded.StrideBlend, UE_SMALL_NUMBER);
	const float AnimatedCrouchSpeed = FMath::Max(Config.AnimatedCrouchSpeed, UE_SMALL_NUMBER);

	return FMath::Clamp(
		(CharacterInformation.Speed / AnimatedCrouchSpeed / SafeStrideBlend) / MeshScaleZ,
		0.0f,
		2.0f);
}
/*P28 八方向蹲伏蓝图*/

/*p36 跳跃-状态机-数据获取*/
float UALS_CharacterAnimInstance::CalculateLandPrediction() const
{
	// 下落速度不够时不做落地预测。蓝图条件是 FallSpeed < -200 才继续。
	if (!Character || !LandPredictionCurve || InAir.FallSpeed >= -200.0f)
	{
		return 0.0f;
	}

	const UCapsuleComponent* CapsuleComponent = Character->GetCapsuleComponent();
	const UCharacterMovementComponent* CharacterMovement = Character->GetCharacterMovement();
	UWorld* World = GetWorld();

	if (!CapsuleComponent || !CharacterMovement || !World)
	{
		return 0.0f;
	}

	const FVector CapsuleWorldLocation = CapsuleComponent->GetComponentLocation();
	const float VelocityZ = CharacterInformation.Velocity.Z;

	// 原版 C++ 按当前速度方向扫掠胶囊，但把 Z 限制在 -4000~-200，
	// 避免轻微下落和极端下坠造成 Trace 距离失真。
	FVector VelocityClamped = CharacterInformation.Velocity;
	VelocityClamped.Z = FMath::Clamp(VelocityZ, -4000.0f, -200.0f);
	VelocityClamped.Normalize();

	const FVector TraceLength = VelocityClamped * FMath::GetMappedRangeValueClamped<float, float>(
		{0.0f, -4000.0f},
		{50.0f, 2000.0f},
		VelocityZ);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(Character);

	FHitResult HitResult;
	const FCollisionShape CapsuleShape = FCollisionShape::MakeCapsule(
		CapsuleComponent->GetUnscaledCapsuleRadius(),
		CapsuleComponent->GetUnscaledCapsuleHalfHeight());

	const bool bHit = World->SweepSingleByChannel(
		HitResult,
		CapsuleWorldLocation,
		CapsuleWorldLocation + TraceLength,
		FQuat::Identity,
		ECC_Visibility,
		CapsuleShape,
		QueryParams);

	if (bHit && CharacterMovement->IsWalkable(HitResult))
	{
		// LandPredictionCurve 使用 Hit.Time：越接近 0 表示越快落地，权重越高。
		// Mask_LandPrediction 是当前动画资产上的曲线遮罩：
		// Lerp(A, 0, Mask) 等价于 A * (1 - Mask)，用于在起跳等阶段压掉落地预判。
		return FMath::Lerp(
			LandPredictionCurve->GetFloatValue(HitResult.Time),
			0.0f,
			GetCurveValue(NAME_Mask_LandPrediction));
	}

	return 0.0f;
}

FALS_LeanAmount UALS_CharacterAnimInstance::CalculateInAirLeanAmount() const
{
	FALS_LeanAmount TargetLeanAmount;

	if (!LeanInAirCurve)
	{
		return TargetLeanAmount;
	}

	// 世界速度转角色本地速度后，X 表示前后，Y 表示左右。
	// ALS 的 LeanAmount 顺序是 LR / FB，所以用 Y 填 LR、X 填 FB。
	const FVector LocalVelocity =
		CharacterInformation.CharacterActorRotation.UnrotateVector(CharacterInformation.Velocity) / 350.0f;
	FVector2D LeanAmount2D(LocalVelocity.Y, LocalVelocity.X);

	// LeanInAirCurve 以 FallSpeed 为横轴，控制起跳、下落、高速坠落阶段的倾斜倍率和反向感。
	LeanAmount2D *= LeanInAirCurve->GetFloatValue(InAir.FallSpeed);

	TargetLeanAmount.LR = LeanAmount2D.X;
	TargetLeanAmount.FB = LeanAmount2D.Y;
	return TargetLeanAmount;
}
/*p36 跳跃-状态机-数据获取*/
/* p9移动步幅与走跑混合 */

/* p11冲刺混合 */
/**
 * 计算相对加速度量 (Relative Acceleration Amount)
 * 逻辑：计算角色相对于当前朝向的加/减速程度，并将其归一化到 -1 到 1 之间。
 * 1. 判断是加速还是减速：利用加速度向量和速度向量的点积。点积 > 0 说明二者方向大致相同，处于加速状态。
 * 2. 归一化处理：
 *    - 如果在加速，使用 CharacterMovement 的最大加速度 (MaxAcceleration) 作为基准。
 *    - 如果在减速（点积 <= 0），使用最大制动减速度 (MaxBrakingDeceleration) 作为基准。
 * 3. 转换空间：使用 UnrotateVector 将世界空间的加速度向量转换到角色局部空间（相对于角色旋转）。
 * 
 * 作用：这个向量的 X 和 Y 值通常用于驱动角色的“倾斜” (Lean) 动画，使角色在起步、停步或急转弯时有自然的物理倾斜效果。
 */
FVector UALS_CharacterAnimInstance::CalculateRelativeAccelerationAmount() const
{
	// 安全检查：确保角色引用有效
	if (!Character)
	{
		return FVector::ZeroVector;
	}

	const UCharacterMovementComponent* CharacterMovement = Character->GetCharacterMovement();
	if (!CharacterMovement)
	{
		return FVector::ZeroVector;
	}

	// 利用加速度向量和速度向量的点积判断加速/减速方向
	// 点积 > 0 表示加速度方向与当前运动方向基本一致，即正在“提速”
	if (FVector::DotProduct(CharacterInformation.Acceleration, CharacterInformation.Velocity) > 0.0f)
	{
		// 提速阶段：以 CharacterMovement 设定的最大加速度为 1.0 进行归一化
		const float MaxAcceleration = FMath::Max(CharacterMovement->GetMaxAcceleration(), UE_SMALL_NUMBER);
		
		// 将加速度限制在最大值内，除以最大值得到 0-1 的向量，再转换到局部坐标系（相对于角色旋转）
		return CharacterInformation.CharacterActorRotation.UnrotateVector(
			CharacterInformation.Acceleration.GetClampedToMaxSize(MaxAcceleration) / MaxAcceleration);
	}

	// 减速阶段（如松开按键后的滑行或强制刹车）：以最大制动减速度为 1.0 进行归一化
	const float MaxBrakingDeceleration = FMath::Max(CharacterMovement->GetMaxBrakingDeceleration(), UE_SMALL_NUMBER);
	
	// 同样限制并归一化，得到反映减速强度的向量
	return CharacterInformation.CharacterActorRotation.UnrotateVector(
		CharacterInformation.Acceleration.GetClampedToMaxSize(MaxBrakingDeceleration) / MaxBrakingDeceleration);
}
/* p11冲刺混合 */

/* p19 倾斜姿势 */
FALS_LeanAmount UALS_CharacterAnimInstance::CalculateLeanAmount() const
{
	FALS_LeanAmount Target;
	Target.LR = RelativeAccelerationAmount.Y;
	Target.FB = RelativeAccelerationAmount.X;
	return Target;
}

FALS_LeanAmount UALS_CharacterAnimInstance::InterpLeanAmount(const FALS_LeanAmount& Current,
                                                             const FALS_LeanAmount& Target,
                                                             float DeltaSeconds,
                                                             float InterpSpeed) const
{
	FALS_LeanAmount Result;
	Result.LR = FMath::FInterpTo(Current.LR, Target.LR, DeltaSeconds, InterpSpeed);
	Result.FB = FMath::FInterpTo(Current.FB, Target.FB, DeltaSeconds, InterpSpeed);
	return Result;
}
/* p19 倾斜姿势 */

/* p13八方向移动 */
/**
 * 计算移动方向 (Calculate Movement Direction)
 * 作用：确定角色当前的运动方向所属的象限（前、后、左、右）。
 * 逻辑：
 * 1. 如果是在冲刺或“速度旋转模式”下，强制返回“正前”，因为这些状态下身体始终背对相机或转向移动方向。
 * 2. 计算速度向量与瞄准方向（Aiming Rotation）的偏航角差（Yaw Delta）。
 * 3. 调用 MathLibrary 的 CalculateQuadrant 函数，结合缓冲区判断当前所属象限。
 */
EALS_MovementDirection UALS_CharacterAnimInstance::CalculateMovementDirection() const
{
	// 冲刺和 VelocityDirection 模式下，角色身体会朝速度方向旋转。
	// 这时动画层不需要再根据镜头方向区分前后左右，统一按 Forward 处理。
	/* p16速度方向 */
	if (Gait == EALS_Gait::Sprinting || RotationMode == EALS_RotationMode::VelocityDirection)
	{
		return EALS_MovementDirection::Forward;
	}
	/* p16速度方向 */

	// Velocity.ToOrientationRotator() 得到“角色实际移动方向”的旋转。
	// 减去 AimingRotation 后，得到移动方向相对于镜头/瞄准方向的角度差。
	FRotator Delta = (CharacterInformation.Velocity.ToOrientationRotator() - CharacterInformation.AimingRotation);
	Delta.Normalize();

	// 使用上一帧的 MovementDirection 参与判断，配合 Buffer 避免方向在边界附近反复抖动。
	return UALS_MathLibrary::CalculateQuadrant(MovementDirection, 70.0f, -70.0f, 110.0f, -110.0f, 5.0f, Delta.Yaw);
}


float UALS_CharacterAnimInstance::CalculateDiagonalScaleAmount() const
{
	if (!DiagonalScaleAmountCurve)
	{
		return 1.0f;
	}

	// ALS 原项目只使用前后方向权重作为曲线输入。
	// 当角色正前/正后移动时，Abs(F + B) 接近 1；越接近纯左右移动，该值越接近 0。
	// 曲线据此修正对角线混合时的步幅比例，减少脚滑。
	const float InTime = FMath::Abs(VelocityBlend.F + VelocityBlend.B);
	return DiagonalScaleAmountCurve->GetFloatValue(InTime);
}
/* p13八方向移动 */
