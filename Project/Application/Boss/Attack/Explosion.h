#pragma once
#include <Engine.h>
#include "IGameObject.h"
#include "ModelComponent.h"
#include "Collider.h"

#include "Application/Boss/BossModels.h"
#include "Application/Boss/Attack/AttackRangeIndicator.h"
#include "Application/Common/MovieCleanup.h"

/// <summary>
/// 爆発（予兆を出してから爆発する）
/// </summary>
class Explosion : public GameEngine::IGameObject {
public:
	Explosion(const BossModels& models, const Vector3& position, float radius, float windupTime, float activeTime);
	~Explosion() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

private:
	// 作られた時の、ムービーで消す合図の数（変わったら自分を消す）
	uint32_t cleanupCount_ = MovieCleanup::GetCount();
	// 状態
	enum class State {
		kWindup,  // 予兆
		kExplode, // 爆発中
	};

	// 爆発のモデル
	GameEngine::ModelComponent modelComponent_;
	// 当たり判定
	GameEngine::SphereCollider collider_;
	// 攻撃範囲表示
	AttackRangeIndicator indicator_;

	// 状態
	State state_ = State::kWindup;
	// 経過時間
	float timer_ = 0.0f;

	// 爆発する位置
	Vector3 position_ = { 0.0f,0.0f,0.0f };
	// 爆発の半径
	float radius_ = 3.0f;
	// 予兆の時間
	float windupTime_ = 1.0f;
	// 爆発している時間
	float activeTime_ = 0.3f;
	// 爆発の色
	Vector4 color_ = { 1.0f,0.6f,0.2f,1.0f };
};
