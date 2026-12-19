// Copyright:       Copyright (C) 2022 Doğa Can Yanıkoğlu
// Source Code:     https://github.com/dyanikoglu/ALS-Community


#pragma once

#include "CoreMinimal.h"
#include "ALS_CharacterEnumLibrary.generated.h"

/* 
 * 【工具函数】：返回枚举值在系统中的整数索引 
 * 在 ALS 中，有时候我们为了性能，需要把枚举转换为 int32 传递给 AnimBP 中的 `Blend Poses by Int` 节点。
 */
template <typename Enumeration>
static FORCEINLINE int32 GetEnumerationIndex(const Enumeration InValue)
{
	return StaticEnum<Enumeration>()->GetIndexByValue(static_cast<int64>(InValue));
}

/* 
 * 【工具函数】：返回枚举值的字符串名称 
 * 常用于 Debug 屏幕左上角打印当前的各种状态信息。
 */
template <typename Enumeration>
static FORCEINLINE FString GetEnumerationToString(const Enumeration InValue)
{
	return StaticEnum<Enumeration>()->GetNameStringByValue(static_cast<int64>(InValue));
}

/**
 * 步态状态 (Gait State)
 * 决定角色的基础移动速度，以及在 AnimBP 混合空间中选择走路还是跑步的动画曲线。
 */
UENUM(BlueprintType, meta = (ScriptName = "ALS_Gait"))
enum class EALS_Gait : uint8
{
	Walking,    // 走路 (通常速度最慢，动画跨度较小)
	Running,    // 跑步 (默认的移动状态)
	Sprinting   // 冲刺 (速度最快，只能向前，且会有特定的前倾动画)
};

/**
 * 动作状态 (Movement Action State)
 * 描述角色当前正在进行的“特殊（瞬时/持续）动作”。
 * 当这些状态激活时，通常意味着玩家的控制权被暂时剥夺（比如翻滚中不能改变移动方向），交由动画蒙太奇接管位移。
 */
UENUM(BlueprintType, meta = (ScriptName = "ALS_MovementAction"))
enum class EALS_MovementAction : uint8
{
	None,           // 无动作 (正常移动中)
	LowMantle,      // 低矮翻越 (如翻过及膝的箱子)
	HighMantle,     // 高点攀爬 (如扒住头顶的墙沿)
	Rolling,        // 翻滚 (防摔或主动规避)
	GettingUp       // 从布娃娃状态起立中
};

/**
 * 基础移动状态 (Movement State)
 * 整个角色动画状态机的【最高层级分类】。
 * 决定了角色的基础物理碰撞规则和使用哪一套最大的逻辑分支。
 */
UENUM(BlueprintType, meta = (ScriptName = "ALS_MovementState"))
enum class EALS_MovementState : uint8
{
	None,           // 初始化占位符
	Grounded,       // 地面状态 (受重力和地面摩擦力影响，可走可跑)
	InAir,          // 空中状态 (跳跃或下落中，响应降落预测动画)
	Mantling,       // 攀爬翻越中 (物理碰撞可能被关闭，由根运动主导)
	Ragdoll         // 布娃娃状态 (由物理引擎完全接管骨骼网格体)
};

/**
 * 覆盖层状态 (Overlay State)
 * ALS 最具特色的系统！这决定了角色的【上半身姿态】。
 * 不管下半身是在走、跑还是蹲，只要改变这个状态，AnimBP 就会使用 Layered Blend Per Bone 节点，
 * 把对应武器/道具的持握姿势叠加到全身动画上。
 */
UENUM(BlueprintType, meta = (ScriptName = "ALS_OverlayState"))
enum class EALS_OverlayState : uint8
{
	Default,            // 默认 (空手)
	Masculine,          // 男性化步伐 (较宽)
	Feminine,           // 女性化步伐 (类似猫步)
	Injured,            // 受伤姿态 (捂着肚子)
	HandsTied,          // 双手被绑
	Rifle,              // 持步枪
	PistolOneHanded,    // 单手持手枪
	PistolTwoHanded,    // 双手持手枪
	Bow,                // 持弓箭
	Torch,              // 举火把
	Binoculars,         // 举望远镜
	Box,                // 抱箱子 (双手在胸前)
	Barrel              // 抱桶 (双手张开)
};

/**
 * 旋转模式 (Rotation Mode)
 * 决定角色的身体朝向如何跟随输入或相机的逻辑。
 */
UENUM(BlueprintType, meta = (ScriptName="ALS_RotationMode"))
enum class EALS_RotationMode : uint8
{
	VelocityDirection,  // 速度方向：摇杆推哪角色就朝哪跑 (类似马里奥)。
	LookingDirection,   // 看向方向：角色默认面向相机的方向，向后走时会背对镜头跑 (现代RPG标准)。
	Aiming              // 瞄准模式：角色严格面向相机方向，且上半身跟随鼠标上下俯仰 (AimOffset)。
};

/**
 * 姿态 (Stance)
 * 决定胶囊体的高度和基础骨架的重心。
 */
UENUM(BlueprintType, meta = (ScriptName = "ALS_Stance"))
enum class EALS_Stance : uint8
{
	Standing,       // 站立
	Crouching       // 蹲下
};

/**
 * 视角模式 (View Mode)
 * 决定相机的焦点和角色的部分网格体可见性。
 */
UENUM(BlueprintType, meta = (ScriptName = "ALS_ViewMode"))
enum class EALS_ViewMode : uint8
{
	ThirdPerson,    // 第三人称
	FirstPerson     // 第一人称 (通常会隐藏角色的头部模型防止穿模)
};

/**
 * （示例）功能枚举：用于在特定的动画功能测试图中切换不同的融合效果。
 */
UENUM(BlueprintType, meta = (ScriptName = "ALS_AnimFeatureExample"))
enum class EALS_AnimFeatureExample : uint8
{
	StrideBlending,
	AdditiveBlending,
	SprintImpulse
};

/**
 * 脚步声类型 (Footstep Type)
 * 供动画通知 (AnimNotify) 使用，告诉声音系统当前是怎样的脚面接触。
 */
UENUM(BlueprintType, meta = (ScriptName = "ALS_FootstepType"))
enum class EALS_FootstepType : uint8
{
	Step,       // 普通垫步
	WalkRun,    // 正常的走跑踏步
	Jump,       // 起跳瞬间的发力声
	Land        // 落地时的冲击声
};

/**
 * 入地状态 (Grounded Entry State)
 * 记录角色从空中回到地面时的特殊方式（如：是直接重重摔在地上，还是顺势接了一个翻滚）。
 */
UENUM(BlueprintType, meta = (ScriptName = "ALS_GroundedEntryState"))
enum class EALS_GroundedEntryState : uint8
{
	None,       // 正常落地
	Roll        // 翻滚落地缓冲
};

/**
 * 臀部/骨盆朝向 (Hips Direction)
 * 高级动画混合参数：用于计算在四方向移动时，骨盆相对行进方向是偏左还是偏右，以选择最自然的脚丫交叉动画。
 */
UENUM(BlueprintType, meta = (ScriptName = "ALS_HipsDirection"))
enum class EALS_HipsDirection : uint8
{
	F,  // 前
	B,  // 后
	RF, // 右前
	RB, // 右后
	LF, // 左前
	LB  // 左后
};

/**
 * 翻越类型 (Mantle Type)
 * 不同的翻越类型对应不同的蒙太奇和根运动轨迹补偿。
 */
UENUM(BlueprintType, meta = (ScriptName = "ALS_MantleType"))
enum class EALS_MantleType : uint8
{
	HighMantle,     // 高翻越（双手扒住，身体完全吊起）
	LowMantle,      // 低翻越（单手撑一下直接跃过）
	FallingCatch    // 下落抓边（在空中掉落时突然抓住边缘）
};

/**
 * 移动方向象限 (Movement Direction)
 * 将 360 度的移动方向简化为 4 个主要象限，用于状态机快速决定播放哪种基础步法的动画。
 */
UENUM(BlueprintType, meta = (ScriptName = "ALS_MovementDirection"))
enum class EALS_MovementDirection : uint8
{
	Forward,
	Right,
	Left,
	Backward
};

/**
 * 角色生成方式 (Spawn Type)
 * 一般用于脚印贴花或特效粒子的生成附着方式。
 */
UENUM(BlueprintType, meta = (ScriptName = "ALS_SpawnType"))
enum class EALS_SpawnType : uint8
{
	Location,   // 在指定世界坐标生成（如脚印留在了原地）
	Attached    // 附着在骨骼上生成（如武器挥舞的尾迹）
};

