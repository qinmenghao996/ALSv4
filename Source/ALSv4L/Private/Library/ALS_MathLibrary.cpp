#include "Library/ALS_MathLibrary.h"

/* p13八方向移动 */
bool UALS_MathLibrary::AngleInRange(float Angle, float MinAngle, float MaxAngle, float Buffer, bool IncreaseBuffer)
{
	// IncreaseBuffer 为 true 时扩大区间，常用于“还没进入当前方向”的判断，让方向更容易切进去。
	if (IncreaseBuffer)
	{
		return Angle >= MinAngle - Buffer && Angle <= MaxAngle + Buffer;
	}

	// IncreaseBuffer 为 false 时缩小区间，常用于“已经处于当前方向”的判断，让方向不容易马上切出去。
	return Angle >= MinAngle + Buffer && Angle <= MaxAngle - Buffer;
}

EALS_MovementDirection UALS_MathLibrary::CalculateQuadrant(EALS_MovementDirection Current, float FRThreshold,
                                                           float FLThreshold, float BRThreshold, float BLThreshold,
                                                           float Buffer, float Angle)
{
	// 前方区间：FLThreshold 到 FRThreshold，也就是默认 -70 到 70。
	if (AngleInRange(Angle, FLThreshold, FRThreshold, Buffer,
	                 Current == EALS_MovementDirection::Forward || Current == EALS_MovementDirection::Backward))
	{
		return EALS_MovementDirection::Forward;
	}

	// 右侧区间：FRThreshold 到 BRThreshold，也就是默认 70 到 110。
	if (AngleInRange(Angle, FRThreshold, BRThreshold, Buffer,
	                 Current == EALS_MovementDirection::Right || Current == EALS_MovementDirection::Left))
	{
		return EALS_MovementDirection::Right;
	}

	// 左侧区间：BLThreshold 到 FLThreshold，也就是默认 -110 到 -70。
	if (AngleInRange(Angle, BLThreshold, FLThreshold, Buffer,
	                 Current == EALS_MovementDirection::Right || Current == EALS_MovementDirection::Left))
	{
		return EALS_MovementDirection::Left;
	}

	// 不在前、右、左三个区间内，就归为后方。
	return EALS_MovementDirection::Backward;
}
/* p13八方向移动 */
