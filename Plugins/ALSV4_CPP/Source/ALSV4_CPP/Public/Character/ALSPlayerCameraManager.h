// Copyright:       Copyright (C) 2022 Doğa Can Yanıkoğlu
// Source Code:     https://github.com/dyanikoglu/ALS-Community

#pragma once

#include "CoreMinimal.h"
#include "Camera/PlayerCameraManager.h"
#include "ALSPlayerCameraManager.generated.h"

// forward declarations
class UALSDebugComponent;
class AALSBaseCharacter;

/**
 * ALS 玩家相机管理器 (Player Camera Manager)
 * 3C 核心组件之一。ALS 的相机并不使用传统的 SpringArm（弹簧臂），
 * 而是将其逻辑交给了动画系统。它挂载了一个不可见的骨骼网格体，
 * 通过读取动画蓝图中的曲线（Curves）来控制相机的 FOV、偏移量和滞后感。
 */
UCLASS(Blueprintable, BlueprintType)
class ALSV4_CPP_API AALSPlayerCameraManager : public APlayerCameraManager
{
	GENERATED_BODY()

public:
	AALSPlayerCameraManager();

	/** 当玩家控制器附身 (Possess) 新角色时调用，用于初始化相机与角色的数据绑定 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Camera")
	void OnPossess(AALSBaseCharacter* NewCharacter);

	/** 从内部绑定的骨骼网格体 (CameraBehavior) 的动画蓝图中，实时读取特定曲线的值 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Camera")
	float GetCameraBehaviorParam(FName CurveName) const;

	/** 在蓝图中实现的调试绘制逻辑（比如画出平滑枢轴的球体位置） */
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "ALS|Camera")
	void DrawDebugTargets(FVector PivotTargetLocation);

protected:
	/** 
	 * 虚幻引擎相机系统的底层心跳函数。
	 * 每一帧都会调用它来计算最终相机的 POV (位置、旋转、FOV)。
	 * ALS 在这里拦截了默认逻辑，转而调用 CustomCameraBehavior。
	 */
	virtual void UpdateViewTargetInternal(FTViewTarget& OutVT, float DeltaTime) override;

	/** 轴独立滞后 (Axis Independent Lag)：分别对 X、Y、Z 轴进行不同速率的插值缓冲，这是相机手感丝滑的关键 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Camera")
	static FVector CalculateAxisIndependentLag(
		FVector CurrentLocation, FVector TargetLocation, FRotator CameraRotation, FVector LagSpeeds, float DeltaTime);

	/** ALS 的自定义相机行为计算主逻辑：计算目标旋转、平滑枢轴点、以及最终的偏移量 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Camera")
	bool CustomCameraBehavior(float DeltaTime, FVector& Location, FRotator& Rotation, float& FOV);

public:
	/** 当前相机正在观察/跟随的 ALS 角色 */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "ALS|Camera")
	TObjectPtr<AALSBaseCharacter> ControlledCharacter = nullptr;

	/** 
	 * 相机行为骨骼网格体 (Camera Behavior Mesh)。
	 * 这是一个极具创意的设计：它在游戏中是隐藏的，不播放任何可视动作。
	 * 它的唯一作用是运行一个动画蓝图 (AnimBP_CameraBehavior)，
	 * 这个蓝图里有着极其复杂的动画状态机和曲线，用来输出诸如“跑动时的镜头晃动”、“蹲下时的视野缩放”等纯数据。
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "ALS|Camera")
	TObjectPtr<USkeletalMeshComponent> CameraBehavior = nullptr;

protected:
	/** 角色的根骨骼位置缓存 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Camera")
	FVector RootLocation;

	/** 经过平滑缓冲处理后的相机枢轴点 (Pivot Target)。相机实际上是围绕这个点旋转和偏移的。 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Camera")
	FTransform SmoothedPivotTarget;

	/** 原始的相机枢轴点 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Camera")
	FVector PivotLocation;

	/** 目标相机最终位置 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Camera")
	FVector TargetCameraLocation;

	/** 目标相机最终旋转 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "ALS|Camera")
	FRotator TargetCameraRotation;

	/** 调试视图的强制旋转角度 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "ALS|Camera")
	FRotator DebugViewRotation;

	/** 调试视图的强制偏移量 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "ALS|Camera")
	FVector DebugViewOffset;

private:
	// 相机管理器持有本地第一人称显示状态。最后一个共享引用释放时析构并恢复角色可见性。
	TSharedPtr<struct FALSFirstPersonView> FirstPersonView;
	// 关卡结束也要走清理路径，不能只依赖玩家主动切回第三人称。
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** 用于在屏幕上绘制调试信息的组件缓存 */
	UPROPERTY()
	TObjectPtr<UALSDebugComponent> ALSDebugComponent = nullptr;
};
