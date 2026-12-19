// Fill out your copyright notice in the Description page of Project Settings.


#include "Animation/ALS_PlayerCameraBehavior.h"

#include "Character/ALS_BaseCharacter.h"
#include "Library/ALS_CharacterEnumLibrary.h"

/* p6基于状态机的摄像机 */
void UALS_PlayerCameraBehavior::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	UpdateCharacterInfo();
}

void UALS_PlayerCameraBehavior::UpdateCharacterInfo()
{
	if (!ControlledCharacter)
	{
		return;
	}

	// CameraBehavior 的 AnimBP 只负责产出曲线，不直接认识 Character。
	// 每帧把相机状态机需要的只读状态搬过来，避免左右肩、第一人称、动作状态等值在切换后停留在旧帧。
	MovementState = ControlledCharacter->GetMovementState();
	MovementAction = ControlledCharacter->GetMovementAction();
	Gait = ControlledCharacter->GetGait();
	Stance = ControlledCharacter->GetStance();
	/*p39第一人称-输入处理[摄像机]*/
	ViewMode = ControlledCharacter->GetViewMode();
	/*p39第一人称-输入处理[摄像机]*/
	bRightShoulder = ControlledCharacter->IsRightShoulder();
	SetRotationMode(ControlledCharacter->GetRotationMode());
}
/* p6基于状态机的摄像机 */

void UALS_PlayerCameraBehavior::SetRotationMode(EALS_RotationMode NewRotationMode)
{
	RotationMode = NewRotationMode;
	bVelocityDirection = RotationMode == EALS_RotationMode::VelocityDirection;
	bLookingDirection = RotationMode == EALS_RotationMode::LookingDirection;
	bAiming = RotationMode == EALS_RotationMode::Aiming;
}
