#include "pch.h"
#include "Mine.h"
#include "FPSCounter.h"
#include "Application/Boss/BossUtility.h"

using namespace GameEngine;

Mine::Mine(const BossModels& models, const Vector3& position, const Param& param) :
	mineModel_(models.mine), explosionModel_(models.sphere), indicator_(models.rangeCircle, models.rangeRect) {

	param_ = param;
	position_ = position;

	// 地雷は平べったくして地面に置く
	mineModel_.worldTransform_.Initialize({ {param_.scale, param_.scale * 0.3f, param_.scale},{0.0f,0.0f,0.0f},position_ });
	mineModel_.materialData_->color = armingColor_;

	// 爆発は最初は小さくしておく
	explosionModel_.worldTransform_.Initialize({ {0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f},position_ });
	explosionModel_.materialData_->color = explosionColor_;

	// 当たり判定（プレイヤーにだけ反応する）
	collider_.SetWorldPosition(position_);
	collider_.SetCollisionAttribute(kCollisionAttributeEnemyAttack);
	collider_.SetCollisionMask(kCollisionAttributePlayer);
	collider_.SetOnCollisionEnterCallback([this](const CollisionResult& result) {
		OnCollision(result);
	});
	SetColliderType(CollisionTypeID::kMine, param_.triggerRadius);
	// 作動するまでは反応しない
	collider_.SetActive(false);

	indicator_.groundHeight_ = position_.y;
}

void Mine::Initialize() {

}

void Mine::Update() {
	float deltaTime = FpsCounter::GetGameDeltaTime();
	timer_ += deltaTime;
	lifeTimer_ += deltaTime;

	switch (state_) {
	case State::kArming:
		// 時間が経ったら作動
		if (timer_ >= param_.armTime) {
			ChangeState(State::kArmed);
		}
		break;

	case State::kArmed:
		// 置かれてから時間が経ちすぎたら勝手に爆発する
		if (lifeTimer_ >= param_.lifeTime) {
			ChangeState(State::kFuse);
		}
		break;

	case State::kFuse:
		// 爆発の予兆
		indicator_.SetProgress(timer_ / param_.fuseTime);

		// ピカピカ点滅させる
		mineModel_.materialData_->color = (static_cast<int>(timer_ * 12.0f) % 2 == 0) ? armedColor_ : explosionColor_;

		if (timer_ >= param_.fuseTime) {
			ChangeState(State::kExplode);
		}
		break;

	case State::kExplode:
	{
		// 一気に膨らむ
		float t = BossUtility::EaseOutCubic(timer_ / param_.explosionActiveTime);
		float scale = param_.explosionRadius * t;
		explosionModel_.worldTransform_.transform_.scale = { scale, scale, scale };

		// 終わったら消える
		if (timer_ >= param_.explosionActiveTime) {
			collider_.SetActive(false);
			Destroy();
		}
		break;
	}
	}

	// 更新処理
	mineModel_.Update();
	explosionModel_.Update();
	indicator_.Update();
}

void Mine::Draw() {
	if (state_ == State::kExplode) {
		explosionModel_.DrawRaytracing(renderQueue_);
	} else {
		mineModel_.DrawRaytracing(renderQueue_);
	}
	indicator_.Draw(renderQueue_);
}

void Mine::ChangeState(State state) {
	state_ = state;
	timer_ = 0.0f;

	switch (state_) {
	case State::kArmed:
		// 踏まれるのを待つ
		mineModel_.materialData_->color = armedColor_;
		collider_.SetActive(true);
		break;

	case State::kFuse:
		// 感知はもういらない
		collider_.SetActive(false);
		// 爆発範囲を出す
		indicator_.SetCircle(position_, param_.explosionRadius);
		indicator_.SetProgress(0.0f);
		indicator_.Show();
		break;

	case State::kExplode:
		indicator_.Hide();
		// 当たり判定を爆発用に変える
		SetColliderType(CollisionTypeID::kBossAttack, param_.explosionRadius);
		collider_.SetActive(true);
		break;

	default:
		break;
	}
}

void Mine::OnCollision(const GameEngine::CollisionResult& result) {
	// 作動中にプレイヤーが踏んだら爆発までのカウント開始
	if (state_ == State::kArmed && result.userData.typeID == static_cast<uint32_t>(CollisionTypeID::kPlayer)) {
		ChangeState(State::kFuse);
	}
}

void Mine::SetColliderType(CollisionTypeID typeID, float radius) {
	collider_.SetRadius(radius);

	UserData userData;
	userData.typeID = static_cast<uint32_t>(typeID);
	userData.object = this;
	collider_.SetUserData(userData);
}
