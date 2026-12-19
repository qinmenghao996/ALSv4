// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "GameFramework/Character.h"
#include "Library/ALS_CharacterEnumLibrary.h"
#include "Library/ALS_CharacterStructLibrary.h"
#include "TimerManager.h"
#include "ALS_BaseCharacter.generated.h"

class UALS_PlayerCameraBehavior;
class UAnimInstance;
class UAnimMontage;
class UCameraComponent;
class UMaterialInstanceDynamic;
class USpringArmComponent;

/*p39第一人称-输入处理[摄像机]*/
const FName NAME_FP_Camera(TEXT("FP_Camera"));
/*p39第一人称-输入处理[摄像机]*/

/*p35 跳跃处理*/
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FALS_OnJumpedSignature);
/*p35 跳跃处理*/

/**
 * 自定义基础角色类 (My Custom ALS Base Character)
 * 
 * 【3C 设计哲学解析：Character 的核心职责】
 * 在 ALS 的 3C (Character, Control, Camera) 架构中，角色 (Character) 是绝对的中心枢纽（Hub）。
 * 
 * 1. 它是【状态的容器】：它记录着当前是跑、跳、蹲还是瞄准（通过各种枚举状态）。
 * 2. 它是【控制的接收者】：PlayerController 只负责按键捕获，然后把指令（比如“向左转”）发送给 Character。
 * 3. 它是【相机的数据源】：我们在 ALS_PlayerCameraManager 中看到，相机通过 OnPossess 与角色绑定。
 *			之后，相机会不断调用角色身上的 GetThirdPersonPivotTarget 等接口，来决定相机该看哪儿。
 * 4. 它是【动画的驱动者】：AnimBP 不直接算物理，而是每一帧从 Character 这里抄作业（抄速度、加速度、转角），然后播动画。
 * 
 * 简而言之：不要在角色身上放弹簧臂！角色的任务是提供“锚点”和“参数”，具体的镜头运动交给 CameraManager 去算。
 */

UCLASS()
class ALSV4L_API AALS_BaseCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AALS_BaseCharacter();
	/* p3球形检测 */
	virtual void Tick(float DeltaSeconds) override;
	/* p3球形检测 */

	/* p1移动输入*/
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	/* p1移动输入*/

protected:
	/* p7动态材质设置角色颜色 */
	virtual void BeginPlay() override;
	void InitializeDynamicMaterials();
	void ApplyCharacterColor();
	/* p7动态材质设置角色颜色 */

	/* p2蹲伏与跳跃 */
	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode) override;
	/*p35 跳跃处理*/
	virtual void OnJumped_Implementation() override;
	virtual void Landed(const FHitResult& Hit) override;
	/*p35 跳跃处理*/
	/* p2蹲伏与跳跃 */

	/* p3球形检测 */
	bool SphereTraceCheck(FHitResult& HitResult) const;
	/* p3球形检测 */

	/* p6基于状态机的摄像机 */
	void SetMovementState(EALS_MovementState NewMovementState);
	/*p35 跳跃处理*/
	void OnMovementStateChanged(EALS_MovementState PreviousMovementState);
	/*p35 跳跃处理*/
	void SetStance(EALS_Stance NewStance);
	/*p34 翻滚处理*/
	void OnMovementActionChanged(EALS_MovementAction PreviousMovementAction);
	/*p34 翻滚处理*/
	/* p6基于状态机的摄像机 */

	/* p8数据驱动的步态切换 */
	void SetGait(EALS_Gait NewGait);
	/* p8数据驱动的步态切换 */

	/* p20动态步态调整 */
	/** 设置玩家期望的步态。实际步态仍由当前速度动态计算。 */
	void SetDesiredGait(EALS_Gait NewGait);
	/* p20动态步态调整 */

	/* 瞄准输入 */
	/** 设置非瞄准状态下希望回到的旋转模式。 */
	void SetDesiredRotationMode(EALS_RotationMode NewRotationMode);

	/** 旋转模式真正变化后的集中处理点，用来同步相机和移动设置。 */
	void OnRotationModeChange(EALS_RotationMode PreviousActualRotationMode);
	/* 瞄准输入 */

	/*p38观察模式-输入处理*/
	/** 视角模式真正变化后的集中处理点，用来处理第一/第三人称和旋转模式之间的约束。 */
	void OnViewModeChange(EALS_ViewMode PreviousActualViewMode);
	/*p38观察模式-输入处理*/

	/* p1临时相机组件*/
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Camera")
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Camera")
	TObjectPtr<UCameraComponent> Camera;
	/* p1临时相机组件*/

	/* p1移动输入*/
	void MoveForward(float Value);
	void MoveRight(float Value);
	void LookUp(float Value);
	void LookRight(float Value);
	/* 瞄准输入 */
	void VelocityDirectionActionPressed();
	void LookingDirectionActionPressed();
	void AimActionPressed();
	void AimActionReleased();
	/* 瞄准输入 */
	/*p38观察模式-输入处理*/
	void CameraActionPressed();
	void CameraActionReleased();
	void CameraTapAction();
	void CameraHeldAction();
	/*p38观察模式-输入处理*/
	/* p2蹲伏与跳跃 */
	void JumpActionPressed();
	void JumpActionReleased();
	void StanceActionPressed();
	void StanceActionReleased();
	/* p2蹲伏与跳跃 */

	/* p8数据驱动的步态切换 */
	void WalkActionPressed();
	void SprintActionPressed();
	void SprintActionReleased();
	void SetMovementModel();
	/* p9移动步幅与走跑混合 */
	void SetEssentialValues(float DeltaSeconds);
	/* p9移动步幅与走跑混合 */
	void UpdateCharacterMovement();
	void UpdateDynamicMovementSettings(EALS_Gait AllowedGait);
	FALS_MovementSettings GetTargetMovementSettings() const;
	/* p8数据驱动的步态切换 */

	/* p20动态步态调整 */
	/** 根据姿态、旋转模式和冲刺条件，计算当前允许达到的最高步态。 */
	EALS_Gait GetAllowedGait() const;

	/** 根据真实移动速度计算当前实际步态。 */
	EALS_Gait GetActualGait(EALS_Gait AllowedGait) const;

	/** 判断当前输入方向和输入强度是否满足冲刺条件。 */
	bool CanSprint() const;
	/* p20动态步态调整 */

	/* p14旋转处理 */
	void UpdateGroundedRotation(float DeltaSeconds);
	void UpdateInAirRotation(float DeltaSeconds);
	void SmoothCharacterRotation(FRotator Target, float TargetInterpSpeed, float ActorInterpSpeed, float DeltaSeconds);
	float CalculateGroundedRotationRate() const;
	void LimitRotation(float AimYawMin, float AimYawMax, float InterpSpeed, float DeltaSeconds);
	float GetMappedSpeed() const;
	/* p14旋转处理 */

	/* p15旋转偏移 */
	float GetAnimCurveValue(FName CurveName) const;
	/* p15旋转偏移 */

	/*p35 跳跃处理*/
	void EventOnJumped();
	void EventOnLanded();
	void OnBreakfall();
	void ResetBreakFall();
	void OnLandFrictionReset();
	UAnimMontage* GetRollAnimation() const;
	/*p35 跳跃处理*/

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Input")
	float LookUpDownRate = 1.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Input")
	float LookLeftRightRate = 1.25f;
	/* p1移动输入*/
	
	/** 第三人称视角 FOV (默认广角，跑动时可能拉大) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "ALS|Camera System")
	float ThirdPersonFOV = 90.0f;

	/*p39第一人称-输入处理[摄像机]*/
	/** 第一人称视角 FOV */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "ALS|Camera System")
	float FirstPersonFOV = 90.0f;
	/*p39第一人称-输入处理[摄像机]*/

	/** 标记相机是否在右肩上方 (用于越肩视角的左右切换) */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "ALS|Camera System")
	bool bRightShoulder = false;

	/*p38观察模式-输入处理*/
	/** CameraAction 按住超过这个时间后，从短按切换为长按语义。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Input")
	float CameraActionHoldTime = 0.2f;

	bool bCameraHeldTriggered = false;

	FTimerHandle CameraActionHoldTimer;
	/*p38观察模式-输入处理*/

	/* p7动态材质设置角色颜色 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Materials")
	int32 HeadMaterialIndex = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ALS|Materials")
	FLinearColor CharacterColor = FLinearColor(1.0f, 1.0f, 0.25f, 1.0f);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Materials")
	TObjectPtr<UMaterialInstanceDynamic> HeadMaterial = nullptr;
	/* p7动态材质设置角色颜色 */
	
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Camera")
	TObjectPtr<UALS_PlayerCameraBehavior> CameraBehavior;
	
	/** 当前的基础移动状态（地面、空中、翻越、布娃娃） */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|State Values")
	EALS_MovementState MovementState = EALS_MovementState::None;

	/*p35 跳跃处理*/
	/** 上一个基础移动状态，供状态切换响应和调试观察。 */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|State Values")
	EALS_MovementState PreviousMovementState = EALS_MovementState::None;
	/*p35 跳跃处理*/
		
	/** 当前正在执行的特殊动作（如翻滚、起立） */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|State Values")
	EALS_MovementAction MovementAction = EALS_MovementAction::None;

	/** 当前实际的步态 */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|State Values")
	EALS_Gait Gait = EALS_Gait::Walking;

	/* p20动态步态调整 */
	/** 玩家期望的步态。它是操作意图，不代表角色已经达到对应速度。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ALS|Input")
	EALS_Gait DesiredGait = EALS_Gait::Running;

	/*p34 翻滚处理*/
	/** 玩家期望的姿态。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ALS|Input")
	EALS_Stance DesiredStance = EALS_Stance::Standing;

	/** 翻滚双击判定超时时间。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Input")
	float RollDoubleTapTimeout = 0.3f;

	/** 翻滚蒙太奇。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Animation")
	TObjectPtr<UAnimMontage> RollMontage = nullptr;

	/*p35 跳跃处理*/
	/** 空中按姿态键打开的短暂防摔窗口，落地时用于触发 BreakFall 翻滚。 */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Input")
	bool bBreakFall = false;

	/** 防摔输入窗口，对应蓝图 Retriggerable Delay 0.4 秒。 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Input")
	float BreakFallInputWindow = 0.4f;
	/*p35 跳跃处理*/

	/** 上一次按键的时间。 */
	float LastStanceInputTime = 0.0f;

	/*p35 跳跃处理*/
	FTimerHandle BreakFallTimer;
	FTimerHandle OnLandedFrictionResetTimer;
	/*p35 跳跃处理*/
	/*p34 翻滚处理*/
	/* p20动态步态调整 */

	/* 瞄准输入 */
	/** 非瞄准时希望保持的旋转模式。按住瞄准会临时覆盖，松开后回到这个值。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "ALS|Input")
	EALS_RotationMode DesiredRotationMode = EALS_RotationMode::LookingDirection;
	/* 瞄准输入 */
		
	/* p16速度方向 */
	/** 当前实际的旋转模式 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|State Values")
	EALS_RotationMode RotationMode = EALS_RotationMode::LookingDirection;
	/* p16速度方向 */

	/* 瞄准输入 */
	/** 上一个实际旋转模式，供后续动画过渡或调试判断“从哪种模式切来”。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|State Values")
	EALS_RotationMode PreviousRotationMode = EALS_RotationMode::LookingDirection;
	/* 瞄准输入 */
	
	/** 当前实际的姿态 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|State Values")
	EALS_Stance Stance = EALS_Stance::Standing;
	
	/** 当前实际的视角模式 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|State Values")
	EALS_ViewMode ViewMode = EALS_ViewMode::ThirdPerson;

	/*p38观察模式-输入处理*/
	/** 上一个实际视角模式，供视角切换过渡或调试判断“从哪种视角切来”。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|State Values")
	EALS_ViewMode PreviousViewMode = EALS_ViewMode::ThirdPerson;
	/*p38观察模式-输入处理*/

	/* p8数据驱动的步态切换 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "ALS|Movement System")
	FDataTableRowHandle MovementModel;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Movement System")
	FALS_MovementStateSettings MovementData;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Movement System")
	FALS_MovementSettings CurrentMovementSettings;
	/* p8数据驱动的步态切换 */

	/* p15旋转偏移 */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Animation")
	TObjectPtr<UAnimInstance> MainAnimInstance = nullptr;
	/* p15旋转偏移 */

	/* p9移动步幅与走跑混合 */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Essential Information")
	FVector Acceleration = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "ALS|Essential Information")
	FVector PreviousVelocity = FVector::ZeroVector;

	UPROPERTY(BlueprintReadOnly, Category = "ALS|Essential Information")
	FVector MovementInput = FVector::ZeroVector;

	/*p40瞄准偏移-数据获取*/
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Essential Information")
	FRotator AimingRotation = FRotator::ZeroRotator;

	UPROPERTY(BlueprintReadOnly, Category = "ALS|Essential Information")
	FRotator PreviousAimingRotation = FRotator::ZeroRotator;
	/*p40瞄准偏移-数据获取*/

	UPROPERTY(BlueprintReadOnly, Category = "ALS|Essential Information")
	float Speed = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "ALS|Essential Information")
	float MovementInputAmount = 0.0f;

	/*p40瞄准偏移-数据获取*/
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Essential Information")
	float AimYawRate = 0.0f;
	/*p40瞄准偏移-数据获取*/

	UPROPERTY(BlueprintReadOnly, Category = "ALS|Essential Information")
	bool bIsMoving = false;

	UPROPERTY(BlueprintReadOnly, Category = "ALS|Essential Information")
	bool bHasMovementInput = false;

	/* p14旋转处理 */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Rotation System")
	FRotator TargetRotation = FRotator::ZeroRotator;

	UPROPERTY(BlueprintReadOnly, Category = "ALS|Essential Information")
	FRotator LastVelocityRotation = FRotator::ZeroRotator;

	UPROPERTY(BlueprintReadOnly, Category = "ALS|Essential Information")
	FRotator LastMovementInputRotation = FRotator::ZeroRotator;

	UPROPERTY(BlueprintReadOnly, Category = "ALS|Essential Information")
	FRotator PreviousActorRotation = FRotator::ZeroRotator;
	/* p14旋转处理 */

	/*p35 跳跃处理*/
	/** 空中普通旋转目标：起跳时取速度方向或角色当前方向，瞄准时会刷新为 ActorRotation。 */
	UPROPERTY(BlueprintReadOnly, Category = "ALS|Rotation System")
	FRotator InAirRotation = FRotator::ZeroRotator;
	/*p35 跳跃处理*/
	/* p9移动步幅与走跑混合 */

public:	
	/*p35 跳跃处理*/
	/** 角色真正起跳时广播给动画实例，对应蓝图里的 BPI Jumped。 */
	UPROPERTY(BlueprintAssignable, Category = "ALS|Input")
	FALS_OnJumpedSignature OnJumpedDelegate;
	/*p35 跳跃处理*/

	/** 
	 * 【相机接口】获取第三人称相机的防穿模射线参数。
	 * 返回射线的起点和半径，CameraManager 用它来检测背后有没有墙，以防相机穿墙。
	 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Camera System")
	virtual ECollisionChannel GetThirdPersonTraceParams(FVector& TraceOrigin, float& TraceRadius);

	/** 
	 * 【相机接口】获取第三人称相机的枢轴目标（Pivot Target）。
	 * 这是相机看向和环绕的“原点”。通常我们在头部和骨盆之间找一个点，让相机的注视感更自然。
	 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Camera System")
	virtual FTransform GetThirdPersonPivotTarget();
	
	/** 
	 * 【相机接口】获取第一人称相机的目标位置。
	 * 通常直接绑定到角色的头部骨骼 (如 "head" 插槽) 上。
	 */
	/*p39第一人称-输入处理[摄像机]*/
	UFUNCTION(BlueprintCallable, Category = "ALS|Camera System")
	virtual FVector GetFirstPersonCameraTarget();
	/*p39第一人称-输入处理[摄像机]*/

	/** 
	 * 【相机接口】批量输出当前的相机参数给 CameraManager。
	 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Camera System")
	void GetCameraParameters(float& TPFOVOut, float& FPFOVOut, bool& bRightShoulderOut) const;
	
	/** 
	 * 【初始化接口】注入并持有动画驱动的相机行为实例。
	 * 由 CameraManager 在 OnPossess 时调用。
	 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Camera System")
	void SetCameraBehavior(UALS_PlayerCameraBehavior* CamBeh) { CameraBehavior = CamBeh; }
	
	// ========================================================================
	// 【状态获取接口 (Getters)】：数据流的核心
	// CameraManager 和 AnimInstance 都是通过这些接口来“偷窥”角色的当前状态的。
	// ========================================================================

	/** 获取当前的基础移动状态（在地面？在空中？在爬墙？） */
	UFUNCTION(BlueprintGetter, Category = "ALS|Character States")
	EALS_MovementState GetMovementState() const { return MovementState; }
	
	/** 获取当前的动作状态（在翻滚？在起立？还是正常状态？） */
	UFUNCTION(BlueprintGetter, Category = "ALS|Character States")
	EALS_MovementAction GetMovementAction() const { return MovementAction; }
	
	/** 获取当前的越肩状态（决定相机偏左还是偏右，这通常可以通过鼠标中键切换） */
	UFUNCTION(BlueprintGetter, Category = "ALS|Camera System")
	bool IsRightShoulder() const { return bRightShoulder; }

	/*p38观察模式-输入处理*/
	/** 设置越肩视角侧，并同步给 CameraBehavior。 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Camera System")
	void SetRightShoulder(bool bNewRightShoulder);
	/*p38观察模式-输入处理*/
	
	/** 获取当前的步态（是走、跑、还是冲刺？） */
	UFUNCTION(BlueprintGetter, Category = "ALS|Character States")
	EALS_Gait GetGait() const { return Gait; }

	/* p20动态步态调整 */
	/** 获取玩家当前期望达到的步态。 */
	UFUNCTION(BlueprintGetter, Category = "ALS|Character States")
	EALS_Gait GetDesiredGait() const { return DesiredGait; }
	/* p20动态步态调整 */

	/* 瞄准输入 */
	/** 获取非瞄准状态下希望恢复的旋转模式。 */
	UFUNCTION(BlueprintGetter, Category = "ALS|Character States")
	EALS_RotationMode GetDesiredRotationMode() const { return DesiredRotationMode; }
	/* 瞄准输入 */
	
	/** 获取当前的旋转模式（是跟随摇杆转，还是保持看向镜头？） */
	UFUNCTION(BlueprintGetter, Category = "ALS|Character States")
	EALS_RotationMode GetRotationMode() const { return RotationMode; }

	/* p16速度方向 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Character States")
	void SetRotationMode(EALS_RotationMode NewRotationMode);
	/* p16速度方向 */

	/*p34 翻滚处理*/
	UFUNCTION(BlueprintCallable, Category = "ALS|Character States")
	void SetDesiredStance(EALS_Stance NewDesiredStance);

	UFUNCTION(BlueprintCallable, Category = "ALS|Character States")
	void SetMovementAction(EALS_MovementAction NewMovementAction);
	/*p34 翻滚处理*/
	
	/** 获取当前的姿态（站着还是蹲着？） */
	UFUNCTION(BlueprintGetter, Category = "ALS|Character States")
	EALS_Stance GetStance() const { return Stance; }

	/*p34 翻滚处理*/
	/** 获取期望的姿态 */
	UFUNCTION(BlueprintGetter, Category = "ALS|Character States")
	EALS_Stance GetDesiredStance() const { return DesiredStance; }
	/*p34 翻滚处理*/
	
	/** 获取当前的视角模式（第一人称还是第三人称？） */
	UFUNCTION(BlueprintGetter, Category = "ALS|Character States")
	EALS_ViewMode GetViewMode() const { return ViewMode; }

	/*p38观察模式-输入处理*/
	UFUNCTION(BlueprintCallable, Category = "ALS|Character States")
	void SetViewMode(EALS_ViewMode NewViewMode);
	/*p38观察模式-输入处理*/

	/* p9移动步幅与走跑混合 */
	UFUNCTION(BlueprintGetter, Category = "ALS|Essential Information")
	FVector GetAcceleration() const { return Acceleration; }

	UFUNCTION(BlueprintGetter, Category = "ALS|Essential Information")
	bool IsMoving() const { return bIsMoving; }

	UFUNCTION(BlueprintCallable, Category = "ALS|Essential Information")
	FVector GetMovementInput() const { return MovementInput; }

	UFUNCTION(BlueprintGetter, Category = "ALS|Essential Information")
	float GetMovementInputAmount() const { return MovementInputAmount; }

	UFUNCTION(BlueprintGetter, Category = "ALS|Essential Information")
	float GetSpeed() const { return Speed; }

	/*p40瞄准偏移-数据获取*/
	UFUNCTION(BlueprintCallable, Category = "ALS|Essential Information")
	FRotator GetAimingRotation() const { return AimingRotation; }

	UFUNCTION(BlueprintGetter, Category = "ALS|Essential Information")
	float GetAimYawRate() const { return AimYawRate; }

	UFUNCTION(BlueprintCallable, Category = "ALS|Essential Information")
	void GetEssentialValue(FVector& Velocity, FVector& OutAcceleration, FVector& OutMovementInput,
	                       bool& bOutIsMoving, bool& bOutHasMovementInput, float& OutSpeed,
	                       float& OutMovementInputAmount, FRotator& OutAimingRotation,
	                       float& OutAimYawRate) const;
	/*p40瞄准偏移-数据获取*/

	/* p16速度方向 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Character States")
	void GetCurrentStates(EALS_MovementState& OutMovementState, EALS_Stance& OutStance, EALS_Gait& OutGait,
	                      EALS_RotationMode& OutRotationMode) const;
	/* p16速度方向 */
	/* p9移动步幅与走跑混合 */
};
