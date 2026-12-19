// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/ALS_BaseCharacter.h"

#include "Animation/AnimInstance.h"
#include "Animation/ALS_PlayerCameraBehavior.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "TimerManager.h"

/* p15旋转偏移 */
static const FName NAME_YawOffset(TEXT("YawOffset"));
/* p15旋转偏移 */

/*P27 原地旋转根旋转*/
// 原地旋转动画中的曲线名。
// Rotate Left / Rotate Right 状态内部通过 Modify Curve 写入这条曲线，
// Character 每帧读取它来真正旋转 Actor，而不是只播放转身动画。
static const FName NAME_RotationAmount(TEXT("RotationAmount"));
/*P27 原地旋转根旋转*/

/* p17摄像机系统*/
static const FName NAME_TP_CameraTrace_R(TEXT("TP_CameraTrace_R"));
static const FName NAME_TP_CameraTrace_L(TEXT("TP_CameraTrace_L"));
static const FName NAME_ALS_HeadSocket(TEXT("Head"));
static const FName NAME_ALS_RootSocket(TEXT("root"));
/* p17摄像机系统*/

AALS_BaseCharacter::AALS_BaseCharacter()
{
	// 确保角色可以 Tick，因为 ALS 的平滑计算（如加速度插值）严重依赖每帧更新
	PrimaryActorTick.bCanEverTick = true;

	/* p1临时相机组件*/
	// SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	// SpringArm->SetupAttachment(GetRootComponent());
	// SpringArm->TargetArmLength = 300.0f;
	// SpringArm->SocketOffset = FVector(0.0f, 0.0f, 60.0f);
	// SpringArm->bUsePawnControlRotation = true;
	// SpringArm->bInheritPitch = true;
	// SpringArm->bInheritYaw = true;
	// SpringArm->bInheritRoll = true;
	// SpringArm->bDoCollisionTest = true;
	// SpringArm->ProbeSize = 12.0f;
	// SpringArm->ProbeChannel = ECC_Camera;
	//
	// Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	// Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
	// Camera->bUsePawnControlRotation = false;
	//
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	
	/* p14旋转处理 */
	GetCharacterMovement()->bOrientRotationToMovement = false;
	/* p14旋转处理 */
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);
	GetCharacterMovement()->GetNavAgentPropertiesRef().bCanCrouch = true;
	/* p1临时相机组件*/
}

/* p7动态材质设置角色颜色 */
void AALS_BaseCharacter::BeginPlay()
{
	Super::BeginPlay();

	/* p15旋转偏移 */
	GetMesh()->AddTickPrerequisiteActor(this);
	MainAnimInstance = GetMesh()->GetAnimInstance();
	/* p15旋转偏移 */

	/* p9移动步幅与走跑混合 */
	AimingRotation = GetControlRotation();
	PreviousAimingRotation = AimingRotation;
	PreviousVelocity = GetVelocity();
	/* p9移动步幅与走跑混合 */

	/* p14旋转处理 */
	TargetRotation = GetActorRotation(); // ALS 内部旋转目标，Actor 不直接追最终目标，而是追它
	/* p16速度方向 */
	LastVelocityRotation = TargetRotation;// 最后一次有速度时的方向
	/* p16速度方向 */
	LastMovementInputRotation = TargetRotation; // 最后一次有输入时的方向
	/*p35 跳跃处理*/
	InAirRotation = TargetRotation;
	/*p35 跳跃处理*/
	/* p14旋转处理 */

	InitializeDynamicMaterials();
	ApplyCharacterColor();

	/* p8数据驱动的步态切换 */
	SetMovementModel();
	SetMovementState(GetCharacterMovement()->IsMovingOnGround()
		                 ? EALS_MovementState::Grounded
		                 : EALS_MovementState::InAir);
	/* p8数据驱动的步态切换 */

	/*p38观察模式-输入处理*/
	// BeginPlay 也走状态变化入口，让初始视角/旋转/姿态和运行时切换使用同一套副作用规则。
	OnRotationModeChange(PreviousRotationMode);
	OnViewModeChange(PreviousViewMode);

	if (DesiredStance == EALS_Stance::Standing)
	{
		UnCrouch();
	}
	else if (DesiredStance == EALS_Stance::Crouching)
	{
		Crouch();
	}

	UpdateCharacterMovement();
	/*p38观察模式-输入处理*/
}

void AALS_BaseCharacter::InitializeDynamicMaterials()
{
	if (!GetMesh())
	{
		return;
	}

	HeadMaterial = GetMesh()->CreateDynamicMaterialInstance(HeadMaterialIndex);
}

void AALS_BaseCharacter::ApplyCharacterColor()
{
	if (!HeadMaterial)
	{
		return;
	}

	HeadMaterial->SetVectorParameterValue(TEXT("BaseColor"), CharacterColor);
}
/* p7动态材质设置角色颜色 */
/* p3球形检测 */
void AALS_BaseCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	/* p9移动步幅与走跑混合 */
	SetEssentialValues(DeltaSeconds);
	/* p9移动步幅与走跑混合 */

	/* p8数据驱动的步态切换 */
	if (MovementState == EALS_MovementState::Grounded)
	{
		UpdateCharacterMovement();
		/* p14旋转处理 */
		UpdateGroundedRotation(DeltaSeconds);
		/* p14旋转处理 */
	}
	/* p14旋转处理 */
	else if (MovementState == EALS_MovementState::InAir)
	{
		UpdateInAirRotation(DeltaSeconds);
	}

	// 缓存当前帧旋转，供下一帧计算旋转速率使用
	PreviousActorRotation = GetActorRotation();
	/* p14旋转处理 */
	/* p8数据驱动的步态切换 */

	// FHitResult HitResult;
	// if (SphereTraceCheck(HitResult))
	// {
	// 	if (AActor* HitActor = HitResult.GetActor())
	// 	{
	// 		UKismetSystemLibrary::PrintString(this, HitActor->GetName(), true, true, FLinearColor::Blue, 0.0f);
	// 	}
	// }
}

bool AALS_BaseCharacter::SphereTraceCheck(FHitResult& HitResult) const
{
	const FVector CapsuleLocation = GetCapsuleComponent()->GetComponentLocation();
	const FVector CapsuleUp = GetCapsuleComponent()->GetUpVector();
	const float CapsuleHalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector MeshRightOffset = GetMesh()->GetRightVector() * 50.0f;

	const FVector Start = CapsuleLocation - CapsuleUp * CapsuleHalfHeight + MeshRightOffset;
	const FVector End = CapsuleLocation + MeshRightOffset;

	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(const_cast<AALS_BaseCharacter*>(this));

	return UKismetSystemLibrary::SphereTraceSingle(
		const_cast<AALS_BaseCharacter*>(this),
		Start,
		End,
		50.0f,
		UEngineTypes::ConvertToTraceType(ECC_Visibility),
		false,
		ActorsToIgnore,
		EDrawDebugTrace::ForOneFrame,
		HitResult,
		true,
		FLinearColor::Red,
		FLinearColor::Green,
		5.0f);
}
/* p3球形检测 */

/* p1移动输入*/
void AALS_BaseCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	PlayerInputComponent->BindAxis(TEXT("MoveForward/Backwards"), this, &AALS_BaseCharacter::MoveForward);
	PlayerInputComponent->BindAxis(TEXT("MoveRight/Left"), this, &AALS_BaseCharacter::MoveRight);
	PlayerInputComponent->BindAxis(TEXT("LookUp/Down"), this, &AALS_BaseCharacter::LookUp);
	PlayerInputComponent->BindAxis(TEXT("LookLeft/Right"), this, &AALS_BaseCharacter::LookRight);
	PlayerInputComponent->BindAction(TEXT("JumpAction"), IE_Pressed, this, &AALS_BaseCharacter::JumpActionPressed);
	PlayerInputComponent->BindAction(TEXT("JumpAction"), IE_Released, this, &AALS_BaseCharacter::JumpActionReleased);
	/*p33 主地面状态-蹲伏切换*/
	// 蓝图版 StanceAction 只接 Pressed：
	// Pressed -> MultiTapInput -> First Press -> Switch on Stance -> Crouch / UnCrouch。
	// 本章 C++ 版也改成“按一次切换站立/蹲伏”，不再使用 Released 做松开站起。
	PlayerInputComponent->BindAction(TEXT("StanceAction"), IE_Pressed, this, &AALS_BaseCharacter::StanceActionPressed);
	/*p33 主地面状态-蹲伏切换*/
	/* p8数据驱动的步态切换 */
	PlayerInputComponent->BindAction(TEXT("WalkAtion"), IE_Pressed, this, &AALS_BaseCharacter::WalkActionPressed);
	PlayerInputComponent->BindAction(TEXT("SprintAction"), IE_Pressed, this, &AALS_BaseCharacter::SprintActionPressed);
	PlayerInputComponent->BindAction(TEXT("SprintAction"), IE_Released, this, &AALS_BaseCharacter::SprintActionReleased);
	/* p8数据驱动的步态切换 */

	/* 瞄准输入 */
	PlayerInputComponent->BindAction(TEXT("RotationMode_Velocity"), IE_Pressed, this, &AALS_BaseCharacter::VelocityDirectionActionPressed);
	PlayerInputComponent->BindAction(TEXT("RotationMode_LookingDir"), IE_Pressed, this, &AALS_BaseCharacter::LookingDirectionActionPressed);
	PlayerInputComponent->BindAction(TEXT("RotationMode_Aiming"), IE_Pressed, this, &AALS_BaseCharacter::AimActionPressed);
	PlayerInputComponent->BindAction(TEXT("RotationMode_Aiming"), IE_Released, this, &AALS_BaseCharacter::AimActionReleased);
	/*p38观察模式-输入处理*/
	PlayerInputComponent->BindAction(TEXT("AimAction"), IE_Pressed, this, &AALS_BaseCharacter::AimActionPressed);
	PlayerInputComponent->BindAction(TEXT("AimAction"), IE_Released, this, &AALS_BaseCharacter::AimActionReleased);
	PlayerInputComponent->BindAction(TEXT("CameraAction"), IE_Pressed, this, &AALS_BaseCharacter::CameraActionPressed);
	PlayerInputComponent->BindAction(TEXT("CameraAction"), IE_Released, this, &AALS_BaseCharacter::CameraActionReleased);
	/*p38观察模式-输入处理*/
	/* 瞄准输入 */
}

void AALS_BaseCharacter::MoveForward(float Value)
{
	if (Value == 0.0f)
	{
		return;
	}

	const FRotator ControlRotation = GetControlRotation();
	const FRotator YawRotation(0.0f, ControlRotation.Yaw, 0.0f);
	const FVector Direction = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

	AddMovementInput(Direction, Value);
}

void AALS_BaseCharacter::MoveRight(float Value)
{
	if (Value == 0.0f)
	{
		return;
	}

	const FRotator ControlRotation = GetControlRotation();
	const FRotator YawRotation(0.0f, ControlRotation.Yaw, 0.0f);
	const FVector Direction = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

	AddMovementInput(Direction, Value);
}

void AALS_BaseCharacter::LookUp(float Value)
{
	AddControllerPitchInput(LookUpDownRate * Value);
}

void AALS_BaseCharacter::LookRight(float Value)
{
	AddControllerYawInput(LookLeftRightRate * Value);
}

/* 瞄准输入 */
void AALS_BaseCharacter::VelocityDirectionActionPressed()
{
	// 选择“速度方向”作为非瞄准时的默认旋转模式。之后松开瞄准也会回到它。
	SetDesiredRotationMode(EALS_RotationMode::VelocityDirection);
	SetRotationMode(EALS_RotationMode::VelocityDirection);
}

void AALS_BaseCharacter::LookingDirectionActionPressed()
{
	// 选择“看向方向”作为非瞄准时的默认旋转模式。
	SetDesiredRotationMode(EALS_RotationMode::LookingDirection);
	SetRotationMode(EALS_RotationMode::LookingDirection);
}

void AALS_BaseCharacter::AimActionPressed()
{
	// 瞄准是临时覆盖模式，不改 DesiredRotationMode，松开后才能恢复原来的选择。
	SetRotationMode(EALS_RotationMode::Aiming);
}

void AALS_BaseCharacter::AimActionReleased()
{
	/*p38观察模式-输入处理*/
	// 蓝图版 Released 后按 ViewMode 分支：第三人称恢复玩家期望旋转模式，第一人称分支为空。
	if (ViewMode == EALS_ViewMode::ThirdPerson)
	{
		SetRotationMode(DesiredRotationMode);
	}
	/*p38观察模式-输入处理*/
}
/* 瞄准输入 */

/*p38观察模式-输入处理*/
void AALS_BaseCharacter::CameraActionPressed()
{
	bCameraHeldTriggered = false;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().SetTimer(
			CameraActionHoldTimer,
			this,
			&AALS_BaseCharacter::CameraHeldAction,
			CameraActionHoldTime,
			false);
	}
}

void AALS_BaseCharacter::CameraActionReleased()
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(CameraActionHoldTimer);
	}

	if (!bCameraHeldTriggered)
	{
		CameraTapAction();
	}
}

void AALS_BaseCharacter::CameraTapAction()
{
	if (ViewMode == EALS_ViewMode::FirstPerson)
	{
		// 第一人称下左右肩没有实际意义，保持原项目逻辑：只在第三人称切换肩位。
		return;
	}

	SetRightShoulder(!bRightShoulder);
}

void AALS_BaseCharacter::CameraHeldAction()
{
	bCameraHeldTriggered = true;

	SetViewMode(ViewMode == EALS_ViewMode::FirstPerson
		            ? EALS_ViewMode::ThirdPerson
		            : EALS_ViewMode::FirstPerson);
}
/*p38观察模式-输入处理*/


/* p1移动输入*/

/* p2蹲伏与跳跃*/
void AALS_BaseCharacter::JumpActionPressed()
{
	/*p35 跳跃处理*/
	if (MovementAction != EALS_MovementAction::None)
	{
		return;
	}

	if (MovementState == EALS_MovementState::None || MovementState == EALS_MovementState::Grounded)
	{
		if (Stance == EALS_Stance::Standing)
		{
			Jump();
		}
		else if (Stance == EALS_Stance::Crouching)
		{
			UnCrouch();
		}
	}
	/*p35 跳跃处理*/
}

void AALS_BaseCharacter::JumpActionReleased()
{
	StopJumping();
}

void AALS_BaseCharacter::StanceActionPressed()
{
	/*p33 主地面状态-蹲伏切换*/
	/*p34 翻滚处理*/
	if (MovementAction != EALS_MovementAction::None)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float PrevStanceInputTime = LastStanceInputTime;
	LastStanceInputTime = World->GetTimeSeconds();

	if (LastStanceInputTime - PrevStanceInputTime <= RollDoubleTapTimeout)
	{
		// 双击翻滚
		if (RollMontage && MainAnimInstance)
		{
			MainAnimInstance->Montage_Play(RollMontage, 1.15f);

			if (Stance == EALS_Stance::Standing)
			{
				SetDesiredStance(EALS_Stance::Crouching);
			}
			else if (Stance == EALS_Stance::Crouching)
			{
				SetDesiredStance(EALS_Stance::Standing);
			}
		}
		return;
	}

	if (MovementState == EALS_MovementState::Grounded)
	{
		switch (Stance)
		{
		case EALS_Stance::Standing:
			SetDesiredStance(EALS_Stance::Crouching);
			Crouch();
			break;

		case EALS_Stance::Crouching:
			SetDesiredStance(EALS_Stance::Standing);
			UnCrouch();
			break;

		default:
			break;
		}
	}
	/*p35 跳跃处理*/
	else if (MovementState == EALS_MovementState::InAir)
	{
		bBreakFall = true;
		World->GetTimerManager().SetTimer(
			BreakFallTimer,
			this,
			&AALS_BaseCharacter::ResetBreakFall,
			BreakFallInputWindow,
			false);
	}
	/*p35 跳跃处理*/
	/*p34 翻滚处理*/
	/*p33 主地面状态-蹲伏切换*/
}

void AALS_BaseCharacter::StanceActionReleased()
{
	/*p33 主地面状态-蹲伏切换*/
	// 本章蓝图版不使用 Released。
	// 函数保留为空，是为了旧输入绑定或调试时调用它也不会破坏“按一次切换”的语义。
	/*p33 主地面状态-蹲伏切换*/
}

/* p8数据驱动的步态切换 */
void AALS_BaseCharacter::WalkActionPressed()
{
	/* p20动态步态调整 */
	// 行走键只切换玩家意图，不直接改变由真实速度决定的 Gait。
	switch (DesiredGait)
	{
	case EALS_Gait::Walking:
		SetDesiredGait(EALS_Gait::Running);
		break;

	case EALS_Gait::Running:
		SetDesiredGait(EALS_Gait::Walking);
		break;

	case EALS_Gait::Sprinting:
	default:
		break;
	}
	/* p20动态步态调整 */
}

void AALS_BaseCharacter::SprintActionPressed()
{
	/* p20动态步态调整 */
	SetDesiredGait(EALS_Gait::Sprinting);
	/* p20动态步态调整 */
}

void AALS_BaseCharacter::SprintActionReleased()
{
	/* p20动态步态调整 */
	SetDesiredGait(EALS_Gait::Running);
	/* p20动态步态调整 */
}
/* p8数据驱动的步态切换 */

void AALS_BaseCharacter::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);

	SetStance(EALS_Stance::Crouching);
}

void AALS_BaseCharacter::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);

	SetStance(EALS_Stance::Standing);
}

void AALS_BaseCharacter::OnMovementModeChanged(EMovementMode PrevMovementMode, uint8 PreviousCustomMode)
{
	Super::OnMovementModeChanged(PrevMovementMode, PreviousCustomMode);

	switch (GetCharacterMovement()->MovementMode)
	{
	case MOVE_None:
	case MOVE_Walking:
	case MOVE_NavWalking:
		SetMovementState(EALS_MovementState::Grounded);
		break;

	case MOVE_Falling:
	case MOVE_Swimming:
	case MOVE_Flying:
		SetMovementState(EALS_MovementState::InAir);
		break;

	case MOVE_Custom:
	default:
		break;
	}
}

/*p35 跳跃处理*/
void AALS_BaseCharacter::OnJumped_Implementation()
{
	Super::OnJumped_Implementation();
	EventOnJumped();
}

void AALS_BaseCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);
	EventOnLanded();
}
/*p35 跳跃处理*/
/* p2蹲伏与跳跃*/

/* p6基于状态机的摄像机 */
void AALS_BaseCharacter::SetMovementState(EALS_MovementState NewMovementState)
{
	if (MovementState == NewMovementState)
	{
		return;
	}

	/*p35 跳跃处理*/
	PreviousMovementState = MovementState;
	MovementState = NewMovementState;
	OnMovementStateChanged(PreviousMovementState);
	/*p35 跳跃处理*/
}
	
/*p35 跳跃处理*/
void AALS_BaseCharacter::OnMovementStateChanged(EALS_MovementState)
{
	if (MovementState == EALS_MovementState::InAir)
	{
		if (MovementAction == EALS_MovementAction::None)
		{
			InAirRotation = GetActorRotation();

			if (Stance == EALS_Stance::Crouching)
			{
				UnCrouch();
			}
		}
	}

	if (CameraBehavior)
	{
		CameraBehavior->MovementState = MovementState;
	}
}
/*p35 跳跃处理*/

void AALS_BaseCharacter::SetStance(EALS_Stance NewStance)
{
	if (Stance == NewStance)
	{
		return;
	}

	Stance = NewStance;

	if (CameraBehavior)
	{
		CameraBehavior->Stance = Stance;
	}
}

/*p34 翻滚处理*/
void AALS_BaseCharacter::SetDesiredStance(EALS_Stance NewDesiredStance)
{
	DesiredStance = NewDesiredStance;
}

void AALS_BaseCharacter::SetMovementAction(EALS_MovementAction NewMovementAction)
{
	if (MovementAction != NewMovementAction)
	{
		const EALS_MovementAction PreviousMovementAction = MovementAction;
		MovementAction = NewMovementAction;
		OnMovementActionChanged(PreviousMovementAction);
	}
}

void AALS_BaseCharacter::OnMovementActionChanged(EALS_MovementAction PreviousMovementAction)
{
	if (MovementAction == EALS_MovementAction::Rolling)
	{
		Crouch();
	}

	if (PreviousMovementAction == EALS_MovementAction::Rolling)
	{
		if (DesiredStance == EALS_Stance::Standing)
		{
			UnCrouch();
		}
		else if (DesiredStance == EALS_Stance::Crouching)
		{
			Crouch();
		}
	}

	if (CameraBehavior)
	{
		CameraBehavior->MovementAction = MovementAction;
	}
}
/*p34 翻滚处理*/

/* p16速度方向 */
void AALS_BaseCharacter::SetRotationMode(EALS_RotationMode NewRotationMode)
{
	if (RotationMode == NewRotationMode)
	{
		return;
	}

	const EALS_RotationMode PreviousActualRotationMode = RotationMode;
	RotationMode = NewRotationMode;
	OnRotationModeChange(PreviousActualRotationMode);
}

/* 瞄准输入 */
void AALS_BaseCharacter::OnRotationModeChange(EALS_RotationMode PreviousActualRotationMode)
{
	PreviousRotationMode = PreviousActualRotationMode;

	/*p38观察模式-输入处理*/
	if (RotationMode == EALS_RotationMode::VelocityDirection 
		&& ViewMode == EALS_ViewMode::FirstPerson)
	{
		// 原项目规则：第一人称不保持速度方向模式，防止身体朝速度方向而相机又强制第一人称。
		SetViewMode(EALS_ViewMode::ThirdPerson);
	}
	/*p38观察模式-输入处理*/

	if (CameraBehavior)
	{
		CameraBehavior->SetRotationMode(RotationMode);
	}

	UpdateCharacterMovement();
}
/* 瞄准输入 */
/* p16速度方向 */

/*p38观察模式-输入处理*/
void AALS_BaseCharacter::SetViewMode(EALS_ViewMode NewViewMode)
{
	if (ViewMode == NewViewMode)
	{
		return;
	}

	const EALS_ViewMode PreviousActualViewMode = ViewMode;
	ViewMode = NewViewMode;
	OnViewModeChange(PreviousActualViewMode);
}

void AALS_BaseCharacter::OnViewModeChange(EALS_ViewMode PreviousActualViewMode)
{
	PreviousViewMode = PreviousActualViewMode;

	if (ViewMode == EALS_ViewMode::ThirdPerson)
	{
		if (RotationMode == EALS_RotationMode::VelocityDirection ||
			RotationMode == EALS_RotationMode::LookingDirection)
		{
			// 回到第三人称时，恢复玩家在非瞄准状态下真正想要的旋转模式。
			SetRotationMode(DesiredRotationMode);
		}
	}
	else if (ViewMode == EALS_ViewMode::FirstPerson &&
		RotationMode == EALS_RotationMode::VelocityDirection)
	{
		// 第一人称不兼容速度方向旋转，避免身体朝速度方向、镜头又固定到头部造成的矛盾。
		SetRotationMode(EALS_RotationMode::LookingDirection);
	}

	if (CameraBehavior)
	{
		CameraBehavior->ViewMode = ViewMode;
	}
}
/*p38观察模式-输入处理*/

/* p8数据驱动的步态切换 */
void AALS_BaseCharacter::SetGait(EALS_Gait NewGait)
{
	if (Gait == NewGait)
	{
		return;
	}

	Gait = NewGait;

	if (CameraBehavior)
	{
		CameraBehavior->Gait = Gait;
	}

	/* p20动态步态调整 */
	// Gait 是根据速度得到的实际步态。这里只通知依赖它的系统，不再反向触发步态计算。
	/* p20动态步态调整 */
}

/* p20动态步态调整 */
void AALS_BaseCharacter::SetDesiredGait(EALS_Gait NewGait)
{
	DesiredGait = NewGait;
}
/* p20动态步态调整 */

/* 瞄准输入 */
void AALS_BaseCharacter::SetDesiredRotationMode(EALS_RotationMode NewRotationMode)
{
	DesiredRotationMode = NewRotationMode;
}
/* 瞄准输入 */

/*p35 跳跃处理*/
void AALS_BaseCharacter::EventOnJumped()
{
	InAirRotation = Speed > 100.0f ? LastVelocityRotation : GetActorRotation();
	OnJumpedDelegate.Broadcast();
}

void AALS_BaseCharacter::EventOnLanded()
{
	UCharacterMovementComponent* MovementComponent = GetCharacterMovement();
	if (!MovementComponent)
	{
		return;
	}

	if (bBreakFall)
	{
		ResetBreakFall();
		OnBreakfall();
		return;
	}

	MovementComponent->BrakingFrictionFactor = bHasMovementInput ? 0.5f : 3.0f;

	GetWorldTimerManager().SetTimer(
		OnLandedFrictionResetTimer,
		this,
		&AALS_BaseCharacter::OnLandFrictionReset,
		0.5f,
		false);
}

void AALS_BaseCharacter::OnBreakfall()
{
	if (UAnimMontage* RollAnimation = GetRollAnimation())
	{
		if (MainAnimInstance)
		{
			MainAnimInstance->Montage_Play(RollAnimation, 1.35f);
		}
	}
}

void AALS_BaseCharacter::ResetBreakFall()
{
	bBreakFall = false;
	GetWorldTimerManager().ClearTimer(BreakFallTimer);
}

void AALS_BaseCharacter::OnLandFrictionReset()
{
	if (UCharacterMovementComponent* MovementComponent = GetCharacterMovement())
	{
		MovementComponent->BrakingFrictionFactor = 0.0f;
	}
}

UAnimMontage* AALS_BaseCharacter::GetRollAnimation() const
{
	return RollMontage;
}
/*p35 跳跃处理*/

void AALS_BaseCharacter::SetMovementModel()
{
	if (!MovementModel.DataTable)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s has no MovementModel DataTable."), *GetName());
		return;
	}

	const FString ContextString = GetFullName();
	const FALS_MovementStateSettings* OutRow =
		MovementModel.DataTable->FindRow<FALS_MovementStateSettings>(MovementModel.RowName, ContextString);

	if (!OutRow)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s could not find MovementModel row '%s'."),
		       *GetName(), *MovementModel.RowName.ToString());
		return;
	}

	MovementData = *OutRow;
}

/* p9移动步幅与走跑混合 */
void AALS_BaseCharacter::SetEssentialValues(float DeltaSeconds)
{
	if (FMath::IsNearlyZero(DeltaSeconds))
	{
		return;
	}

	const FVector CurrentVelocity = GetVelocity();
	Acceleration = (CurrentVelocity - PreviousVelocity) / DeltaSeconds;
	PreviousVelocity = CurrentVelocity;

	Speed = CurrentVelocity.Size2D();
	bIsMoving = Speed > 1.0f;

	MovementInput = GetCharacterMovement()->GetCurrentAcceleration();
	const float MaxAcceleration = FMath::Max(GetCharacterMovement()->GetMaxAcceleration(), UE_SMALL_NUMBER);
	MovementInputAmount = FMath::Clamp(MovementInput.Size() / MaxAcceleration, 0.0f, 1.0f);
	bHasMovementInput = MovementInputAmount > 0.0f;
	/* p9移动步幅与走跑混合 */

	/*p40瞄准偏移-数据获取*/
	PreviousAimingRotation = AimingRotation;
	AimingRotation = FMath::RInterpTo(AimingRotation, GetControlRotation(), DeltaSeconds, 30.0f);

	const float DeltaYaw = FMath::FindDeltaAngleDegrees(PreviousAimingRotation.Yaw, AimingRotation.Yaw);
	AimYawRate = FMath::Abs(DeltaYaw / DeltaSeconds);
	/*p40瞄准偏移-数据获取*/

	/* p16速度方向 */
	// 如果正在移动，缓存当前速度的方向，用于 VelocityDirection 模式下的旋转目标
	if (bIsMoving)
	{
		LastVelocityRotation = CurrentVelocity.ToOrientationRotator();
	}
	/* p16速度方向 */

	/* p14旋转处理 */
	// 如果有移动输入，缓存输入的旋转方向，某些逻辑下会用到（如 LookingDirection 模式下的移动转向）
	if (bHasMovementInput)
	{
		LastMovementInputRotation = MovementInput.ToOrientationRotator();
	}
	/* p14旋转处理 */
}
/* p9移动步幅与走跑混合 */

void AALS_BaseCharacter::UpdateCharacterMovement()
{
	/* p20动态步态调整 */
	// AllowedGait 决定物理速度上限；ActualGait 描述角色根据真实速度所处的步态。
	const EALS_Gait AllowedGait = GetAllowedGait();
	const EALS_Gait ActualGait = GetActualGait(AllowedGait);

	if (ActualGait != Gait)
	{
		SetGait(ActualGait);
	}

	UpdateDynamicMovementSettings(AllowedGait);
	/* p20动态步态调整 */
}

void AALS_BaseCharacter::UpdateDynamicMovementSettings(EALS_Gait AllowedGait)
{
	CurrentMovementSettings = GetTargetMovementSettings();

	/* p20动态步态调整 */
	// 允许步态是目标速度挡位，因此用它选择 MaxWalkSpeed，而不是使用当前实际步态。
	const float TargetMaxWalkSpeed = CurrentMovementSettings.GetSpeedForGait(AllowedGait);
	GetCharacterMovement()->MaxWalkSpeed = TargetMaxWalkSpeed;
	GetCharacterMovement()->MaxWalkSpeedCrouched = TargetMaxWalkSpeed;
	/* p20动态步态调整 */
}

/* p20动态步态调整 */
EALS_Gait AALS_BaseCharacter::GetAllowedGait() const
{
	// 站立且未瞄准时可以使用期望步态，但冲刺仍必须通过 CanSprint() 检查。
	if (Stance == EALS_Stance::Standing && RotationMode != EALS_RotationMode::Aiming)
	{
		if (DesiredGait == EALS_Gait::Sprinting)
		{
			return CanSprint() ? EALS_Gait::Sprinting : EALS_Gait::Running;
		}

		return DesiredGait;
	}

	// 蹲伏和瞄准状态都不允许冲刺，最高降为跑步。
	if (DesiredGait == EALS_Gait::Sprinting)
	{
		return EALS_Gait::Running;
	}

	return DesiredGait;
}

EALS_Gait AALS_BaseCharacter::GetActualGait(EALS_Gait AllowedGait) const
{
	const float WalkSpeed = CurrentMovementSettings.WalkSpeed;
	const float RunSpeed = CurrentMovementSettings.RunSpeed;

	// 10 cm/s 的缓冲区可以避免速度在阈值附近波动时频繁切换步态。
	if (Speed > RunSpeed + 10.0f)
	{
		// 高于跑速并不一定代表冲刺，还必须确认当前规则允许冲刺。
		return AllowedGait == EALS_Gait::Sprinting
			       ? EALS_Gait::Sprinting
			       : EALS_Gait::Running;
	}

	if (Speed >= WalkSpeed + 10.0f)
	{
		return EALS_Gait::Running;
	}

	return EALS_Gait::Walking;
}

bool AALS_BaseCharacter::CanSprint() const
{
	// 没有移动输入或正在瞄准时，不允许进入冲刺。
	if (!bHasMovementInput || RotationMode == EALS_RotationMode::Aiming)
	{
		return false;
	}

	const bool bValidInputAmount = MovementInputAmount > 0.9f;

	// 速度方向模式下角色会朝移动方向旋转，因此只检查输入是否接近满值。
	if (RotationMode == EALS_RotationMode::VelocityDirection)
	{
		return bValidInputAmount;
	}

	if (RotationMode == EALS_RotationMode::LookingDirection)
	{
		// 看向方向模式只允许朝镜头前方正负 50 度范围内冲刺。
		FRotator InputDelta = MovementInput.ToOrientationRotator() - AimingRotation;
		InputDelta.Normalize();

		return bValidInputAmount && FMath::Abs(InputDelta.Yaw) < 50.0f;
	}

	return false;
}
/* p20动态步态调整 */

FALS_MovementSettings AALS_BaseCharacter::GetTargetMovementSettings() const
{
	if (RotationMode == EALS_RotationMode::VelocityDirection)
	{
		if (Stance == EALS_Stance::Standing)
		{
			return MovementData.VelocityDirection.Standing;
		}

		if (Stance == EALS_Stance::Crouching)
		{
			return MovementData.VelocityDirection.Crouching;
		}
	}
	else if (RotationMode == EALS_RotationMode::LookingDirection)
	{
		if (Stance == EALS_Stance::Standing)
		{
			return MovementData.LookingDirection.Standing;
		}

		if (Stance == EALS_Stance::Crouching)
		{
			return MovementData.LookingDirection.Crouching;
		}
	}
	else if (RotationMode == EALS_RotationMode::Aiming)
	{
		if (Stance == EALS_Stance::Standing)
		{
			return MovementData.Aiming.Standing;
		}

		if (Stance == EALS_Stance::Crouching)
		{
			return MovementData.Aiming.Crouching;
		}
	}

	return MovementData.VelocityDirection.Standing;
}
/* p8数据驱动的步态切换 */
/* p6基于状态机的摄像机 */


/** 
 * 【相机防穿模射线】
 * 这里指定了射线从角色的当前位置 (GetActorLocation) 开始，向后发射。
 * 碰撞通道使用的是 ECC_Visibility（可见性），意味着相机遇到可见物体就会向前推挤，防止穿墙。
 */
ECollisionChannel AALS_BaseCharacter::GetThirdPersonTraceParams(FVector& TraceOrigin, float& TraceRadius)
{
	/* p17摄像机系统*/
	// ALS 的防穿墙 Trace 不从 Actor 原点发出，而是从左右肩附近的专用 Socket 发出。
	// 这样切换左右肩时，墙体检测的起点也会跟着镜头侧一起移动，贴墙时不会向错误的一侧推相机。
	const FName CameraSocketName = bRightShoulder ? NAME_TP_CameraTrace_R : NAME_TP_CameraTrace_L;
	TraceOrigin = GetMesh()->GetSocketLocation(CameraSocketName);
	TraceRadius = 15.0f;

	// 使用 ECC_Camera 可以只响应专门给相机配置的遮挡规则，避免 Visibility 通道上的交互/视线碰撞误推镜头。
	return ECC_Camera;
	/* p17摄像机系统*/
}

/** 
 * 【相机枢轴点】
 * 枢轴点是相机的“灵魂之眼”。
 * 简单实现中返回了 GetActorTransform()（通常在骨盆位置）。
 * 在完整的 ALS 源码中，这里通常会返回头部和骨盆的中间点，让镜头感觉更“稳”。
 */
FTransform AALS_BaseCharacter::GetThirdPersonPivotTarget()
{
	/* p17摄像机系统*/
	// 原版 ALS 使用 Head 与 root 的中点作为第三人称 Pivot。
	// 比 ActorLocation 更接近上半身视觉中心，跑跳和蹲伏时镜头不会贴着胶囊体底部晃。
	const FVector PivotLocation = (GetMesh()->GetSocketLocation(NAME_ALS_HeadSocket) + GetMesh()->GetSocketLocation(NAME_ALS_RootSocket)) / 2.0f;
	return FTransform(GetActorRotation(), PivotLocation, FVector::OneVector);
	/* p17摄像机系统*/
}

/** 
 * 【第一人称相机挂点】
 * 简单粗暴，直接去找骨骼网格体上名为 "FP_Camera" 的插槽。
 * 确保运行时角色使用的 Mesh 或 Skeleton 里有这个 Socket，否则 UE 会退回 Mesh 组件位置。
 */
FVector AALS_BaseCharacter::GetFirstPersonCameraTarget()
{
	/*p39第一人称-输入处理[摄像机]*/
	USkeletalMeshComponent* MeshComponent = GetMesh();
	if (!MeshComponent)
	{
		return GetActorLocation();
	}

	if (MeshComponent->DoesSocketExist(NAME_FP_Camera))
	{
		return MeshComponent->GetSocketLocation(NAME_FP_Camera);
	}

	// 如果 FP_Camera 查不到，GetSocketLocation 会退回 Mesh 组件位置；Character 的 Mesh 原点通常在脚部。
	// 因此第一人称相机出现在脚边时，优先检查运行时角色 Mesh 是否真的拥有这个 Socket。
	UE_LOG(LogTemp, Warning, TEXT("%s missing socket '%s' on mesh '%s'. Falling back to '%s'."),
	       *GetName(),
	       *NAME_FP_Camera.ToString(),
	       MeshComponent->GetSkeletalMeshAsset() ? *MeshComponent->GetSkeletalMeshAsset()->GetName() : TEXT("None"),
	       *NAME_ALS_HeadSocket.ToString());

	if (MeshComponent->DoesSocketExist(NAME_ALS_HeadSocket))
	{
		return MeshComponent->GetSocketLocation(NAME_ALS_HeadSocket);
	}

	return MeshComponent->GetComponentLocation();
	/*p39第一人称-输入处理[摄像机]*/
}

/** 
 * 【同步相机参数】
 * 每当 CameraManager 需要时，调用此函数获取最新的 FOV 和视角侧。
 * 这让你可以在角色逻辑中（比如按下冲刺键时）动态修改 ThirdPersonFOV，相机那边会自动适配。
 */
void AALS_BaseCharacter::GetCameraParameters(float& TPFOVOut, float& FPFOVOut, bool& bRightShoulderOut) const
{
	TPFOVOut = ThirdPersonFOV;
	/*p39第一人称-输入处理[摄像机]*/
	FPFOVOut = FirstPersonFOV;
	/*p39第一人称-输入处理[摄像机]*/
	bRightShoulderOut = bRightShoulder;
}

/*p38观察模式-输入处理*/
void AALS_BaseCharacter::SetRightShoulder(bool bNewRightShoulder)
{
	if (bRightShoulder == bNewRightShoulder)
	{
		return;
	}

	bRightShoulder = bNewRightShoulder;

	if (CameraBehavior)
	{
		CameraBehavior->bRightShoulder = bRightShoulder;
	}
}
/*p38观察模式-输入处理*/

/* p9移动步幅与走跑混合 */
/*p40瞄准偏移-数据获取*/
void AALS_BaseCharacter::GetEssentialValue(FVector& Velocity, FVector& OutAcceleration, FVector& OutMovementInput,
                                           bool& bOutIsMoving, bool& bOutHasMovementInput, float& OutSpeed,
                                           float& OutMovementInputAmount, FRotator& OutAimingRotation,
                                           float& OutAimYawRate) const
{
	Velocity = GetVelocity();
	OutAcceleration = Acceleration;
	OutMovementInput = MovementInput;
	bOutIsMoving = bIsMoving;
	bOutHasMovementInput = bHasMovementInput;
	OutSpeed = Speed;
	OutMovementInputAmount = MovementInputAmount;
	OutAimingRotation = AimingRotation;
	OutAimYawRate = AimYawRate;
}
/*p40瞄准偏移-数据获取*/

/* p16速度方向 */
void AALS_BaseCharacter::GetCurrentStates(EALS_MovementState& OutMovementState, EALS_Stance& OutStance,
	EALS_Gait& OutGait, EALS_RotationMode& OutRotationMode) const
{
	OutMovementState = MovementState;
	OutStance = Stance;
	OutGait = Gait;
	OutRotationMode = RotationMode;
}
/* p16速度方向 */
/* p9移动步幅与走跑混合 */

/* p14旋转处理 */
void AALS_BaseCharacter::UpdateGroundedRotation(float DeltaSeconds)
{
	// 如果正在执行特殊动作（如翻滚），则跳过常规旋转逻辑，因为 RootMotion 会接管旋转
	if (MovementAction != EALS_MovementAction::None)
	{
		return;
	}

	// 计算是否允许更新移动中的旋转。通常需要有移动输入或速度足够快。
	const bool bCanUpdateMovingRot = ((bIsMoving && bHasMovementInput) || Speed > 150.0f) && !HasAnyRootMotion();

	if (bCanUpdateMovingRot)
	{
		// 核心：计算当前地面旋转速率（基于速度和步态映射）
		const float GroundedRotationRate = CalculateGroundedRotationRate();

		if (RotationMode == EALS_RotationMode::VelocityDirection)
		{
			/* p16速度方向 */
			// 1. 速度方向模式：角色身体始终朝向位移速度方向。
			SmoothCharacterRotation({0.0f, LastVelocityRotation.Yaw, 0.0f}, 700.0f, GroundedRotationRate,
			                        DeltaSeconds);
			/* p16速度方向 */
		}
		else if (RotationMode == EALS_RotationMode::LookingDirection)
		{
			// 2. 看向方向模式：
			// 走跑时朝向镜头方向加动画曲线偏移；冲刺时朝向速度方向，保持 ALS 冲刺不侧跑的规则。
			const float TargetYaw = (Gait == EALS_Gait::Sprinting)
				                        ? LastVelocityRotation.Yaw
				                        : AimingRotation.Yaw + GetAnimCurveValue(NAME_YawOffset);
			SmoothCharacterRotation({0.0f, TargetYaw, 0.0f}, 500.0f, GroundedRotationRate, DeltaSeconds);
		}
		else if (RotationMode == EALS_RotationMode::Aiming)
		{
			// 3. 瞄准模式：必须严格且快速地对准镜头方向
			SmoothCharacterRotation({0.0f, AimingRotation.Yaw, 0.0f}, 1000.0f, 20.0f, DeltaSeconds);
		}
	}
	else
	{
		/*P27 原地旋转根旋转*/
		// 静止时的旋转逻辑分两层：
		// 1. LimitRotation 负责限制身体和镜头/瞄准方向的最大偏差，防止角色被相机甩开太远；
		// 2. RotationAmount 曲线负责在播放 Rotate L/R 动画时，驱动 Actor 真实旋转。
		//
		// 原版 ALS 只在第三人称瞄准或第一人称下执行 LimitRotation。
		// LookingDirection 的大角度静止转身由后续 Turn In Place 系统处理，不在这里强行限制。
		/*p38观察模式-输入处理*/
		if ((ViewMode == EALS_ViewMode::ThirdPerson && RotationMode == EALS_RotationMode::Aiming) ||
			ViewMode == EALS_ViewMode::FirstPerson)
		{
			LimitRotation(-100.0f, 100.0f, 20.0f, DeltaSeconds);
		}
		/*p38观察模式-输入处理*/

		// 原地旋转状态机播放 Rotate Left 90 / Rotate Right 90 时，动画会输出 RotationAmount 曲线。
		// 右转曲线通常为正，左转曲线通常为负；判断有效性要用 Abs，但实际旋转必须保留原始正负号。
		const float RotationAmount = GetAnimCurveValue(NAME_RotationAmount);

		if (FMath::Abs(RotationAmount) > 0.001f)
		{
			// 曲线按 30fps 动画帧率设计。DeltaSeconds / (1 / 30) 等价于 DeltaSeconds * 30，
			// 用它把当前帧的曲线值换算成本帧应当施加到 Actor 上的 yaw 旋转量。
			const float DeltaYaw = RotationAmount * (DeltaSeconds / (1.0f / 30.0f));

			if (GetLocalRole() == ROLE_AutonomousProxy)
			{
				// 本地自主代理直接累计到 TargetRotation 并设置 ActorRotation。
				// 这样本机看到的转身会紧贴动画曲线，减少网络平滑带来的延迟感。
				TargetRotation.Yaw = FRotator::NormalizeAxis(TargetRotation.Yaw + DeltaYaw);
				SetActorRotation(TargetRotation);
			}
			else
			{
				// 非本地代理直接叠加世界旋转，保持和原项目的代理处理方式一致。
				AddActorWorldRotation({0.0f, DeltaYaw, 0.0f});
			}

			// 动画曲线已经真实改变了 Actor 朝向，必须同步内部平滑目标。
			// 否则后续 SmoothCharacterRotation 可能会把角色拉回旧的 TargetRotation。
			TargetRotation = GetActorRotation();
		}
		/*P27 原地旋转根旋转*/
	}
}

void AALS_BaseCharacter::UpdateInAirRotation(float DeltaSeconds)
{
	/*p35 跳跃处理*/
	if (RotationMode == EALS_RotationMode::VelocityDirection || RotationMode == EALS_RotationMode::LookingDirection)
	{
		// 起跳时已经把 InAirRotation 固定到速度方向或角色当前方向，空中普通模式只追这个目标。
		SmoothCharacterRotation({0.0f, InAirRotation.Yaw, 0.0f}, 0.0f, 5.0f, DeltaSeconds);
	}
	else if (RotationMode == EALS_RotationMode::Aiming)
	{
		// 空中瞄准：始终面向镜头方向
		SmoothCharacterRotation({0.0f, AimingRotation.Yaw, 0.0f}, 0.0f, 15.0f, DeltaSeconds);
		InAirRotation = GetActorRotation();
	}
	/*p35 跳跃处理*/
}
/* p14旋转处理 */
void AALS_BaseCharacter::SmoothCharacterRotation(FRotator Target, float TargetInterpSpeed, float ActorInterpSpeed,
                                                 float DeltaSeconds)
{
	// 使用 RInterpTo 节点进行平滑插值。
	// ALS 原版是两层插值：先让内部目标 TargetRotation 追目标，再让 Actor 追 TargetRotation。
	TargetInterpSpeed = FMath::Clamp(TargetInterpSpeed, 0.0f, 1000.0f);
	ActorInterpSpeed = FMath::Clamp(ActorInterpSpeed, 0.0f, 1000.0f);

	TargetRotation = FMath::RInterpConstantTo(TargetRotation, Target, DeltaSeconds, TargetInterpSpeed);
	SetActorRotation(FMath::RInterpTo(GetActorRotation(), TargetRotation, DeltaSeconds, ActorInterpSpeed));
}
/* p14旋转处理 */
/* p14旋转处理 */
float AALS_BaseCharacter::CalculateGroundedRotationRate() const
{
	// 旋转速率计算：利用配置好的旋转速率曲线。
	// ALS 用映射速度 0~3 采样曲线，再根据镜头转动速度提高响应。
	if (CurrentMovementSettings.RotationRateCurve)
	{
		const float CurveValue = CurrentMovementSettings.RotationRateCurve->GetFloatValue(GetMappedSpeed());
		const float AimYawRateMultiplier =
			FMath::GetMappedRangeValueClamped<float, float>({0.0f, 300.0f}, {1.0f, 3.0f}, AimYawRate);
		return CurveValue * AimYawRateMultiplier;
	}
	return 20.0f;
}
/* p14旋转处理 */

void AALS_BaseCharacter::LimitRotation(float AimYawMin, float AimYawMax, float InterpSpeed, float DeltaSeconds)
{
	/*P27 原地旋转根旋转*/
	// 用于在静止瞄准时，限制角色身体转动范围（防止脖子扭断）。
	// DeltaYaw = AimingRotation.Yaw - ActorRotation.Yaw，
	// 表示镜头/瞄准方向相对角色身体朝向的左右偏差。
	FRotator Delta = AimingRotation - GetActorRotation();
	Delta.Normalize();

	if (Delta.Yaw < AimYawMin || Delta.Yaw > AimYawMax)
	{
		// 超出范围时，不是让角色直接面向镜头，而是把身体拉回到允许边界。
		// 例如 AimYawMin=-100、AimYawMax=100：
		// 镜头在角色右侧超过 100 度时，目标是 AimingYaw - 100；
		// 镜头在角色左侧超过 100 度时，目标是 AimingYaw + 100。
		const float TargetYaw = AimingRotation.Yaw + (Delta.Yaw > 0.0f ? AimYawMin : AimYawMax);
		SmoothCharacterRotation({0.0f, TargetYaw, 0.0f}, 0.0f, InterpSpeed, DeltaSeconds);
	}
	/*P27 原地旋转根旋转*/
}

float AALS_BaseCharacter::GetMappedSpeed() const
{
	const float WalkSpeed = FMath::Max(CurrentMovementSettings.WalkSpeed, UE_SMALL_NUMBER);
	const float RunSpeed = FMath::Max(CurrentMovementSettings.RunSpeed, WalkSpeed + UE_SMALL_NUMBER);
	const float SprintSpeed = FMath::Max(CurrentMovementSettings.SprintSpeed, RunSpeed + UE_SMALL_NUMBER);

	if (Speed > RunSpeed)
	{
		return FMath::GetMappedRangeValueClamped<float, float>({RunSpeed, SprintSpeed}, {2.0f, 3.0f}, Speed);
	}

	if (Speed > WalkSpeed)
	{
		return FMath::GetMappedRangeValueClamped<float, float>({WalkSpeed, RunSpeed}, {1.0f, 2.0f}, Speed);
	}

	return FMath::GetMappedRangeValueClamped<float, float>({0.0f, WalkSpeed}, {0.0f, 1.0f}, Speed);
}
/* p14旋转处理 */

/* p15旋转偏移 */
float AALS_BaseCharacter::GetAnimCurveValue(FName CurveName) const
{
	if (MainAnimInstance)
	{
		return MainAnimInstance->GetCurveValue(CurveName);
	}

	return 0.0f;
}
/* p15旋转偏移 */
