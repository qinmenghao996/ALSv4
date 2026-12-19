// Copyright:       Copyright (C) 2022 Doğa Can Yanıkoğlu
// Source Code:     https://github.com/dyanikoglu/ALS-Community


#include "Character/ALSPlayerCameraManager.h"

#include "Engine/World.h"
#include "Components/SkeletalMeshComponent.h"
#include "Character/ALSBaseCharacter.h"
#include "Character/ALSPlayerController.h"
#include "Character/Animation/ALSPlayerCameraBehavior.h"
#include "Components/ALSDebugComponent.h"

#include "Kismet/KismetMathLibrary.h"
#include "ALSFirstPersonView.h"


const FName NAME_CameraBehavior(TEXT("CameraBehavior"));
const FName NAME_CameraOffset_X(TEXT("CameraOffset_X"));
const FName NAME_CameraOffset_Y(TEXT("CameraOffset_Y"));
const FName NAME_CameraOffset_Z(TEXT("CameraOffset_Z"));
const FName NAME_Override_Debug(TEXT("Override_Debug"));
const FName NAME_PivotLagSpeed_X(TEXT("PivotLagSpeed_X"));
const FName NAME_PivotLagSpeed_Y(TEXT("PivotLagSpeed_Y"));
const FName NAME_PivotLagSpeed_Z(TEXT("PivotLagSpeed_Z"));
const FName NAME_PivotOffset_X(TEXT("PivotOffset_X"));
const FName NAME_PivotOffset_Y(TEXT("PivotOffset_Y"));
const FName NAME_PivotOffset_Z(TEXT("PivotOffset_Z"));
const FName NAME_RotationLagSpeed(TEXT("RotationLagSpeed"));
const FName NAME_Weight_FirstPerson(TEXT("Weight_FirstPerson"));


AALSPlayerCameraManager::AALSPlayerCameraManager()
{
	CameraBehavior = CreateDefaultSubobject<USkeletalMeshComponent>(NAME_CameraBehavior);
	CameraBehavior->SetupAttachment(GetRootComponent());
	CameraBehavior->bHiddenInGame = true;
}

void AALSPlayerCameraManager::OnPossess(AALSBaseCharacter* NewCharacter)
{
	// 【建立连接 (Binding)】
	// 当玩家控制器附身到一个新的 ALS 角色时调用此函数。
	check(NewCharacter);
	ControlledCharacter = NewCharacter;

	// 获取我们隐藏在相机管理器里的“相机行为动画蓝图 (AnimBP_CameraBehavior)”
	UALSPlayerCameraBehavior* CastedBehv = Cast<UALSPlayerCameraBehavior>(CameraBehavior->GetAnimInstance());
	if (CastedBehv)
	{
		// 互相注册：让角色知道相机的存在，并把角色当前的基础状态同步给相机动画蓝图。
		// 这样相机里的状态机才能知道：现在是在跑、在跳、还是在蹲，从而输出正确的曲线值。
		NewCharacter->SetCameraBehavior(CastedBehv);
		CastedBehv->MovementState = NewCharacter->GetMovementState();
		CastedBehv->MovementAction = NewCharacter->GetMovementAction();
		CastedBehv->bRightShoulder = NewCharacter->IsRightShoulder();
		CastedBehv->Gait = NewCharacter->GetGait();
		CastedBehv->SetRotationMode(NewCharacter->GetRotationMode());
		CastedBehv->Stance = NewCharacter->GetStance();
		CastedBehv->ViewMode = NewCharacter->GetViewMode();
	}

	// 初始化相机的起始位置，防止瞬间的镜头跳变 (Pop)
	const FVector& TPSLoc = ControlledCharacter->GetThirdPersonPivotTarget().GetLocation();
	SetActorLocation(TPSLoc);
	SmoothedPivotTarget.SetLocation(TPSLoc);

	ALSDebugComponent = ControlledCharacter->FindComponentByClass<UALSDebugComponent>();
}

float AALSPlayerCameraManager::GetCameraBehaviorParam(FName CurveName) const
{
	// 【核心读取器 (Data Fetcher)】
	// 这是 3C 架构解耦的灵魂函数。
	// C++ 并不自己算相机的偏移和 FOV，而是去“读”动画蓝图跑出来的曲线值。
	UAnimInstance* Inst = CameraBehavior->GetAnimInstance();
	if (Inst)
	{
		return Inst->GetCurveValue(CurveName);
	}
	return 0.0f;
}

void AALSPlayerCameraManager::UpdateViewTargetInternal(FTViewTarget& OutVT, float DeltaTime)
{
	// 【接管引擎相机心跳 (Override Engine Camera Loop)】
	// 虚幻引擎默认会调用角色的 CalcCamera 来计算视角。
	// 这里我们进行了拦截。

	// 每次先清除上一帧的第一人称投影覆盖。负数近裁剪距离表示沿用引擎默认值。
	OutVT.POV.bUseFirstPersonParameters = false;
	OutVT.POV.PerspectiveNearClipPlane = -1.f;
	// 观察目标切换时释放上一角色的临时网格及隐藏记录。
	if (FirstPersonView && OutVT.Target != ControlledCharacter)
	{
		FirstPersonView.Reset();
	}
	if (OutVT.Target)
	{
		FVector OutLocation;
		FRotator OutRotation;
		float OutFOV;

		// 检查我们要观察的目标是不是 ALS 角色
		if (OutVT.Target->IsA<AALSBaseCharacter>())
		{
			// 调用我们自己写的“基于动画曲线的定制相机行为”
			if (CustomCameraBehavior(DeltaTime, OutLocation, OutRotation, OutFOV))
			{
				// 如果计算成功，直接覆写最终相机的 POV (视角数据)
				OutVT.POV.Location = OutLocation;
				OutVT.POV.Rotation = OutRotation;
				OutVT.POV.FOV = OutFOV;
				// 此处已得到 ALS 混合后的世界视点。保留原有 CameraBehavior 曲线与碰撞处理，
				// 再按第一人称权重和调试视角覆盖量决定是否创建本地显示副本。
				AALSCharacter* Character = Cast<AALSCharacter>(ControlledCharacter);
				const float Weight = GetCameraBehaviorParam(NAME_Weight_FirstPerson)
					* (1.f - GetCameraBehaviorParam(NAME_Override_Debug));
				if (Character && OutVT.Target == Character && Character->IsLocallyControlled()
					&& FALSFirstPersonView::ShouldUse(*Character, Weight))
				{
					// 只在首次进入或角色改变时创建。持续复用实例，才能保留抬枪计时和手指姿势。
					if (!FirstPersonView || FirstPersonView->Character != Character)
					{
						FirstPersonView = MakeShared<FALSFirstPersonView>(*Character);
					}
					// 按引用修改本帧 POV，同时更新显示枪械与双臂。实际角色的握枪挂点保持原样。
					FirstPersonView->Update(OutVT.POV, Weight, DeltaTime);
				}
				else
				{
					// 低于阈值、关闭开关或换到不支持的道具时，析构函数恢复原身体与武器。
					FirstPersonView.Reset();
				}
			}
			else
			{
				// 容错处理：退回给引擎原生逻辑
				OutVT.Target->CalcCamera(DeltaTime, OutVT.POV);
			}
		}
		else

		{
			OutVT.Target->CalcCamera(DeltaTime, OutVT.POV);
		}
	}
}

// 计算轴独立滞后 (Axis Independent Lag)
// 这是一个高级技巧：在相机的本地空间内分别对 X, Y, Z 进行不同速度的平滑插值。
// 这样可以实现“左右跟随快，上下跟随慢”的效果，增强相机的稳定感。
FVector AALSPlayerCameraManager::CalculateAxisIndependentLag(FVector CurrentLocation, FVector TargetLocation,
                                                             FRotator CameraRotation, FVector LagSpeeds,
                                                             float DeltaTime)
{
	CameraRotation.Roll = 0.0f;
	CameraRotation.Pitch = 0.0f;
	// 1. 将位置转换到相对于相机旋转的局部空间
	const FVector UnrotatedCurLoc = CameraRotation.UnrotateVector(CurrentLocation);
	const FVector UnrotatedTargetLoc = CameraRotation.UnrotateVector(TargetLocation);

	// 2. 分别对 X, Y, Z 应用不同的插值速度 (LagSpeeds)
	const FVector ResultVector(
		FMath::FInterpTo(UnrotatedCurLoc.X, UnrotatedTargetLoc.X, DeltaTime, LagSpeeds.X),
		FMath::FInterpTo(UnrotatedCurLoc.Y, UnrotatedTargetLoc.Y, DeltaTime, LagSpeeds.Y),
		FMath::FInterpTo(UnrotatedCurLoc.Z, UnrotatedTargetLoc.Z, DeltaTime, LagSpeeds.Z));

	// 3. 将结果转回世界空间
	return CameraRotation.RotateVector(ResultVector);
}

// ALS 核心逻辑：自定义相机行为
// ALS 不使用 SpringArm，而是通过一个隐藏的骨骼网格体 (CameraBehavior) 的动画曲线来驱动相机。
bool AALSPlayerCameraManager::CustomCameraBehavior(float DeltaTime, FVector& Location, FRotator& Rotation, float& FOV)
{
	if (!ControlledCharacter)
	{
		return false;
	}

	// 【步骤 1：获取基础参数】
	// 从角色身上获取第三人称和第一人称的瞄准目标点，以及当前视野 (FOV)。
	const FTransform& PivotTarget = ControlledCharacter->GetThirdPersonPivotTarget();
	const FVector& FPTarget = ControlledCharacter->GetFirstPersonCameraTarget();
	float TPFOV = 90.0f;
	float FPFOV = 90.0f;
	bool bRightShoulder = false;
	ControlledCharacter->GetCameraParameters(TPFOV, FPFOV, bRightShoulder);

	// 【步骤 2：计算目标旋转】
	// 获取玩家控制器的旋转，并根据“旋转滞后速度 (RotationLagSpeed)”曲线进行平滑处理。
	// 这让相机旋转时有一种丝滑的重量感。
	const FRotator& InterpResult = FMath::RInterpTo(GetCameraRotation(),
	                                                GetOwningPlayerController()->GetControlRotation(), DeltaTime,
	                                                GetCameraBehaviorParam(NAME_RotationLagSpeed));

	TargetCameraRotation = UKismetMathLibrary::RLerp(InterpResult, DebugViewRotation,
	                                                 GetCameraBehaviorParam(TEXT("Override_Debug")), true);

	// 【步骤 3：计算平滑枢轴目标 (Smoothed Pivot Target)】
	// 使用轴独立滞后函数计算目标点。
	// 这是为了防止相机在快速跑动或跳跃时产生剧烈的抖动。
	const FVector LagSpd(GetCameraBehaviorParam(NAME_PivotLagSpeed_X),
	                     GetCameraBehaviorParam(NAME_PivotLagSpeed_Y),
	                     GetCameraBehaviorParam(NAME_PivotLagSpeed_Z));

	const FVector& AxisIndpLag = CalculateAxisIndependentLag(SmoothedPivotTarget.GetLocation(),
	                                                         PivotTarget.GetLocation(), TargetCameraRotation, LagSpd,
	                                                         DeltaTime);

	SmoothedPivotTarget.SetRotation(PivotTarget.GetRotation());
	SmoothedPivotTarget.SetLocation(AxisIndpLag);
	SmoothedPivotTarget.SetScale3D(FVector::OneVector);

	// Step 4: Calculate Pivot Location (BlueSphere). Get the Smoothed
	// Pivot Target and apply local offsets for further camera control.
	PivotLocation =
		SmoothedPivotTarget.GetLocation() +
		UKismetMathLibrary::GetForwardVector(SmoothedPivotTarget.Rotator()) * GetCameraBehaviorParam(
			NAME_PivotOffset_X) +
		UKismetMathLibrary::GetRightVector(SmoothedPivotTarget.Rotator()) * GetCameraBehaviorParam(
			NAME_PivotOffset_Y) +
		UKismetMathLibrary::GetUpVector(SmoothedPivotTarget.Rotator()) * GetCameraBehaviorParam(
			NAME_PivotOffset_Z);

	// Step 5: Calculate Target Camera Location. Get the Pivot location and apply camera relative offsets.
	TargetCameraLocation = UKismetMathLibrary::VLerp(
		PivotLocation +
		UKismetMathLibrary::GetForwardVector(TargetCameraRotation) * GetCameraBehaviorParam(
			NAME_CameraOffset_X) +
		UKismetMathLibrary::GetRightVector(TargetCameraRotation) * GetCameraBehaviorParam(NAME_CameraOffset_Y)
		+
		UKismetMathLibrary::GetUpVector(TargetCameraRotation) * GetCameraBehaviorParam(NAME_CameraOffset_Z),
		PivotTarget.GetLocation() + DebugViewOffset,
		GetCameraBehaviorParam(NAME_Override_Debug));

	// Step 6: Trace for an object between the camera and character to apply a corrective offset.
	// Trace origins are set within the Character BP via the Camera Interface.
	// Functions like the normal spring arm, but can allow for different trace origins regardless of the pivot
	FVector TraceOrigin;
	float TraceRadius;
	ECollisionChannel TraceChannel = ControlledCharacter->GetThirdPersonTraceParams(TraceOrigin, TraceRadius);

	UWorld* World = GetWorld();
	check(World);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);
	Params.AddIgnoredActor(ControlledCharacter);

	FHitResult HitResult;
	const FCollisionShape SphereCollisionShape = FCollisionShape::MakeSphere(TraceRadius);
	const bool bHit = World->SweepSingleByChannel(HitResult, TraceOrigin, TargetCameraLocation, FQuat::Identity,
	                                              TraceChannel, SphereCollisionShape, Params);

	if (ALSDebugComponent && ALSDebugComponent->GetShowTraces())
	{
		UALSDebugComponent::DrawDebugSphereTraceSingle(World,
		                                               TraceOrigin,
		                                               TargetCameraLocation,
		                                               SphereCollisionShape,
		                                               EDrawDebugTrace::Type::ForOneFrame,
		                                               bHit,
		                                               HitResult,
		                                               FLinearColor::Red,
		                                               FLinearColor::Green,
		                                               5.0f);
	}

	if (HitResult.IsValidBlockingHit())
	{
		TargetCameraLocation += HitResult.Location - HitResult.TraceEnd;
	}

	// Step 8: Lerp First Person Override and return target camera parameters.
	FTransform TargetCameraTransform(TargetCameraRotation, TargetCameraLocation, FVector::OneVector);
	FTransform FPTargetCameraTransform(TargetCameraRotation, FPTarget, FVector::OneVector);

	const FTransform& MixedTransform = UKismetMathLibrary::TLerp(TargetCameraTransform, FPTargetCameraTransform,
	                                                             GetCameraBehaviorParam(
		                                                             NAME_Weight_FirstPerson));

	const FTransform& TargetTransform = UKismetMathLibrary::TLerp(MixedTransform,
	                                                              FTransform(DebugViewRotation, TargetCameraLocation,
	                                                                         FVector::OneVector),
	                                                              GetCameraBehaviorParam(
		                                                              NAME_Override_Debug));

	Location = TargetTransform.GetLocation();
	Rotation = TargetTransform.Rotator();
	FOV = FMath::Lerp(TPFOV, FPFOV, GetCameraBehaviorParam(NAME_Weight_FirstPerson));

	return true;
}

void AALSPlayerCameraManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 在父类结束相机生命周期前，先还原源网格动画刷新策略并移除本实例的隐藏项。
	FirstPersonView.Reset();
	Super::EndPlay(EndPlayReason);
}
