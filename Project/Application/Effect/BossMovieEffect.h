#pragma once
#include <Engine.h>
#include "DebugParameter.h"

class Boss;
namespace GameEngine { class EffectObject; }

/// <summary>
/// 手やボスの登場演出のエフェクト
/// 雄たけびの間、紫と水色の粒が足元からふわっと舞い上がる
/// 見た目は Resources/Json/Effects/BossMovieMist.json（エフェクトエディタで編集）
/// </summary>
class BossMovieEffect {
public:
	BossMovieEffect(const Boss* boss);
	~BossMovieEffect() = default;

	/// <summary>
	/// 更新処理（エフェクトを出す・止める）
	/// </summary>
	void Update();

private:
	// ボス（演出の状態と位置を見る）
	const Boss* boss_ = nullptr;
	// 出しているエフェクト（出していない時はnullptr）
	GameEngine::EffectObject* mistEffect_ = nullptr;

	// パラメータ機能
	GameEngine::DebugParameter debugParame_{ "BossMovieEffect" };
	// 雄たけびがこれより強い間だけ出す(0~1)
	float emitRoarThreshold_ = 0.05f;
	// 足元からどれだけ上で出すか
	float emitHeight_ = 0.0f;
};
