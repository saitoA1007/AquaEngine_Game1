#include "pch.h"
#include "Explosion.h"
#include "FPSCounter.h"
#include "Application/CollisionConfig.h"
#include "Application/Boss/BossUtility.h"

using namespace GameEngine;

Explosion::Explosion(const BossModels& models, const Vector3& position, float radius, float windupTime, float activeTime) :
	modelComponent_(models.sphere), indicator_(models.rangeCircle, models.rangeRect) {

	position_ = position;
	radius_ = radius;
	windupTime_ = windupTime;
	activeTime_ = activeTime;

	// 最初は見えないくらい小さくしておく
	modelComponent_.worldTransform_.Initialize({ {0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f},position_ });
	modelComponent_.materialData_->color = color_;

	// 当たり判定（爆発するまでは切っておく）
	collider_.SetRadius(radius_);
	collider_.SetWorldPosition(position_);
	collider_.SetCollisionAttribute(kCollisionAttributeEnemyAttack);
	collider_.SetCollisionMask(kCollisionAttributePlayer);
	collider_.SetActive(false);

	UserData userData;
	userData.typeID = static_cast<uint32_t>(CollisionTypeID::kBossAttack);
	userData.object = this;
	collider_.SetUserData(userData);

	// 予兆を出す
	indicator_.groundHeight_ = position_.y;
	indicator_.SetCircle(position_, radius_);
	indicator_.SetProgress(0.0f);
	indicator_.Show();
}

void Explosion::Initialize() {

}

void Explosion::Update() {
	// ムービーに入る時は消える
	if (MovieCleanup::IsRequested(cleanupCount_)) {
		Destroy();
		return;
	}

	float deltaTime = FpsCounter::GetGameDeltaTime();
	timer_ += deltaTime;

	switch (state_) {
	case State::kWindup:
		// 予兆が溜まっていく
		indicator_.SetProgress(timer_ / windupTime_);

		// 溜まりきったら爆発
		if (timer_ >= windupTime_) {
			state_ = State::kExplode;
			timer_ = 0.0f;
			indicator_.Hide();
			collider_.SetActive(true);
		}
		break;

	case State::kExplode:
	{
		// 一気に膨らむ
		float t = BossUtility::EaseOutCubic(timer_ / activeTime_);
		float scale = radius_ * t;
		modelComponent_.worldTransform_.transform_.scale = { scale, scale, scale };

		// 終わったら消える
		if (timer_ >= activeTime_) {
			collider_.SetActive(false);
			Destroy();
		}
		break;
	}
	}

	// 更新処理
	modelComponent_.Update();
	indicator_.Update();
}

void Explosion::Draw() {
	if (state_ == State::kExplode) {
		modelComponent_.DrawRaytracing(renderQueue_);
	}
	indicator_.Draw(renderQueue_);
}
