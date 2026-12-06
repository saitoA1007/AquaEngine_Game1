#pragma once
#include <Engine.h>
#include "IGameObject.h"
#include "ModelComponent.h"
#include "Collider.h"

#include "Application/Boss/BossModels.h"
#include "Application/Common/MovieCleanup.h"

namespace GameEngine { class ParticleBehavior; }

/// <summary>
/// 衝撃波（中心から円が広がっていく。形は要検討なので今は広がる円）
/// </summary>
class ShockWave : public GameEngine::IGameObject {
public:
	ShockWave(const BossModels& models, const Vector3& center, float maxRadius, float speed, float height, float shakeStrength = 0.0f, GameEngine::ParticleBehavior* fire = nullptr);
	~ShockWave();

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

private:
	// 作られた時の、ムービーで消す合図の数（変わったら自分を消す）
	uint32_t cleanupCount_ = MovieCleanup::GetCount();
	// モデル
	GameEngine::ModelComponent modelComponent_;
	// 当たり判定
	GameEngine::SphereCollider collider_;

	// 中心
	Vector3 center_ = { 0.0f,0.0f,0.0f };
	// 今の半径
	float radius_ = 0.0f;
	// 最大の半径
	float maxRadius_ = 15.0f;
	// 広がる速さ
	float speed_ = 12.0f;
	// 見た目の高さ
	float height_ = 0.5f;
	// 色
	Vector4 color_ = { 0.6f,0.9f,1.0f,1.0f };
	// 出始めのカメラの揺れ幅（広がるにつれて弱くなる）
	float shakeStrength_ = 0.0f;
	// 広がる球の表面から出し続ける炎（ボスから借りる。無ければ出さない）
	GameEngine::ParticleBehavior* fire_ = nullptr;
};
