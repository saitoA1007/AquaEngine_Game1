#include "pch.h"
#include "ShockWave.h"
#include "FPSCounter.h"
#include "Application/CollisionConfig.h"
#include "Application/Camera/CameraShake.h"
#include "Application/Effect/GameEffect.h"
#include "ParticleBehavior.h"

using namespace GameEngine;

ShockWave::ShockWave(const BossModels& models, const Vector3& center, float maxRadius, float speed, float height, float shakeStrength, GameEngine::ParticleBehavior* fire) :
	modelComponent_(models.sphere) {

	center_ = center;
	maxRadius_ = maxRadius;
	speed_ = speed;
	height_ = height;
	shakeStrength_ = shakeStrength;
	fire_ = fire;

	// 地面をえぐるリング（当たり判定と同じ速さで広がる）
	GameEffect::Play("ShockWaveRing", center_);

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
	// ムービーに入る時は消える
	if (MovieCleanup::IsRequested(cleanupCount_)) {
		Destroy();
		return;
	}

	float deltaTime = FpsCounter::GetGameDeltaTime();

	// 広がる
	radius_ += speed_ * deltaTime;

	// 広がっている間は揺らす（広がるにつれて弱くする）
	float shakeRate = (maxRadius_ > 0.0f) ? 1.0f - radius_ / maxRadius_ : 0.0f;
	CameraShake::Add(shakeStrength_ * shakeRate, 0.1f);

	// 平べったい円にする
	modelComponent_.worldTransform_.transform_.scale = { radius_, height_, radius_ };
	collider_.SetRadius(radius_);

	// 広がる球の表面から炎を出し続ける
	if (fire_) {
		fire_->SetEmitterPos(center_);
		fire_->SetShapeEmit(radius_);
		fire_->SetEmitting(true);
	}

	// 広がりきったら消える
	if (radius_ >= maxRadius_) {
		if (fire_) {
			fire_->SetEmitting(false);
		}
		collider_.SetActive(false);
		Destroy();
	}

	// 更新処理
	modelComponent_.Update();
}

ShockWave::~ShockWave() {
	// 途中で消えた時も炎を止める（出ている粒は自然に消える）
	if (fire_) {
		fire_->SetEmitting(false);
	}
}

void ShockWave::Draw() {
	// 見た目はエフェクト（炎とリング）で出すので、モデルは描かない
}
