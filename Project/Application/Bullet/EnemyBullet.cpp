#include "pch.h"
#include "EnemyBullet.h"
#include "FPSCounter.h"
#include "Application/CollisionConfig.h"
#include "Application/Player/Player.h"
#include "Application/Boss/BossUtility.h"
#include "Application/Effect/GameEffect.h"

using namespace GameEngine;

EnemyBullet::EnemyBullet(GameEngine::Model* model, const Player* target, const Desc& desc) : modelComponent_(model) {

	target_ = target;
	desc_ = desc;
	direction_ = desc.direction;
	waitTimer_ = desc.waitTime;
	lifeTimer_ = desc.lifeTime;
	homingTimer_ = desc.homingTime;

	// 大きさ・回転・位置
	float rotateY = BossUtility::DirectionToRotateY(direction_);
	modelComponent_.worldTransform_.Initialize({ {desc.scale,desc.scale,desc.scale},{0.0f,rotateY,0.0f},desc.position });
	modelComponent_.materialData_->color = { 1.0f,0.24f,0.94f,1.0f };

	// 当たり判定（プレイヤーにだけ当たる）
	collider_.SetRadius(desc.scale);
	collider_.SetWorldPosition(desc.position);
	collider_.SetCollisionAttribute(kCollisionAttributeEnemyAttack);
	collider_.SetCollisionMask(kCollisionAttributePlayer);

	UserData userData;
	userData.typeID = static_cast<uint32_t>(CollisionTypeID::kEnemyBullet);
	userData.object = this;
	collider_.SetUserData(userData);

	collider_.SetOnCollisionEnterCallback([this](const CollisionResult& result) {
		OnCollision(result);
	});

	// 待ち時間がなければすぐ撃つ
	if (waitTimer_ <= 0.0f) {
		Release();
	}
}

EnemyBullet::~EnemyBullet() {
	// 軌跡を止める（出ている粒は自然に消える）
	GameEffect::Stop(trailEffect_);
}

void EnemyBullet::Initialize() {

}

void EnemyBullet::Update() {
	// ムービーに入る時は消える
	if (MovieCleanup::IsRequested(cleanupCount_)) {
		Destroy();
		return;
	}

	float deltaTime = FpsCounter::GetGameDeltaTime();
	Vector3& pos = modelComponent_.worldTransform_.transform_.translate;

	// 発射前はその場で待つ
	if (!isReleased_) {
		waitTimer_ -= deltaTime;
		if (waitTimer_ <= 0.0f) {
			Release();
		}
	} else {
		// 追尾
		Homing(deltaTime);

		// 進む
		pos += direction_ * (desc_.speed * deltaTime);

		// 寿命が切れたら消える
		lifeTimer_ -= deltaTime;
		if (lifeTimer_ <= 0.0f) {
			Destroy();
		}
	}

	// 進む方向を向かせる
	modelComponent_.worldTransform_.transform_.rotate.y = BossUtility::DirectionToRotateY(direction_);

	// 当たり判定を合わせる
	collider_.SetWorldPosition(pos);

	// 軌跡
	GameEffect::UpdateLoop(trailEffect_, "EnemyBulletTrail", true, pos);

	// 更新処理
	modelComponent_.Update();
}

void EnemyBullet::Draw() {
	modelComponent_.DrawRaytracing(renderQueue_);
}

void EnemyBullet::Release() {
	isReleased_ = true;

	// 撃つ瞬間にプレイヤーの方を向く
	if (desc_.isAimOnRelease && target_) {
		direction_ = BossUtility::DirectionXZ(modelComponent_.worldTransform_.transform_.translate, target_->GetPos(), direction_);
	}
}

void EnemyBullet::Homing(float deltaTime) {
	// 追尾しない弾
	if (!target_ || desc_.homingTurnSpeed <= 0.0f || homingTimer_ <= 0.0f) {
		return;
	}
	homingTimer_ -= deltaTime;

	// ガチガチに追わないように、曲がれる量に上限をつける
	Vector3 toTarget = BossUtility::DirectionXZ(modelComponent_.worldTransform_.transform_.translate, target_->GetPos(), direction_);
	direction_ = BossUtility::RotateTowardsXZ(direction_, toTarget, desc_.homingTurnSpeed * deltaTime);
}

void EnemyBullet::OnCollision(const GameEngine::CollisionResult& result) {
	// プレイヤーに当たったら消える
	if (result.userData.typeID == static_cast<uint32_t>(CollisionTypeID::kPlayer)) {
		collider_.SetActive(false);
		Destroy();
	}
}
