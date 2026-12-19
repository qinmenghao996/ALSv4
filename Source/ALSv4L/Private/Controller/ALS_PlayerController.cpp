// Fill out your copyright notice in the Description page of Project Settings.


#include "Controller/ALS_PlayerController.h"

#include "Character/ALS_BaseCharacter.h"
#include "Character/ALS_PlayerCameraManager.h"

void AALS_PlayerController::OnPossess(APawn* NewPawn)
{
	Super::OnPossess(NewPawn);
	
	// 【3C 挂载第一步】：控制器（灵魂）认领了角色（肉体）。
	// 将引擎默认的 Pawn 转换为我们自定义的 ALS_BaseCharacter 并缓存起来。
	PossessedCharacter = Cast<AALS_BaseCharacter>(NewPawn);
	
	// 只有在非专用服务器（也就是客户端或 Listen Server）上，才需要配置相机。
	// 毕竟对于只跑逻辑的物理服务器来说，渲染画面和相机偏移毫无意义。
	if (!IsRunningDedicatedServer())
	{
		SetupCamera();
	}

}

void AALS_PlayerController::SetupCamera()
{
	// 【3C 挂载第二步】：控制器通知相机管理器（眼睛）。
	// PlayerCameraManager 是引擎自动为每个玩家创建的全局对象（前提是你在 GameMode 里配置了自定义的 CameraManager 类）。
	AALS_PlayerCameraManager* CastedMgr = Cast<AALS_PlayerCameraManager>(PlayerCameraManager);
	
	if (PossessedCharacter && CastedMgr)
	{
		// 告诉 CameraManager：“去获取这个角色的引用，并开始读取它的各种状态（如走跑、蹲伏）来驱动你的镜头骨架动画吧！”
		// 这行代码打通了 3C 的完整闭环。
		CastedMgr->OnPossess(PossessedCharacter);
	}
}
