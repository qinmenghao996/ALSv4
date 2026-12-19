// Fill out your copyright notice in the Description page of Project Settings.


#include "Character/ALS_PlayerCameraManager.h"

#include "Animation/ALS_PlayerCameraBehavior.h"
#include "Kismet/KismetMathLibrary.h"


AALS_PlayerCameraManager::AALS_PlayerCameraManager()
{
	// 【组件初始化】
	// 创建一个骨骼网格体组件。这个组件不会在游戏画面中渲染出任何模型。
	CameraBehavior = CreateDefaultSubobject<USkeletalMeshComponent>(NAME_CameraBehavior);
	
	// 将其附加到相机的根组件上。
	CameraBehavior->SetupAttachment(GetRootComponent());
	
	// 【关键设置】：在游戏中隐藏它。
	// 虽然它隐藏了，但只要它被加载并分配了 AnimInstance (动画实例)，
	// 它的动画图表 (AnimGraph) 依然会在后台每一帧 Tick (运行)。
	// 这样我们就可以白嫖动画系统的“曲线混合”和“状态机”功能来算数字了。
	CameraBehavior->bHiddenInGame = true;
}

void AALS_PlayerCameraManager::OnPossess(AALS_BaseCharacter* NewCharacter)
{
	// 【建立连接 (Binding)】
	// 当玩家控制器附身到一个新的 ALS 角色时调用此函数。
	check(NewCharacter);
	ControlledCharacter = NewCharacter;
	
	// 获取我们隐藏在相机管理器里的“相机行为动画蓝图 (AnimBP_CameraBehavior)”
	UALS_PlayerCameraBehavior* CastedBehv = Cast<UALS_PlayerCameraBehavior>(CameraBehavior->GetAnimInstance());
	if (CastedBehv)
	{
		// 互相注册：让角色知道相机的存在，并把角色当前的基础状态同步给相机动画蓝图。
		// 这样相机里的状态机才能知道：现在是在跑、在跳、还是在蹲，从而输出正确的曲线值。
		NewCharacter->SetCameraBehavior(CastedBehv);
		/* p6基于状态机的摄像机 */
		CastedBehv->ControlledCharacter = NewCharacter;
		/* p6基于状态机的摄像机 */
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

	// ALS_DebugComponent = ControlledCharacter->FindComponentByClass<UALS_DebugComponent>();
}

void AALS_PlayerCameraManager::UpdateViewTargetInternal(FTViewTarget& OutVT, float DeltaTime)
{
	// 【接管引擎相机心跳 (Override Engine Camera Loop)】
	// 虚幻引擎默认会调用角色的 CalcCamera 来计算视角。
	// 这里我们进行了拦截。

	if (OutVT.Target)
	{
		FVector OutLocation;
		FRotator OutRotation;
		float OutFOV;

		// 检查我们要观察的目标是不是 ALS 角色
		if (OutVT.Target->IsA<AALS_BaseCharacter>())
		{
			// 调用我们自己写的“基于动画曲线的定制相机行为”
			if (CustomCameraBehavior(DeltaTime, OutLocation, OutRotation, OutFOV))
			{
				// 如果计算成功，直接覆写最终相机的 POV (视角数据)
				OutVT.POV.Location = OutLocation;
				OutVT.POV.Rotation = OutRotation;
				OutVT.POV.FOV = OutFOV;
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

/* p17摄像机系统*/
// 计算轴独立滞后 (Axis Independent Lag)
// 这是一个高级技巧：在相机的本地空间内分别对 X, Y, Z 进行不同速度的平滑插值。
// 这样可以实现“左右跟随快，上下跟随慢”的效果，增强相机的稳定感。
FVector AALS_PlayerCameraManager::CalculateAxisIndependentLag(FVector CurrentLocation, FVector TargetLocation,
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
/* p17摄像机系统*/

/* p17摄像机系统*/
bool AALS_PlayerCameraManager::CustomCameraBehavior(float DeltaTime, FVector& Location, FRotator& Rotation, float& FOV)
{
	if (!ControlledCharacter)
	{
		return false;
	}

	// --- 步骤 1：数据采集 (Data Collection) ---
	// 从角色(Character)身上获取必要的原始坐标。
	// PivotTarget: 角色的根部/盆骨位置，作为相机旋转的“原点”。
	// FPTarget: 角色的头部/眼睛位置，用于第一人称视角。
	const FTransform& PivotTarget = ControlledCharacter->GetThirdPersonPivotTarget();
	/*p39第一人称-输入处理[摄像机]*/
	const FVector FPTarget = ControlledCharacter->GetFirstPersonCameraTarget();
	/*p39第一人称-输入处理[摄像机]*/
	float TPFOV = 90.0f;
	float FPFOV = 90.0f;
	bool bRightShoulder = false;
	ControlledCharacter->GetCameraParameters(TPFOV, FPFOV, bRightShoulder);

	// --- 步骤 2：视角平滑 (Rotation Lag) ---
	// 将“当前的相机旋转”平滑插值到“玩家控制器的旋转”。
	// 这一步产生的 TargetCameraRotation 是后续所有偏移计算的参考系基准。
	const FRotator& InterpResult = FMath::RInterpTo(GetCameraRotation(),
													GetOwningPlayerController()->GetControlRotation(), DeltaTime,
													GetCameraBehaviorParam(NAME_RotationLagSpeed));

	TargetCameraRotation = UKismetMathLibrary::RLerp(InterpResult, DebugViewRotation,
													 GetCameraBehaviorParam(NAME_Override_Debug), true);

	// --- 步骤 3：位置平滑 (Axis Independent Lag) ---
	// 使用“轴独立滞后”函数。它在相机局部空间（屏幕前后/屏幕左右）分别进行平滑。
	// SmoothedPivotTarget 代表了一个平滑跟随角色的“虚拟支点”。
	const FVector LagSpd(GetCameraBehaviorParam(NAME_PivotLagSpeed_X),
						 GetCameraBehaviorParam(NAME_PivotLagSpeed_Y),
						 GetCameraBehaviorParam(NAME_PivotLagSpeed_Z));

	const FVector& AxisIndpLag = CalculateAxisIndependentLag(SmoothedPivotTarget.GetLocation(),
															 PivotTarget.GetLocation(), TargetCameraRotation, LagSpd,
															 DeltaTime);

	SmoothedPivotTarget.SetRotation(PivotTarget.GetRotation());
	SmoothedPivotTarget.SetLocation(AxisIndpLag);
	SmoothedPivotTarget.SetScale3D(FVector::OneVector);

	// --- Sequence 3：计算实际枢轴位置 (Pivot Location) ---
	// 逻辑：以“身体朝向”为参考系，从 SmoothedPivotTarget 出发进行偏移。
	// 目的：确定“自拍杆”底座挂在身体的哪个部位（比如挂在右肩膀）。
	// 关键：因为它参考 SmoothedPivotTarget.Rotator()，所以这个点会始终跟随角色的朝向旋转。
	PivotLocation =
		SmoothedPivotTarget.GetLocation() +
		UKismetMathLibrary::GetForwardVector(SmoothedPivotTarget.Rotator()) * GetCameraBehaviorParam(
			NAME_PivotOffset_X) +
		UKismetMathLibrary::GetRightVector(SmoothedPivotTarget.Rotator()) * GetCameraBehaviorParam(
			NAME_PivotOffset_Y) +
		UKismetMathLibrary::GetUpVector(SmoothedPivotTarget.Rotator()) * GetCameraBehaviorParam(
			NAME_PivotOffset_Z);

	// --- Sequence 4：计算目标相机位置 (Target Camera Location) ---
	// 逻辑：以刚才算出的肩膀支点(PivotLocation)为原点，以“相机旋转(TargetCameraRotation)”为参考系。
	// 目的：实现绕人旋转。
	// 关键：ForwardVector(TargetCameraRotation) * CameraOffset_X (通常为负数) 就像一根向后伸长的自拍杆，
	// 使得相机位置能随着鼠标的旋转，绕着肩膀支点做圆周运动。
	TargetCameraLocation = UKismetMathLibrary::VLerp(
		PivotLocation +
		UKismetMathLibrary::GetForwardVector(TargetCameraRotation) * GetCameraBehaviorParam(
			NAME_CameraOffset_X) +
		UKismetMathLibrary::GetRightVector(TargetCameraRotation) * GetCameraBehaviorParam(NAME_CameraOffset_Y)
		+
		UKismetMathLibrary::GetUpVector(TargetCameraRotation) * GetCameraBehaviorParam(NAME_CameraOffset_Z),
		PivotTarget.GetLocation() + DebugViewOffset,
		GetCameraBehaviorParam(NAME_Override_Debug));

	// --- Sequence 5-7：碰撞检测 (Camera Trace) ---
	// 逻辑：从角色的 TraceOrigin 出发，向 TargetCameraLocation 扫过一个球体。
	// 目的：检查相机和角色之间是否有墙壁。如果有，将相机位置向前方“推回去”，防止穿模。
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

	if (HitResult.IsValidBlockingHit())
	{
		// 如果撞墙了，补偿掉“未扫过”的距离，让相机贴在墙面。
		TargetCameraLocation += HitResult.Location - HitResult.TraceEnd;
	}

	// --- Sequence 8：最终混合 (Final Mix) ---
	// 将算出来的“第三人称变换”与“第一人称变换”进行混合。
	// Weight_FirstPerson 曲线控制了当前是第一人称还是第三人称。
	/*p39第一人称-输入处理[摄像机]*/
	const float WeightFirstPerson = GetCameraBehaviorParam(NAME_Weight_FirstPerson);
	FTransform TargetCameraTransform(TargetCameraRotation, TargetCameraLocation, FVector::OneVector);
	FTransform FPTargetCameraTransform(TargetCameraRotation, FPTarget, FVector::OneVector);

	const FTransform& MixedTransform = UKismetMathLibrary::TLerp(TargetCameraTransform, FPTargetCameraTransform,
																 WeightFirstPerson);
	/*p39第一人称-输入处理[摄像机]*/

	// Debug View 处理：这是最终的覆盖层。
	// 先算正常第三/第一人称混合，再按 Override_Debug 切到调试角度。
	const FTransform& TargetTransform = UKismetMathLibrary::TLerp(
		MixedTransform,
		FTransform(DebugViewRotation, TargetCameraLocation, FVector::OneVector),
		GetCameraBehaviorParam(NAME_Override_Debug));

	Location = TargetTransform.GetLocation();
	Rotation = TargetTransform.Rotator();
	// FOV 同样在第三人称/第一人称预设间线性插值。
	/*p39第一人称-输入处理[摄像机]*/
	FOV = FMath::Lerp(TPFOV, FPFOV, WeightFirstPerson);
	/*p39第一人称-输入处理[摄像机]*/

	return true;

}
/* p17摄像机系统*/
float AALS_PlayerCameraManager::GetCameraBehaviorParam(FName CurveName) const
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
