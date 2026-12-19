// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Character/ALS_BaseCharacter.h"
#include "GameFramework/PlayerController.h"
#include "ALS_PlayerController.generated.h"

/**
 * 你的自定义玩家控制器 (My Custom ALS Player Controller)
 * 
 * 【3C 设计哲学解析：Control 的核心职责】
 * 在 3C (Character, Control, Camera) 架构中，PlayerController 代表的是“玩家的意志（灵魂）”。
 * 
 * 1. 【输入捕获】：它是连接现实世界（玩家键盘/手柄）和游戏世界的桥梁。
 *    所有的 Enhanced Input (增强输入) 绑定都应该写在这里，而不是写在 Character 里。
 * 2. 【生命周期管理】：Pawn（肉体）是可以被销毁和替换的（比如角色死了、上车了），
 *    但 PlayerController（灵魂）是一直存在的。
 * 3. 【牵线搭桥】：它负责把肉体 (Character) 和眼睛 (CameraManager) 连接起来。
 *    你看下面的 SetupCamera 函数，就是 Controller 在告诉相机：“去盯着那个肉体”。
 */
UCLASS()
class ALSV4L_API AALS_PlayerController : public APlayerController
{
	GENERATED_BODY()
public:
	
	/**
	 * 【灵魂附体】
	 * 当 Controller 附身到一个新的 Pawn（角色）上时触发。
	 * 这是 3C 初始化的第一入口。
	 */
	virtual void OnPossess(APawn* NewPawn) override;
	
protected:
	/**
	 * 【建立视线】
	 * 告诉我们自定义的 CameraManager，去绑定并获取新角色的状态参数。
	 */
	void SetupCamera();
	
	
public:
	/** 
	 * 当前被附身的肉体 (主角色) 引用缓存。
	 * 这样在按键输入（比如按下跳跃）时，就可以直接调用 PossessedCharacter->JumpAction()，
	 * 而不需要每次都去 Cast (类型转换)。
	 */
	UPROPERTY(BlueprintReadOnly, Category = "ALS")
	TObjectPtr<AALS_BaseCharacter> PossessedCharacter = nullptr;
};
