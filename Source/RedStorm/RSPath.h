// 格狀 A* 尋路（對角線只在兩側皆無障礙時允許；八方向距離啟發式；可回傳最接近的部分路徑）
#pragma once

#include "CoreMinimal.h"

class REDSTORM_API FRSGridPath
{
public:
	void Init(int32 InW, int32 InH);
	bool IsSolid(int32 X, int32 Y) const { return X < 0 || Y < 0 || X >= W || Y >= H || Solid[Y * W + X] != 0; }
	void SetSolid(int32 X, int32 Y, bool b)
	{
		if (X < 0 || Y < 0 || X >= W || Y >= H) return;
		const uint8 V = b ? 1 : 0;
		if (Solid[Y * W + X] != V)
		{
			Solid[Y * W + X] = V;
			bRegionsDirty = true;
		}
	}
	// 兩格是否互相走得到（同一個連通區域）
	bool SameRegion(FIntPoint A, FIntPoint B);
	// 回傳包含起點與終點的格子路徑；找不到時回傳最接近終點的部分路徑（bPartial）
	TArray<FIntPoint> FindPath(FIntPoint A, FIntPoint B, bool bPartial = true);

private:
	// 連通區域標記：對角移動要求兩側皆空，所以四方向連通即等於可達。地形 / 建築改變時延遲重算
	void UpdateRegions();
	// 在 Goal 周圍 MaxR 格內，找與 From 同區域、離 Goal 最近的空格；找不到回傳 (-1,-1)
	FIntPoint NearestInRegion(FIntPoint From, FIntPoint Goal, int32 MaxR);

	int32 W = 0, H = 0;
	TArray<int32> Region;
	bool bRegionsDirty = true;
	TArray<uint8> Solid;
	TArray<float> G;
	TArray<int32> Parent;
	TArray<uint32> Stamp;
	TArray<uint8> Closed;
	uint32 CurStamp = 1;
};
