// Copyright:       Copyright (C) 2022 Doğa Can Yanıkoğlu
// Source Code:     https://github.com/dyanikoglu/ALS-Community


#pragma once

#include "CoreMinimal.h"
#include "Components/TimelineComponent.h"
#include "Library/ALSCharacterEnumLibrary.h"
#include "Library/ALSCharacterStructLibrary.h"
#include "Engine/DataTable.h"
#include "GameFramework/Character.h"

#include "ALSBaseCharacter.generated.h"

// forward declarations
class UALSDebugComponent;
class UAnimMontage;
class UALSPlayerCameraBehavior;
enum class EVisibilityBasedAnimTickOption : uint8;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FJumpPressedSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnJumpedSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRagdollStateChangedSignature, bool, bRagdollState);

/*
 * ALS 基础角色类 (Base Character Class)
 * 
 * 【3C 设计哲学解析：Character 的核心职责】
 * 在 ALS 的 3C (Character, Control, Camera) 架构中，角色 (Character) 是绝对的中心枢纽（Hub）。
 * 
 * 1. 它是【状态的容器】：它记录着当前是跑、跳、蹲还是瞄准（通过各种枚举状态）。
 * 2. 它是【控制的接收者】：PlayerController 只负责按键捕获，然后把指令（比如“向左转”）发送给 Character。
 * 3. 它是【相机的数据源】：相机通过 OnPossess 与角色绑定，不断调用角色的接口来决定相机该看哪儿。
 * 4. 它是【动画的驱动者】：AnimBP 不直接算物理，而是每一帧从 Character 这里抄作业（抄速度、加速度、转角），然后播动画。
 * 
 * 简而言之：不要在角色身上放弹簧臂！角色的任务是提供“锚点”和“参数”，具体的镜头运动交给 CameraManager 去算。
 */
UCLASS(BlueprintType)
class ALSV4_CPP_API AALSBaseCharacter : public ACharacter

{
	GENERATED_BODY()

public:
	AALSBaseCharacter(const FObjectInitializer& ObjectInitializer);

	UFUNCTION(BlueprintCallable, Category = "ALS|Movement")
	FORCEINLINE class UALSCharacterMovementComponent* GetMyMovementComponent() const
	{
		return MyCharacterMovementComponent;
	}

	virtual void Tick(float DeltaTime) override;

	virtual void BeginPlay() override;

	virtual void PostInitializeComponents() override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Ragdoll System */

	/** Implement on BP to get required get up animation according to character's state */
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "ALS|Ragdoll System")
	UAnimMontage* GetGetUpAnimation(bool bRagdollFaceUpState);

	UFUNCTION(BlueprintCallable, Category = "ALS|Ragdoll System")
	virtual void RagdollStart();

	UFUNCTION(BlueprintCallable, Category = "ALS|Ragdoll System")
	virtual void RagdollEnd();

	UFUNCTION(BlueprintCallable, Server, Unreliable, Category = "ALS|Ragdoll System")
	void Server_SetMeshLocationDuringRagdoll(FVector MeshLocation);

	/** 核心状态系统 (Character States) */

	/** 基础移动状态：决定了角色是在地面、空中还是处于翻越/布娃娃状态 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Character States")
	void SetMovementState(EALSMovementState NewState, bool bForce = false);

	UFUNCTION(BlueprintGetter, Category = "ALS|Character States")
	EALSMovementState GetMovementState() const { return MovementState; }

	UFUNCTION(BlueprintGetter, Category = "ALS|Character States")
	EALSMovementState GetPrevMovementState() const { return PrevMovementState; }

	/** 当前动作状态：用于标记角色是否正在执行特定动作（如翻滚、翻越） */
	UFUNCTION(BlueprintCallable, Category = "ALS|Character States")
	void SetMovementAction(EALSMovementAction NewAction, bool bForce = false);

	UFUNCTION(BlueprintGetter, Category = "ALS|Character States")
	EALSMovementAction GetMovementAction() const { return MovementAction; }

	/** 姿态状态：站立或蹲下 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Character States")
	void SetStance(EALSStance NewStance, bool bForce = false);

	UFUNCTION(BlueprintGetter, Category = "ALS|Character States")
	EALSStance GetStance() const { return Stance; }

	/** 覆盖层状态偏移：用于处理不同类型的武器或道具持握姿态的索引 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Character States")
	void SetOverlayOverrideState(int32 NewState);

	UFUNCTION(BlueprintGetter, Category = "ALS|Character States")
	int32 GetOverlayOverrideState() const { return OverlayOverrideState; }

	/** 步态：走路、跑步或冲刺。这直接影响角色的最大移动速度。 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Character States")
	void SetGait(EALSGait NewGait, bool bForce = false);

	UFUNCTION(BlueprintGetter, Category = "ALS|Character States")
	EALSGait GetGait() const { return Gait; }

	UFUNCTION(BlueprintGetter, Category = "ALS|CharacterStates")
	EALSGait GetDesiredGait() const { return DesiredGait; }

	/** 旋转模式：决定了胶囊体如何旋转（面向速度方向、看向方向或瞄准方向） */
	UFUNCTION(BlueprintCallable, Category = "ALS|Character States")
	void SetRotationMode(EALSRotationMode NewRotationMode, bool bForce = false);

	UFUNCTION(BlueprintCallable, Server, Reliable, Category = "ALS|Character States")
	void Server_SetRotationMode(EALSRotationMode NewRotationMode, bool bForce);

	UFUNCTION(BlueprintGetter, Category = "ALS|Character States")
	EALSRotationMode GetRotationMode() const { return RotationMode; }

	/** 视角模式：第三人称或第一人称 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Character States")
	void SetViewMode(EALSViewMode NewViewMode, bool bForce = false);

	UFUNCTION(BlueprintCallable, Server, Reliable, Category = "ALS|Character States")
	void Server_SetViewMode(EALSViewMode NewViewMode, bool bForce);

	UFUNCTION(BlueprintGetter, Category = "ALS|Character States")
	EALSViewMode GetViewMode() const { return ViewMode; }

	/** 覆盖状态：具体描述角色手持什么（步枪、手枪、火炬等），影响全身动画层叠。 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Character States")
	void SetOverlayState(EALSOverlayState NewState, bool bForce = false);

	UFUNCTION(BlueprintCallable, Category = "ALS|Character States")
	void SetGroundedEntryState(EALSGroundedEntryState NewState);

	UFUNCTION(BlueprintCallable, Server, Reliable, Category = "ALS|Character States")
	void Server_SetOverlayState(EALSOverlayState NewState, bool bForce);

	UFUNCTION(BlueprintGetter, Category = "ALS|Character States")
	EALSOverlayState GetOverlayState() const { return OverlayState; }

	UFUNCTION(BlueprintGetter, Category = "ALS|Character States")
	EALSGroundedEntryState GetGroundedEntryState() const { return GroundedEntryState; }

	/** Landed, Jumped, Rolling, Mantling and Ragdoll*/
	/** On Landed*/
	UFUNCTION(BlueprintCallable, Category = "ALS|Character States")
	void EventOnLanded();

	UFUNCTION(BlueprintCallable, NetMulticast, Reliable, Category = "ALS|Character States")
	void Multicast_OnLanded();

	/** On Jumped*/
	UFUNCTION(BlueprintCallable, Category = "ALS|Character States")
	void EventOnJumped();

	UFUNCTION(BlueprintCallable, NetMulticast, Reliable, Category = "ALS|Character States")
	void Multicast_OnJumped();

	/** Rolling Montage Play Replication*/
	UFUNCTION(BlueprintCallable, Server, Reliable, Category = "ALS|Character States")
	void Server_PlayMontage(UAnimMontage* Montage, float PlayRate);

	UFUNCTION(BlueprintCallable, NetMulticast, Reliable, Category = "ALS|Character States")
	void Multicast_PlayMontage(UAnimMontage* Montage, float PlayRate);

	/** Ragdolling*/
	UFUNCTION(BlueprintCallable, Category = "ALS|Character States")
	void ReplicatedRagdollStart();

	UFUNCTION(BlueprintCallable, Server, Reliable, Category = "ALS|Character States")
	void Server_RagdollStart();

	UFUNCTION(BlueprintCallable, NetMulticast, Reliable, Category = "ALS|Character States")
	void Multicast_RagdollStart();

	UFUNCTION(BlueprintCallable, Category = "ALS|Character States")
	void ReplicatedRagdollEnd();

	UFUNCTION(BlueprintCallable, Server, Reliable, Category = "ALS|Character States")
	void Server_RagdollEnd(FVector CharacterLocation);

	UFUNCTION(BlueprintCallable, NetMulticast, Reliable, Category = "ALS|Character States")
	void Multicast_RagdollEnd(FVector CharacterLocation);

	/** 输入与委托 (Input & Delegates) */

	/** 当玩家按下跳跃键时广播的委托 (Delegate) */
	UPROPERTY(BlueprintAssignable, Category = "ALS|Input")
	FJumpPressedSignature JumpPressedDelegate;

	/** 当角色真正在空中起跳时广播的委托 */
	UPROPERTY(BlueprintAssignable, Category = "ALS|Input")
	FOnJumpedSignature OnJumpedDelegate;

	/** 当角色进入或退出布娃娃状态时广播的委托 */
	UPROPERTY(BlueprintAssignable, Category = "ALS|Input")
	FRagdollStateChangedSignature RagdollStateChangedDelegate;

	/** 获取玩家期望的姿态 (站立/蹲下)。注意：期望姿态不等于当前实际姿态，系统会根据碰撞检测决定是否能真正站立。 */
	UFUNCTION(BlueprintGetter, Category = "ALS|Input")
	EALSStance GetDesiredStance() const { return DesiredStance; }

	/** 设置玩家期望的姿态 */
	UFUNCTION(BlueprintSetter, Category = "ALS|Input")
	void SetDesiredStance(EALSStance NewStance);

	UFUNCTION(BlueprintCallable, Server, Reliable, Category = "ALS|Input")
	void Server_SetDesiredStance(EALSStance NewStance);

	/** 设置玩家期望的步态 (走路/跑步/冲刺) */
	UFUNCTION(BlueprintCallable, Category = "ALS|Character States")
	void SetDesiredGait(EALSGait NewGait);

	UFUNCTION(BlueprintCallable, Server, Reliable, Category = "ALS|Character States")
	void Server_SetDesiredGait(EALSGait NewGait);

	/** 获取玩家期望的旋转模式 (面向速度/面向镜头/瞄准) */
	UFUNCTION(BlueprintGetter, Category = "ALS|Input")
	EALSRotationMode GetDesiredRotationMode() const { return DesiredRotationMode; }

	/** 设置玩家期望的旋转模式 */
	UFUNCTION(BlueprintSetter, Category = "ALS|Input")
	void SetDesiredRotationMode(EALSRotationMode NewRotMode);

	UFUNCTION(BlueprintCallable, Server, Reliable, Category = "ALS|Character States")
	void Server_SetDesiredRotationMode(EALSRotationMode NewRotMode);


	/** Rotation System */

	UFUNCTION(BlueprintCallable, Category = "ALS|Rotation System")
	void SetActorLocationAndTargetRotation(FVector NewLocation, FRotator NewRotation);

	/** 移动系统 (Movement System) */

	/** 判断当前是否有任何方向的移动输入 (如摇杆是否被推动) */
	UFUNCTION(BlueprintGetter, Category = "ALS|Movement System")
	bool HasMovementInput() const { return bHasMovementInput; }

	/** 获取当前步态和状态下，角色应该具有的移动设置（如最大速度、加速度曲线） */
	UFUNCTION(BlueprintCallable, Category = "ALS|Movement System")
	FALSMovementSettings GetTargetMovementSettings() const;

	/** 获取系统当前允许的最大步态（受限于当前姿态或旋转模式，例如：瞄准时不允许冲刺） */
	UFUNCTION(BlueprintCallable, Category = "ALS|Movement System")
	EALSGait GetAllowedGait() const;

	/** 根据允许的步态，计算出角色当前实际的步态 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Movement System")
	EALSGait GetActualGait(EALSGait AllowedGait) const;

	/** 判断当前是否满足冲刺的条件（例如：必须向前移动且角度偏差不大） */
	UFUNCTION(BlueprintCallable, Category = "ALS|Movement System")
	bool CanSprint() const;

	/** 防摔系统 (Breakfall System) */

	/** 蓝图可重写的事件：当角色从高处坠落触发防摔翻滚时调用 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "ALS|Movement System")
	void OnBreakfall();
	virtual void OnBreakfall_Implementation();

	/** 蓝图可重写的事件：用于在网络环境中同步播放蒙太奇动画（如翻滚动画） */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "ALS|Movement System")
	void Replicated_PlayMontage(UAnimMontage* Montage, float PlayRate);
	virtual void Replicated_PlayMontage_Implementation(UAnimMontage* Montage, float PlayRate);

	/** 蓝图必须实现的事件：根据当前角色状态返回相应的翻滚蒙太奇（如向前翻、向后翻） */
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "ALS|Movement System")
	UAnimMontage* GetRollAnimation();

	/** 实用工具 (Utility) */

	/** 获取当前动画正在播放的某条曲线的值。由于网络同步原因，它可能不仅依赖 AnimInstance，还会结合物理速率。 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Utility")
	float GetAnimCurveValue(FName CurveName) const;

	/** 设置角色当前可见的骨骼网格体（用于 Debug 模式中切换不同的模型来观察骨架） */
	UFUNCTION(BlueprintCallable, Category = "ALS|Utility")
	void SetVisibleMesh(USkeletalMesh* NewSkeletalMesh);

	UFUNCTION(BlueprintCallable, Server, Reliable, Category = "ALS|Utility")
	void Server_SetVisibleMesh(USkeletalMesh* NewSkeletalMesh);

	/** 相机系统 (Camera System) */

	/** 判断当前是否处于“右肩”越肩视角 */
	UFUNCTION(BlueprintGetter, Category = "ALS|Camera System")
	bool IsRightShoulder() const { return bRightShoulder; }

	/** 设置相机的越肩侧（左侧或右侧） */
	UFUNCTION(BlueprintCallable, Category = "ALS|Camera System")
	void SetRightShoulder(bool bNewRightShoulder);

	/** 获取第三人称相机防穿模射线的参数和起点 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Camera System")
	virtual ECollisionChannel GetThirdPersonTraceParams(FVector& TraceOrigin, float& TraceRadius);

	/** 获取第三人称相机的枢轴目标（Pivot Target），通常在角色的头部和根部之间 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Camera System")
	virtual FTransform GetThirdPersonPivotTarget();

	/** 获取第一人称相机的目标位置（通常绑定到头部的特定骨骼插槽） */
	UFUNCTION(BlueprintCallable, Category = "ALS|Camera System")
	virtual FVector GetFirstPersonCameraTarget();

	/** 将角色的相机参数（FOV 和 肩膀侧）输出给 CameraManager */
	UFUNCTION(BlueprintCallable, Category = "ALS|Camera System")
	void GetCameraParameters(float& TPFOVOut, float& FPFOVOut, bool& bRightShoulderOut) const;

	/** 注入并持有动画驱动的相机行为实例 (CameraBehavior AnimBP) */
	UFUNCTION(BlueprintCallable, Category = "ALS|Camera System")
	void SetCameraBehavior(UALSPlayerCameraBehavior* CamBeh) { CameraBehavior = CamBeh; }

	/** 核心信息获取 (Essential Information) */

	/** 获取经过物理插值处理的平滑加速度 */
	UFUNCTION(BlueprintGetter, Category = "ALS|Essential Information")
	FVector GetAcceleration() const { return Acceleration; }

	/** 判断角色是否在移动（通过判断水平速度是否大于 1.0f） */
	UFUNCTION(BlueprintGetter, Category = "ALS|Essential Information")
	bool IsMoving() const { return bIsMoving; }

	/** 获取当前的移动输入向量（方向和大小） */
	UFUNCTION(BlueprintCallable, Category = "ALS|Essential Information")
	FVector GetMovementInput() const;

	/** 获取移动输入的标量值（0到1之间），用于判断输入强度 */
	UFUNCTION(BlueprintGetter, Category = "ALS|Essential Information")
	float GetMovementInputAmount() const { return MovementInputAmount; }

	/** 获取角色当前的水平移动速度 */
	UFUNCTION(BlueprintGetter, Category = "ALS|Essential Information")
	float GetSpeed() const { return Speed; }

	/** 获取当前经过平滑插值处理后的瞄准旋转方向 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Essential Information")
	FRotator GetAimingRotation() const { return AimingRotation; }

	/** 获取控制器 Yaw 轴的旋转速率（即玩家左右甩鼠标的速度） */
	UFUNCTION(BlueprintGetter, Category = "ALS|Essential Information")
	float GetAimYawRate() const { return AimYawRate; }

	/** 玩家输入动作响应 (Input Actions) */

	/** 响应向前/向后移动输入 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "ALS|Input")
	void ForwardMovementAction(float Value);

	/** 响应向左/向右移动输入 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "ALS|Input")
	void RightMovementAction(float Value);

	/** 响应相机上下移动输入 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "ALS|Input")
	void CameraUpAction(float Value);

	/** 响应相机左右移动输入 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "ALS|Input")
	void CameraRightAction(float Value);

	/** 响应跳跃按键 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "ALS|Input")
	void JumpAction(bool bValue);

	/** 响应冲刺按键 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "ALS|Input")
	void SprintAction(bool bValue);

	/** 响应瞄准按键 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "ALS|Input")
	void AimAction(bool bValue);

	/** 响应轻点相机按键（通常用于切换左右肩视角） */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "ALS|Input")
	void CameraTapAction();

	/** 响应长按相机按键 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "ALS|Input")
	void CameraHeldAction();

	/** 响应姿态切换按键（单按蹲下/起立，双击翻滚） */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "ALS|Input")
	void StanceAction();

	/** 响应走路/跑步切换按键 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "ALS|Input")
	void WalkAction();

	/** 响应布娃娃开关按键 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "ALS|Input")
	void RagdollAction();

	/** 将旋转模式切换为：速度方向优先 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "ALS|Input")
	void VelocityDirectionAction();

	/** 将旋转模式切换为：面向镜头方向优先 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "ALS|Input")
	void LookingDirectionAction();


protected:
	/** 布娃娃系统底层更新 (Ragdoll System) */

	/** 每帧更新布娃娃的物理状态和骨骼位置 */
	void RagdollUpdate(float DeltaTime);

	/** 在布娃娃状态下，持续更新角色 Actor 的位置使其跟随骨盆物理实体 */
	void SetActorLocationDuringRagdoll(float DeltaTime);

	/** 状态变化响应 (State Changes) */

	/** 覆盖引擎原生的移动模式改变事件，用于触发 ALS 自定义状态的改变 */
	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode = 0) override;

	/** 当移动状态 (Grounded/InAir/Ragdoll/Mantling) 改变时调用，用于重置参数或触发特定逻辑 */
	virtual void OnMovementStateChanged(EALSMovementState PreviousState);

	/** 当动作状态 (None/Rolling/GettingUp) 改变时调用 */
	virtual void OnMovementActionChanged(EALSMovementAction PreviousAction);

	/** 当姿态 (Standing/Crouching) 改变时调用，用于更新胶囊体大小和镜头高度 */
	virtual void OnStanceChanged(EALSStance PreviousStance);

	/** 当旋转模式 (VelocityDirection/LookingDirection/Aiming) 改变时调用 */
	virtual void OnRotationModeChanged(EALSRotationMode PreviousRotationMode);

	/** 当步态 (Walking/Running/Sprinting) 改变时调用，用于更新最大移动速度 */
	virtual void OnGaitChanged(EALSGait PreviousGait);

	/** 当视角模式 (FP/TP) 改变时调用 */
	virtual void OnViewModeChanged(EALSViewMode PreviousViewMode);

	/** 当覆盖状态 (Default/Rifle/Pistol 等) 改变时调用，用于更新动画层和持握物品 */
	virtual void OnOverlayStateChanged(EALSOverlayState PreviousState);

	/** 当可见骨骼网格体改变时调用（通常用于 Debug 模式） */
	virtual void OnVisibleMeshChanged(const USkeletalMesh* PreviousSkeletalMesh);

	/** 覆盖引擎原生下蹲事件 */
	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

	/** 覆盖引擎原生起立事件 */
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

	/** 覆盖引擎原生跳跃事件，处理起跳动画逻辑 */
	virtual void OnJumped_Implementation() override;

	/** 覆盖引擎原生落地事件，处理落地缓冲、翻滚或恢复摩擦力 */
	virtual void Landed(const FHitResult& Hit) override;

	/** 落地后恢复默认摩擦力 */
	void OnLandFrictionReset();

	/** 每帧核心数据计算引擎：计算速度、加速度、输入量、瞄准旋转等 */
	void SetEssentialValues(float DeltaTime);

	/** 更新移动组件的相关设置（如速度限制） */
	void UpdateCharacterMovement();

	/** 处理在地面时的胶囊体旋转平滑过渡 */
	void UpdateGroundedRotation(float DeltaTime);

	/** 处理在空中时的胶囊体旋转 */
	void UpdateInAirRotation(float DeltaTime);

	/** 工具函数 (Utils) */

	/** 平滑过渡角色的旋转角度 */
	void SmoothCharacterRotation(FRotator Target, float TargetInterpSpeed, float ActorInterpSpeed, float DeltaTime);

	/** 计算在当前速度下，地面旋转应该有多快 */
	float CalculateGroundedRotationRate() const;

	/** 限制第一人称或瞄准状态下的旋转范围，防止视角穿模或扭断脖子 */
	void LimitRotation(float AimYawMin, float AimYawMax, float InterpSpeed, float DeltaTime);

	/** 设置当前的运动模型表（如基于动画速度的曲线设置） */
	void SetMovementModel();

	/** 强制触发状态更新，通常在 BeginPlay 中调用以初始化状态 */
	void ForceUpdateCharacterState();

	/** 网络同步通知 (Replication) */
	UFUNCTION(Category = "ALS|Replication")
	void OnRep_RotationMode(EALSRotationMode PrevRotMode);

	UFUNCTION(Category = "ALS|Replication")
	void OnRep_ViewMode(EALSViewMode PrevViewMode);

	UFUNCTION(Category = "ALS|Replication")
	void OnRep_OverlayState(EALSOverlayState PrevOverlayState);

	UFUNCTION(Category = "ALS|Replication")
	void OnRep_VisibleMesh(const USkeletalMesh* PreviousSkeletalMesh);


protected:
	/** 自定义移动组件 (通常在构造函数中初始化) */
	UPROPERTY()
	TObjectPtr<UALSCharacterMovementComponent> MyCharacterMovementComponent;

	/** 输入与期望状态 (Input & Desired States) */

	/** 期望的旋转模式（由于网络延迟或动画过渡，当前模式可能未立即改变） */
	UPROPERTY(EditAnywhere, Replicated, BlueprintReadWrite, Category = "ALS|Input")
	EALSRotationMode DesiredRotationMode = EALSRotationMode::LookingDirection;

	/** 期望的步态 */
	UPROPERTY(EditAnywhere, Replicated, BlueprintReadWrite, Category = "ALS|Input")
	EALSGait DesiredGait = EALSGait::Running;

	/** 期望的姿态 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Replicated, Category = "ALS|Input")
	EALSStance DesiredStance = EALSStance::Standing;

	/** 鼠标上下视角的输入灵敏度 */
	UPROPERTY(EditDefaultsOnly, Category = "ALS|Input", BlueprintReadOnly)
	float LookUpDownRate = 1.25f;

	/** 鼠标左右视角的输入灵敏度 */
	UPROPERTY(EditDefaultsOnly, Category = "ALS|Input", BlueprintReadOnly)
	float LookLeftRightRate = 1.25f;

	/** 双击姿态键触发翻滚的时间阈值 */
	UPROPERTY(EditDefaultsOnly, Category = "ALS|Input", BlueprintReadOnly)
	float RollDoubleTapTimeout = 0.3f;

	/** 标记是否触发了防摔 */
	UPROPERTY(Category = "ALS|Input", BlueprintReadOnly)
	bool bBreakFall = false;

	/** 标记是否按住了冲刺键 */
	UPROPERTY(Category = "ALS|Input", BlueprintReadOnly)
	bool bSprintHeld = false;

	/** 相机系统设置 (Camera System) */

	/** 第三人称视角 FOV */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "ALS|Camera System")
	float ThirdPersonFOV = 90.0f;

	/** 第一人称视角 FOV */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "ALS|Camera System")
	float FirstPersonFOV = 90.0f;

	/** 标记相机是否在右肩上方 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "ALS|Camera System")
	bool bRightShoulder = false;

	/** 移动系统设置 (Movement System) */

	/** 指向数据表中的一条记录，定义了各个步态下的速度和物理曲线 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Movement System")
	FDataTableRowHandle MovementModel;

	/** 核心信息缓存 (Essential Information) */

	/** 物理加速度（手动计算的差值） */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Essential Information")
	FVector Acceleration = FVector::ZeroVector;

	/** 是否正在移动 */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Essential Information")
	bool bIsMoving = false;

	/** 是否有移动输入 */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Essential Information")
	bool bHasMovementInput = false;

	/** 最后一次移动时的速度方向旋转值（用于停止时保持方向） */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Essential Information")
	FRotator LastVelocityRotation;

	/** 最后一次输入的方向旋转值 */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Essential Information")
	FRotator LastMovementInputRotation;

	/** 水平移动速度大小 */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Essential Information")
	float Speed = 0.0f;

	/** 归一化的移动输入强度（0~1） */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Essential Information")
	float MovementInputAmount = 0.0f;

	/** 瞄准时相机左右转动的速率（用于触发快速转身动画） */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Essential Information")
	float AimYawRate = 0.0f;

	/** 网络同步的核心信息 (Replicated Essential Information) */

	/** 平滑处理后的最大加速度（用于模拟代理预测移动） */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Essential Information")
	float EasedMaxAcceleration = 0.0f;

	/** 同步给客户端的当前加速度 */
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "ALS|Essential Information")
	FVector ReplicatedCurrentAcceleration = FVector::ZeroVector;

	/** 同步给客户端的控制旋转（相机的朝向） */
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "ALS|Essential Information")
	FRotator ReplicatedControlRotation = FRotator::ZeroRotator;

	/** 网络同步的骨骼网格体信息 (Replicated Skeletal Mesh Information) */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|Skeletal Mesh", ReplicatedUsing = OnRep_VisibleMesh)
	TObjectPtr<USkeletalMesh> VisibleMesh = nullptr;

	/** 当前状态值 (State Values) */

	/** 当前覆盖状态（如持握步枪、手枪等） */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "ALS|State Values", ReplicatedUsing = OnRep_OverlayState)
	EALSOverlayState OverlayState = EALSOverlayState::Default;

	/** 进入地面状态的类型（如正常落地、翻滚落地） */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|State Values")
	EALSGroundedEntryState GroundedEntryState;

	/** 当前的基础移动状态（地面、空中、翻越、布娃娃） */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|State Values")
	EALSMovementState MovementState = EALSMovementState::None;

	/** 上一帧的移动状态 */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|State Values")
	EALSMovementState PrevMovementState = EALSMovementState::None;

	/** 当前正在执行的特殊动作（如翻滚、起立） */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|State Values")
	EALSMovementAction MovementAction = EALSMovementAction::None;

	/** 当前实际的旋转模式 */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|State Values", ReplicatedUsing = OnRep_RotationMode)
	EALSRotationMode RotationMode = EALSRotationMode::LookingDirection;

	/** 当前实际的步态 */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|State Values")
	EALSGait Gait = EALSGait::Walking;

	/** 当前实际的姿态 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|State Values")
	EALSStance Stance = EALSStance::Standing;

	/** 当前实际的视角模式 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|State Values", ReplicatedUsing = OnRep_ViewMode)
	EALSViewMode ViewMode = EALSViewMode::ThirdPerson;

	/** 覆盖层状态的整数索引（用于动画蓝图中的按整数混合） */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|State Values")
	int32 OverlayOverrideState = 0;

	/** 移动系统数据 (Movement System) */

	/** 存储从数据表中读取的当前移动状态参数（如各种状态下的速度限制） */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Movement System")
	FALSMovementStateSettings MovementData;

	/** 旋转系统数据 (Rotation System) */

	/** 原地旋转或平滑旋转的目标角度 */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Rotation System")
	FRotator TargetRotation = FRotator::ZeroRotator;

	/** 在空中时的旋转偏角 */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Rotation System")
	FRotator InAirRotation = FRotator::ZeroRotator;

	/** 动画曲线驱动的 Yaw 轴偏移量（用于让角色身体微微侧倾） */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Rotation System")
	float YawOffset = 0.0f;

	/** 防摔系统设置 (Breakfall System) */

	/** 如果玩家以超过特定速度落地，是否自动触发防摔翻滚 */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "ALS|Breakfall System")
	bool bBreakfallOnLand = true;

	/** 触发防摔翻滚所需的最小垂直速度 */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "ALS|Breakfall System", meta = (EditCondition ="bBreakfallOnLand"))
	float BreakfallOnLandVelocity = 700.0f;

	/** 布娃娃系统设置 (Ragdoll System) */

	/** 如果骨架的骨盆(Pelvis)骨骼是反向的，勾选此项以反转计算符号 */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "ALS|Ragdoll System")
	bool bReversedPelvis = false;

	/** 如果玩家以超过特定速度落地，是否自动变成布娃娃 */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "ALS|Ragdoll System")
	bool bRagdollOnLand = false;

	/** 触发落地布娃娃所需的最小垂直速度 */
	UPROPERTY(BlueprintReadWrite, EditDefaultsOnly, Category = "ALS|Ragdoll System", meta = (EditCondition ="bRagdollOnLand"))
	float RagdollOnLandVelocity = 1000.0f;

	/** 布娃娃是否正在接触地面 */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Ragdoll System")
	bool bRagdollOnGround = false;

	/** 布娃娃当前是面朝上(true)还是面朝下(false) */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Ragdoll System")
	bool bRagdollFaceUp = false;

	/** 进入布娃娃状态前的最后一次速度（用于赋予布娃娃初始动量） */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Ragdoll System")
	FVector LastRagdollVelocity = FVector::ZeroVector;

	/** 同步布娃娃目标位置（用于网络对齐） */
	UPROPERTY(BlueprintReadOnly, Replicated, Category = "ALS|Ragdoll System")
	FVector TargetRagdollLocation = FVector::ZeroVector;

	/* 服务器在布娃娃状态施加的拉力（用于纠正位置误差）*/
	float ServerRagdollPull = 0.0f;

	/* 专用服务器默认的骨骼网格体可见性及动画 Tick 选项（优化相关）*/
	EVisibilityBasedAnimTickOption DefVisBasedTickOp;

	/* 记录进入布娃娃前是否开启了 URO（更新速率优化）*/
	bool bPreRagdollURO = false;

	/** 缓存变量 (Cached Variables) */

	/** 上一帧的速度 */
	FVector PreviousVelocity = FVector::ZeroVector;

	/** 上一帧的瞄准 Yaw 轴角度 */
	float PreviousAimYaw = 0.0f;

	/** 相机行为动画实例的缓存指针 */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Camera")
	TObjectPtr<UALSPlayerCameraBehavior> CameraBehavior;

	/** 记录最后一次按下姿态键的时间（用于双击判定） */
	float LastStanceInputTime = 0.0f;

	/* 定时器句柄，用于在落地事件后延迟恢复地面摩擦力 */
	FTimerHandle OnLandedFrictionResetTimer;

	/* 记录上一帧的平滑瞄准旋转（用于平滑过渡） */
	FRotator AimingRotation = FRotator::ZeroRotator;

	/** 是否启用网络优化（如果不在单机模式下，会禁用基于动画曲线的精细移动控制，避免网络抖动） */
	bool bEnableNetworkOptimizations = false;

private:
	/** Debug 绘制组件的指针 */
	UPROPERTY()
	TObjectPtr<UALSDebugComponent> ALSDebugComponent = nullptr;
};

