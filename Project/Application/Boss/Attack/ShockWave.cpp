#include "pch.h"
#include "ShockWave.h"
#include "FPSCounter.h"
#include "Application/CollisionConfig.h"
#include "Application/Camera/CameraShake.h"

using namespace GameEngine;

ShockWave::ShockWave(const BossModels& models, const Vector3& center, float maxRadius, float speed, float height, float shakeStrength) :
	modelComponent_(models.sphere) {

	center_ = center;
	maxRadius_ = maxRadius;
	speed_ = speed;
	height_ = height;
	shakeStrength_ = shakeStrength;

	modelComponent_.worldTransform_.Initialize({ {0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f},center_ });
	modelComponent_.materialData_->color = color_;

	// 当たり判定
	collider_.SetRadius(0.0f);
	collider_.SetWorldPosition(center_);
	collider_.SetCollisionAttribute(kCollisionAttributeEnemyAttack);
	collider_.SetCollisionMask(kCollisionAttributePlayer);

	UserData userData;
	userData.typeID = static_cast<uint32_t>(CollisionTypeID::kBossAttack);
	userData.object = this;
	collider_.SetUserData(userData);
}

void ShockWave::Initialize() {

}

void ShockWave::Update() {
	float deltaTime = FpsCounter::GetGameDeltaTime();

	// 広がる
	radius_ += speed_ * deltaTime;

	// 広がっている間は揺らす（広がるにつれて弱くする）
	float shakeRate = (maxRadius_ > 0.0f) ? 1.0f - radius_ / maxRadius_ : 0.0f;
	CameraShake::Add(shakeStrength_ * shakeRate, 0.1f);

	// 平べったい円にする
	modelComponent_.worldTransform_.transform_.scale = { radius_, height_, radius_ };
	collider_.SetRadius(radius_);

	// 広がりきったら消える
	if (radius_ >= maxRadius_) {
		collider_.SetActive(false);
		Destroy();
	}

	// 更新処理
	modelComponent_.Update();
}

void ShockWave::Draw() {
	modelComponent_.DrawRaytracing(renderQueue_);
}
