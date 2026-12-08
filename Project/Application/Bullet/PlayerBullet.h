#pragma once
#include "IGameObject.h"
#include "ModelComponent.h"
#include "Collider.h"
#include "Application/Common/MovieCleanup.h"

namespace GameEngine { class EffectObject; }

class PlayerBullet : public GameEngine::IGameObject {
public:
	PlayerBullet(GameEngine::Model* model, const Vector3& position, const Vector3& direction, float speed, float lifeTime, float scale, const Vector3& wallCenter, float wallRadius);
	~PlayerBullet();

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

	// 進む方向
	Vector3 direction_ = { 0.0f,0.0f,1.0f };
	// 弾の色（氷の水色）
	Vector4 color_ = { 0.75f,0.93f,1.0f,1.0f };
	// 軌跡のエフェクト
	GameEngine::EffectObject* trailEffect_ = nullptr;

	// 速さ
	float speed_ = 0.0f;

	// 残りの寿命(秒)
	float lifeTime_ = 0.0f;

	// 壁の真ん中
	Vector3 wallCenter_ = { 0.0f,0.0f,0.0f };
	// 壁の半径（これより外に出たら壁に当たって消える）
	float wallRadius_ = 1000.0f;
};
