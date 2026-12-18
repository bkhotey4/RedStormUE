#include "RSPath.h"
#include "Algo/Reverse.h"

void FRSGridPath::Init(int32 InW, int32 InH)
{
	W = InW;
	H = InH;
	Solid.Init(0, W * H);
	G.Init(0.f, W * H);
	Parent.Init(-1, W * H);
	Stamp.Init(0, W * H);
	Closed.Init(0, W * H);
	CurStamp = 1;
	Region.Init(-1, W * H);
	bRegionsDirty = true;
}

void FRSGridPath::UpdateRegions()
{
	if (!bRegionsDirty) return;
	bRegionsDirty = false;
	Region.Init(-1, W * H);
	TArray<int32> Queue;
	Queue.Reserve(W * H);
	int32 Next = 0;
	for (int32 S = 0; S < W * H; ++S)
	{
		if (Solid[S] || Region[S] >= 0) continue;
		const int32 Id = Next++;
		Queue.Reset();
		Queue.Add(S);
		Region[S] = Id;
		for (int32 Q = 0; Q < Queue.Num(); ++Q)
		{
			const int32 C = Queue[Q];
			const int32 CX = C % W, CY = C / W;
			const int32 NX[4] = { CX + 1, CX - 1, CX, CX };
			const int32 NY[4] = { CY, CY, CY + 1, CY - 1 };
			for (int32 K = 0; K < 4; ++K)
			{
				if (IsSolid(NX[K], NY[K])) continue;
				const int32 Ni = NY[K] * W + NX[K];
				if (Region[Ni] >= 0) continue;
				Region[Ni] = Id;
				Queue.Add(Ni);
			}
		}
	}
}

bool FRSGridPath::SameRegion(FIntPoint A, FIntPoint B)
{
	if (IsSolid(A.X, A.Y) || IsSolid(B.X, B.Y)) return false;
	UpdateRegions();
	return Region[A.Y * W + A.X] == Region[B.Y * W + B.X];
}

FIntPoint FRSGridPath::NearestInRegion(FIntPoint From, FIntPoint Goal, int32 MaxR)
{
	UpdateRegions();
	const int32 Want = Region[From.Y * W + From.X];
	for (int32 R = 1; R <= MaxR; ++R)
	{
		// 一圈一圈往外找；同一圈裡取歐氏距離最近者
		FIntPoint Best(-1, -1);
		int32 BestD = MAX_int32;
		for (int32 DY = -R; DY <= R; ++DY)
		{
			for (int32 DX = -R; DX <= R; ++DX)
			{
				if (FMath::Abs(DX) != R && FMath::Abs(DY) != R) continue;
				const int32 X = Goal.X + DX, Y = Goal.Y + DY;
				if (IsSolid(X, Y) || Region[Y * W + X] != Want) continue;
				const int32 D = DX * DX + DY * DY;
				if (D < BestD)
				{
					BestD = D;
					Best = FIntPoint(X, Y);
				}
			}
		}
		if (Best.X >= 0) return Best;
	}
	return FIntPoint(-1, -1);
}

namespace
{
	struct FNode
	{
		float F;
		int32 I;
	};
	struct FNodeLess
	{
		bool operator()(const FNode& A, const FNode& B) const { return A.F < B.F; }
	};
	inline float Octile(int32 DX, int32 DY)
	{
		DX = FMath::Abs(DX);
		DY = FMath::Abs(DY);
		const int32 Mn = FMath::Min(DX, DY), Mx = FMath::Max(DX, DY);
		return (float)(Mx - Mn) + 1.41421356f * Mn;
	}
}

TArray<FIntPoint> FRSGridPath::FindPath(FIntPoint A, FIntPoint B, bool bPartial)
{
	TArray<FIntPoint> Out;
	if (W <= 0 || A.X < 0 || A.Y < 0 || A.X >= W || A.Y >= H) return Out;
	B.X = FMath::Clamp(B.X, 0, W - 1);
	B.Y = FMath::Clamp(B.Y, 0, H - 1);
	if (IsSolid(A.X, A.Y)) return Out;
	// 終點走不到（水面、懸崖、建築內、被圍住的區域）時，A* 會把整個可達區域搜一遍才放棄，
	// 一群單位同時下令就會卡頓。先用連通區域判斷，改走到終點附近最近的可達格
	if (!SameRegion(A, B))
	{
		if (!bPartial) return Out;
		FIntPoint Alt = NearestInRegion(A, B, 16);
		if (Alt.X >= 0) B = Alt;
		else
		{
			// 附近都沒有：掃整張圖找同區域最近的格子（只是線性掃描，遠比全圖 A* 便宜）
			const int32 Want = Region[A.Y * W + A.X];
			int64 BestD = MAX_int64;
			for (int32 I = 0; I < W * H; ++I)
			{
				if (Region[I] != Want) continue;
				const int64 DX = I % W - B.X, DY = I / W - B.Y;
				const int64 D = DX * DX + DY * DY;
				if (D < BestD)
				{
					BestD = D;
					Alt = FIntPoint(I % W, I / W);
				}
			}
			if (BestD < MAX_int64) B = Alt;
		}
	}
	if (++CurStamp == 0)
	{
		Stamp.Init(0, W * H);
		CurStamp = 1;
	}
	const int32 Start = A.Y * W + A.X;
	const int32 Goal = B.Y * W + B.X;
	TArray<FNode> Open;
	Open.Reserve(1024);
	Stamp[Start] = CurStamp;
	G[Start] = 0.f;
	Parent[Start] = -1;
	Closed[Start] = 0;
	Open.HeapPush(FNode{ Octile(B.X - A.X, B.Y - A.Y), Start }, FNodeLess());
	int32 BestI = Start;
	float BestH = Octile(B.X - A.X, B.Y - A.Y);
	int32 Found = -1;
	int32 Iter = 0;
	static const int32 DX[8] = { 1, -1, 0, 0, 1, 1, -1, -1 };
	static const int32 DY[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
	while (Open.Num() > 0 && Iter++ < 250000)
	{
		FNode N;
		Open.HeapPop(N, FNodeLess());
		const int32 Ci = N.I;
		if (Stamp[Ci] == CurStamp && Closed[Ci]) continue;
		Closed[Ci] = 1;
		if (Ci == Goal)
		{
			Found = Ci;
			break;
		}
		const int32 CX = Ci % W, CY = Ci / W;
		const float Hh = Octile(B.X - CX, B.Y - CY);
		if (Hh < BestH)
		{
			BestH = Hh;
			BestI = Ci;
		}
		for (int32 K = 0; K < 8; ++K)
		{
			const int32 NX = CX + DX[K], NY = CY + DY[K];
			if (IsSolid(NX, NY)) continue;
			if (K >= 4 && (IsSolid(CX + DX[K], CY) || IsSolid(CX, CY + DY[K]))) continue;
			const int32 Ni = NY * W + NX;
			const float Step = K >= 4 ? 1.41421356f : 1.f;
			const float NG = G[Ci] + Step;
			if (Stamp[Ni] != CurStamp)
			{
				Stamp[Ni] = CurStamp;
				Closed[Ni] = 0;
				G[Ni] = NG;
				Parent[Ni] = Ci;
				Open.HeapPush(FNode{ NG + Octile(B.X - NX, B.Y - NY), Ni }, FNodeLess());
			}
			else if (!Closed[Ni] && NG < G[Ni])
			{
				G[Ni] = NG;
				Parent[Ni] = Ci;
				Open.HeapPush(FNode{ NG + Octile(B.X - NX, B.Y - NY), Ni }, FNodeLess());
			}
		}
	}
	int32 End = Found;
	if (End < 0)
	{
		if (!bPartial) return Out;
		End = BestI;
	}
	for (int32 I = End; I >= 0; I = Parent[I])
	{
		Out.Add(FIntPoint(I % W, I / W));
		if (I == Start) break;
	}
	Algo::Reverse(Out);
	return Out;
}
