// Copyright:       Copyright (C) 2022 Doğa Can Yanıkoğlu
// Source Code:     https://github.com/dyanikoglu/ALS-Community


#include "Library/ALSMathLibrary.h"


#include "Library/ALSCharacterStructLibrary.h"
#include "Components/ALSDebugComponent.h"

#include "Components/CapsuleComponent.h"

// 将攀爬组件的本地变换转换为世界变换。
// ALS 在翻越过程中会记录障碍物的“相对位置”，这样即使障碍物在移动，角色也能准确对齐。
FTransform UALSMathLibrary::MantleComponentLocalToWorld(const FALSComponentAndTransform& CompAndTransform)
{
	const FTransform& InverseTransform = CompAndTransform.Component->GetComponentToWorld().Inverse();
	const FVector Location = InverseTransform.InverseTransformPosition(CompAndTransform.Transform.GetLocation());
	const FQuat Quat = InverseTransform.InverseTransformRotation(CompAndTransform.Transform.GetRotation());
	const FVector Scale = InverseTransform.InverseTransformPosition(CompAndTransform.Transform.GetScale3D());
	return {Quat, Location, Scale};
}

// 获取胶囊体的底部中心位置。
// 虚幻默认的 GetActorLocation 是胶囊体中心，而翻越检测和脚部 IK 需要以“地面接触点”为准。
FVector UALSMathLibrary::GetCapsuleBaseLocation(const float ZOffset, UCapsuleComponent* Capsule)
{
	return Capsule->GetComponentLocation() -
		Capsule->GetUpVector() * (Capsule->GetScaledCapsuleHalfHeight() + ZOffset);
}

// 根据底部位置反推胶囊体的中心位置。
// 用于在确定了翻越后的着陆点（底部）后，计算角色 Actor 应该放置的实际位置。
FVector UALSMathLibrary::GetCapsuleLocationFromBase(FVector BaseLocation, const float ZOffset,
                                                    UCapsuleComponent* Capsule)
{
	BaseLocation.Z += Capsule->GetScaledCapsuleHalfHeight() + ZOffset;
	return BaseLocation;
}

// 检查指定位置是否有足够的空间容纳胶囊体。
// 在翻越（Mantle）开始前，系统会调用此函数进行“卡墙检测”，确保翻越后的终点位置不会碰撞。
bool UALSMathLibrary::CapsuleHasRoomCheck(UCapsuleComponent* Capsule, FVector TargetLocation, float HeightOffset,
                                          float RadiusOffset, EDrawDebugTrace::Type DebugType, bool DrawDebugTrace)
{
	// 1. 计算检测的垂直范围（略微缩小一点半径和高度，防止过于灵敏的微小碰撞）。
	const float ZTarget = Capsule->GetScaledCapsuleHalfHeight_WithoutHemisphere() - RadiusOffset + HeightOffset;
	FVector TraceStart = TargetLocation;
	TraceStart.Z += ZTarget;
	FVector TraceEnd = TargetLocation;
	TraceEnd.Z -= ZTarget;
	const float Radius = Capsule->GetUnscaledCapsuleRadius() + RadiusOffset;

	const UWorld* World = Capsule->GetWorld();
	check(World);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Capsule->GetOwner());

	FHitResult HitResult;
	const FCollisionShape SphereCollisionShape = FCollisionShape::MakeSphere(Radius);
	
	// 2. 使用球体扫掠 (Sphere Sweep) 来模拟胶囊体空间。
	const bool bHit = World->SweepSingleByChannel(HitResult, TraceStart, TraceEnd, FQuat::Identity,
	                                              ECC_Visibility, FCollisionShape::MakeSphere(Radius), Params);

	if (DrawDebugTrace)
	{
		UALSDebugComponent::DrawDebugSphereTraceSingle(World,
		                                               TraceStart,
		                                               TraceEnd,
		                                               SphereCollisionShape,
		                                               DebugType,
		                                               bHit,
		                                               HitResult,
		                                               FLinearColor(0.130706f, 0.896269f, 0.144582f, 1.0f),  // 浅绿色
		                                               FLinearColor(0.932733f, 0.29136f, 1.0f, 1.0f),        // 浅紫色
		                                               1.0f);
	}

	// 如果没有撞击，或者没有发生重叠（Penetrating），则说明空间足够。
	return !(HitResult.bBlockingHit || HitResult.bStartPenetrating);
}

// 检查角度是否在指定的范围内，并支持“缓冲区 (Buffer)”以防止状态切换时的抖动。
bool UALSMathLibrary::AngleInRange(float Angle, float MinAngle, float MaxAngle, float Buffer, bool IncreaseBuffer)
{
	if (IncreaseBuffer)
	{
		return Angle >= MinAngle - Buffer && Angle <= MaxAngle + Buffer;
	}
	return Angle >= MinAngle + Buffer && Angle <= MaxAngle - Buffer;
}

// 计算移动方向所在的象限 (Forward, Backward, Left, Right)。
// 这是驱动“四方向混合空间”动画的核心。
// 它不仅仅看角度，还加入了一个 Buffer（缓冲带），防止角色在方向边缘反复抖动。
EALSMovementDirection UALSMathLibrary::CalculateQuadrant(EALSMovementDirection Current, float FRThreshold,
                                                         float FLThreshold,
                                                         float BRThreshold, float BLThreshold, float Buffer,
                                                         float Angle)
{
	// 如果当前已经在某个方向，我们会稍微扩大该方向的检测范围（Buffer），实现“滞后”效果，让动画过渡更稳定。
	if (AngleInRange(Angle, FLThreshold, FRThreshold, Buffer,
	                 Current == EALSMovementDirection::Forward || Current == EALSMovementDirection::Backward))
	{
		return EALSMovementDirection::Forward;
	}

	if (AngleInRange(Angle, FRThreshold, BRThreshold, Buffer,
	                 Current == EALSMovementDirection::Right || Current == EALSMovementDirection::Left))
	{
		return EALSMovementDirection::Right;
	}

	if (AngleInRange(Angle, BLThreshold, FLThreshold, Buffer,
	                 Current == EALSMovementDirection::Right || Current == EALSMovementDirection::Left))
	{
		return EALSMovementDirection::Left;
	}
	return EALSMovementDirection::Backward;
}

