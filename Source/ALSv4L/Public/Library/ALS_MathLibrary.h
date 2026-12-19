#pragma once

#include "CoreMinimal.h"
#include "Library/ALS_CharacterEnumLibrary.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ALS_MathLibrary.generated.h"

/**
 * ALS 专用数学工具库
 */
UCLASS()
class ALSV4L_API UALS_MathLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/* p13八方向移动 */
	/**
	 * 检查角度是否在指定的范围内，并支持“缓冲区 (Buffer)”以防止状态切换时的抖动。
	 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Math Utils")
	static bool AngleInRange(float Angle, float MinAngle, float MaxAngle, float Buffer, bool IncreaseBuffer);

	/**
	 * 计算移动方向所在的象限 (Forward, Backward, Left, Right)。
	 * 这是驱动“四方向混合空间”动画的核心，加入了 Buffer 防止状态切换抖动。
	 */
	UFUNCTION(BlueprintCallable, Category = "ALS|Math Utils")
	static EALS_MovementDirection CalculateQuadrant(EALS_MovementDirection Current, float FRThreshold, float FLThreshold,
	                                                 float BRThreshold, float BLThreshold, float Buffer, float Angle);
	/* p13八方向移动 */
};
