#pragma once
#include "IGameObject.h"
#include "ModelComponent.h"
#include "Collider.h"

class Bullet : public GameEngine::IGameObject {
public:
	Bullet(GameEngine::Model* model, const Vector3& position, const Vector3& direction, float speed, float lifeTime, float scale);
	~Bullet() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

private:
	// モデル
	GameEngine::ModelComponent modelComponent_;

	// 当たり判定
	GameEngine::SphereCollider collider_;

	// 進む方向
	Vector3 direction_ = { 0.0f,0.0f,1.0f };

	// 速さ
	float speed_ = 0.0f;

	// 残りの寿命(秒)
	float lifeTime_ = 0.0f;
};
