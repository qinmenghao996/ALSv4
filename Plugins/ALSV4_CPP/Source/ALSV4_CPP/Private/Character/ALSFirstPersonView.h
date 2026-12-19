#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraTypes.h"
#include "Components/SkinnedMeshComponent.h"

class AALSCharacter;
class UPoseableMeshComponent;
class USkeletalMeshComponent;

// 每个本地相机管理器持有一个普通 C++ 对象。ALS 仍负责产生相机视点和角色动画。
// 本对象只处理当前玩家看到的模型，不能用这里的枪口位置做服务器命中判定。
// Per local camera. Never moves gameplay sockets or alters the replicated pose.
struct FALSFirstPersonView
{
	explicit FALSFirstPersonView(AALSCharacter& InCharacter);
	~FALSFirstPersonView();
	// 先检查视角权重、武器资源名和 Overlay。未命中时由原 ALS 继续显示角色。
	static bool ShouldUse(const AALSCharacter& C, float Weight);
	// View 已含本帧 ALS 计算结果。这里可修正相机位置及投影参数，Dt 的单位为秒。
	void Update(FMinimalViewInfo& View, float Weight, float DeltaTime);
	TWeakObjectPtr<AALSCharacter> Character;

private:
	// 用弱引用观察 UE 对象，避免角色销毁或换地图时延长其生命周期。
	TWeakObjectPtr<APlayerController> Controller;
	// 只记录自己加入隐藏列表的组件，退出时不能移除其他系统的隐藏项。
	TArray<TWeakObjectPtr<UPrimitiveComponent>> Hidden;
	// 两个运行时组件复用原网格资源。Arms 目前仍是全身模型，没有独立手臂资产。
	TWeakObjectPtr<UPoseableMeshComponent> Arms;
	TWeakObjectPtr<UPoseableMeshComponent> Weapon;
	// 原身体隐藏后也要刷新骨骼，否则下一次换枪可能读到旧姿势。退出时还原。
	EVisibilityBasedAnimTickOption OriginalTick;
	// 标记当前手指姿势是否已初始化。仅 M4A1 使用固定握姿。
	bool bRifleGrip = false;
	// RaiseTime 是进入时的抬枪计时，Aim 是瞄准混合权重，二者互相独立。
	float RaiseTime = 0.f;
	float Aim = 0.f;
	// Stride 为步态相位（弧度），Motion 为平滑后的移动强度。静止时不产生呼吸动作。
	float Stride = 0.f;
	float Motion = 0.f;
};
