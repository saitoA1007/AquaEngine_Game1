#pragma once
#include <Engine.h>
#include "DebugParameter.h"
#include "GameObjectManager.h"
#include "ParticleBehavior.h"

class Boss;

/// <summary>
/// 手やボスの登場演出のパーティクル
/// 雄たけびの間、紫と水色の粒が足元からふわっと舞い上がる
/// </summary>
class BossMovieEffect {
public:
	BossMovieEffect(const Boss* boss, GameEngine::GameObjectManager* gameObjectManager, GameEngine::TextureManager* textureManager, GameEngine::Model* particleModel);
	~BossMovieEffect() = default;

	/// <summary>
	/// 更新処理（パーティクルを出す・止める）
	/// </summary>
	void Update();

private:
	// ボス（演出の状態と位置を見る）
	const Boss* boss_ = nullptr;
	// 紫の粒
	GameEngine::ParticleBehavior* purpleMist_ = nullptr;
	// 水色の粒
	GameEngine::ParticleBehavior* cyanMist_ = nullptr;

	// パラメータ機能
	GameEngine::DebugParameter debugParame_{ "BossMovieEffect" };
	// 雄たけびがこれより強い間だけ出す(0~1)
	float emitRoarThreshold_ = 0.05f;
	// 足元からどれだけ上で出すか
	float emitHeight_ = 0.0f;
	// パーティクルの最大数（1色分）
	uint32_t maxParticleCount_ = 128;
};
