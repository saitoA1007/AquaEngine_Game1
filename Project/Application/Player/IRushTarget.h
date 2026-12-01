#pragma once
#include <Engine.h>

/// <summary>
/// 突進で割れる相手（凍った手・凍ったボス）
/// </summary>
class IRushTarget {
public:
	virtual ~IRushTarget() = default;

	// 今突進できるか（凍っているか）
	virtual bool CanRush() const = 0;

	// 突進先の位置
	virtual Vector3 GetRushPosition() const = 0;

	// 相手の大きさ（この分だけ手前で止まる）
	virtual float GetRushRadius() const = 0;

	// 突進が当たった
	virtual void OnRushHit() = 0;

	// 突進できる残り時間の割合（1で凍ったばかり、0で解ける。表示に使う）
	virtual float GetRushTimeRate() const { return 1.0f; }
};
