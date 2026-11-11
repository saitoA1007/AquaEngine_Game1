#include "pch.h"
#include "Bullet.h"
#include "FPSCounter.h"

#include <cmath>

using namespace GameEngine;

Bullet::Bullet(GameEngine::Model* model, const Vector3& position, const Vector3& direction, float speed, float lifeTime, float scale) : modelComponent_(model) {

	direction_ = direction;
	speed_ = speed;
	lifeTime_ = lifeTime;

	// 進む方向を向かせる
	float rotateY = std::atan2(direction_.x, direction_.z);

	// 大きさ・回転・位置
	modelComponent_.worldTransform_.Initialize({ {scale,scale,scale},{0.0f,rotateY,0.0f},position });
}

void Bullet::Initialize() {

}

void Bullet::Update() {
	float deltaTime = FpsCounter::GetGameDeltaTime();

	// 進む
	modelComponent_.worldTransform_.transform_.translate += direction_ * (speed_ * deltaTime);

	// 寿命が切れたら消える
	lifeTime_ -= deltaTime;
	if (lifeTime_ <= 0.0f) {
		Destroy();
	}

	// 更新処理
	modelComponent_.Update();
}

void Bullet::Draw() {
	modelComponent_.DrawRaytracing(renderQueue_);
}