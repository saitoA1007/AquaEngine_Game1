#include "pch.h"
#include "PlayerBullet.h"
#include "FPSCounter.h"
#include "Application/CollisionConfig.h"

#include <cmath>

using namespace GameEngine;

PlayerBullet::PlayerBullet(GameEngine::Model* model, const Vector3& position, const Vector3& direction, float speed, float lifeTime, float scale) : modelComponent_(model) {

	direction_ = direction;
	speed_ = speed;
	lifeTime_ = lifeTime;

	// 進む方向を向かせる
	float rotateY = std::atan2(direction_.x, direction_.z);

	// 大きさ・回転・位置
	modelComponent_.worldTransform_.Initialize({ {scale,scale,scale},{0.0f,rotateY,0.0f},position });
	modelComponent_.materialData_->color = color_;

	// 当たり判定（敵にだけ当たる）
	collider_.SetRadius(scale);
	collider_.SetWorldPosition(position);
	collider_.SetCollisionAttribute(kCollisionAttributePlayer);
	collider_.SetCollisionMask(kCollisionAttributeEnemy);

	// 相手に自分が弾だと伝える
	UserData userData;
	userData.typeID = static_cast<uint32_t>(CollisionTypeID::kPlayerBullet);
	userData.object = this;
	collider_.SetUserData(userData);

	// 敵に当たったら消える
	collider_.SetOnCollisionEnterCallback([this](const CollisionResult&) {
		collider_.SetActive(false);
		Destroy();
	});
}

void PlayerBullet::Initialize() {

}

void PlayerBullet::Update() {
	float deltaTime = FpsCounter::GetGameDeltaTime();

	// 進む
	modelComponent_.worldTransform_.transform_.translate += direction_ * (speed_ * deltaTime);

	// 当たり判定を弾に合わせる
	collider_.SetWorldPosition(modelComponent_.worldTransform_.transform_.translate);

	// 寿命が切れたら消える
	lifeTime_ -= deltaTime;
	if (lifeTime_ <= 0.0f) {
		Destroy();
	}

	// 更新処理
	modelComponent_.Update();
}

void PlayerBullet::Draw() {
	modelComponent_.DrawRaytracing(renderQueue_);
}
