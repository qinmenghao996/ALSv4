// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ALS_BaseCharacter.h"
#include "Camera/PlayerCameraManager.h"
#include "ALS_PlayerCameraManager.generated.h"

/* 曲线名称 */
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
/*p39第一人称-输入处理[摄像机]*/
const FName NAME_Weight_FirstPerson(TEXT("Weight_FirstPerson"));
/*p39第一人称-输入处理[摄像机]*/

/**
 * 自定义玩家相机管理器 (My Custom ALS Camera Manager)
 * 
 * 【3C 设计哲学解析：为什么相机需要骨骼网格体？】
 * 在传统的 UE 项目中，相机通常是通过 Character 蓝图里的 SpringArm（弹簧臂）组件来控制的。
 * 但弹簧臂的物理插值往往不够灵活，难以实现例如“蹲下时镜头平滑下沉”、“冲刺时镜头拉远且剧烈晃动”的复杂效果。
 * 
 * ALS 采用了一种极其聪明的黑科技：【动画驱动相机 (Animation-Driven Camera)】
 * 1. 它不在 Character 身上挂弹簧臂，而是直接重写了这个 PlayerCameraManager。
 * 2. 它在这个 CameraManager 内部塞了一个隐藏的 SkeletalMeshComponent (骨骼网格体)。
 * 3. 为什么是 SkeletalMesh？因为只有 SkeletalMesh 才能运行 AnimBP (动画蓝图)！
 * 4. 这个隐藏网格体会运行一个专门的相机动画蓝图，里面没有任何视觉动作，全是【动画曲线(Curves)】。
 * 5. C++ 代码每一帧去读取这些曲线的值（比如 CameraOffset_Z = 50），然后把这个值加到相机的实际位置上。
 * 
 * 好处：美术和策划可以在动画蓝图里，像调动作一样直观地用曲线调校相机的晃动和偏移，实现了代码和数据的完美解耦。
 */
UCLASS()
class ALSV4L_API AALS_PlayerCameraManager : public APlayerCameraManager
{
	GENERATED_BODY()
public:
	AALS_PlayerCameraManager();
protected:
	/** 
	 * 虚幻引擎相机系统的底层心跳函数。
	 * 每一帧都会调用它来计算最终相机的 POV (位置、旋转、FOV)。
	 * ALS 在这里拦截了默认逻辑，转而调用 CustomCameraBehavior。
	 */
	virtual void UpdateViewTargetInternal(FTViewTarget& OutVT, float DeltaTime) override;
	
	/** ALS 的自定义相机行为计算主逻辑：计算目标旋转、平滑枢轴点、以及最终的偏移量 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Camera")
	bool CustomCameraBehavior(float DeltaTime, FVector& Location, FRotator& Rotation, float& FOV);

	/* p17摄像机系统*/
	/** 轴独立滞后 (Axis Independent Lag)：分别对 X、Y、Z 轴进行不同速率的插值缓冲，这是相机手感丝滑的关键 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Camera")
	static FVector CalculateAxisIndependentLag(
		FVector CurrentLocation, FVector TargetLocation, FRotator CameraRotation, FVector LagSpeeds, float DeltaTime);
	/* p17摄像机系统*/

	/** 从内部绑定的骨骼网格体 (CameraBehavior) 的动画蓝图中，实时读取特定曲线的值 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Camera")
	float GetCameraBehaviorParam(FName CurveName) const;

	/* p17摄像机系统*/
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
	/* p17摄像机系统*/

	
	
public:
	/** 当玩家控制器附身 (Possess) 新角色时调用，用于初始化相机与角色的数据绑定 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Camera")
	void OnPossess(AALS_BaseCharacter* NewCharacter);
	
	/** 当前相机正在观察/跟随的 ALS 角色 */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "ALS|Camera")
	TObjectPtr<AALS_BaseCharacter> ControlledCharacter = nullptr;
	/**
	 * 隐藏的相机行为组件。
	 * 你的下一步：需要在编辑器里创建一个继承自 UAnimInstance 的蓝图，
	 * 给它加上各种相机曲线（FOV、X/Y/Z 偏移等），然后赋值给这个组件。
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "ALS|Camera")
	TObjectPtr<USkeletalMeshComponent> CameraBehavior = nullptr;
	

};
