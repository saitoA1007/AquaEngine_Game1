#include "pch.h"
#include "Mine.h"
#include "FPSCounter.h"
#include "Application/Boss/BossUtility.h"
#include "Application/Effect/GameEffect.h"
#include "Application/Effect/GameSound.h"

#include <algorithm>

using namespace GameEngine;

Mine::Mine(const BossModels& models, const Vector3& startPosition, const Vector3& landingPosition, const Param& param) :
	mineModel_(models.mine), explosionModel_(models.sphere), indicator_(models.rangeCircle, models.rangeRect) {

	param_ = param;
	position_ = landingPosition;
	startPosition_ = startPosition;

	// 地雷は平べったくして、最初は投げた位置に置く
	mineModel_.worldTransform_.Initialize({ {param_.scale, param_.scale, param_.scale},{0.0f,0.0f,0.0f},startPosition_ });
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

	// 着地点を予告する
	indicator_.SetCircle(position_, param_.explosionRadius * param_.landingMarkerRatio);
	indicator_.SetProgress(0.0f);
	indicator_.Show();

	// 作られたフレームは更新より先に描かれることがあるので、ここで一度位置を反映しておく
	// （しないと、予告の円や地雷がステージの真ん中に元の大きさで出てしまう）
	mineModel_.Update();
	explosionModel_.Update();
	indicator_.Update();
}

Mine::~Mine() {
	// 軌跡を止める（出ている粒は自然に消える）
	GameEffect::Stop(trailEffect_);
}

void Mine::Initialize() {

}

void Mine::Update() {
	// ムービーに入る時は消える
	if (MovieCleanup::IsRequested(cleanupCount_)) {
		Destroy();
		return;
	}

	float deltaTime = FpsCounter::GetGameDeltaTime();
	timer_ += deltaTime;
	lifeTimer_ += deltaTime;

	// 投げられている間は軌跡
	GameEffect::UpdateLoop(trailEffect_, "MineTrail", state_ == State::kFlying, mineModel_.worldTransform_.transform_.translate);

	switch (state_) {
	case State::kFlying:
		UpdateFlying();
		break;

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
	// 爆発の見た目はエフェクト（炎・リング・閃光）で出すので、爆発のモデルは描かない
	if (state_ != State::kExplode) {
		mineModel_.DrawRaytracing(renderQueue_);
	}
	indicator_.Draw(renderQueue_);
}

void Mine::UpdateFlying() {
	Vector3& pos = mineModel_.worldTransform_.transform_.translate;

	// 着地までの進み具合
	float t = (param_.flightTime > 0.0f) ? timer_ / param_.flightTime : 1.0f;
	t = BossUtility::Clamp01(t);

	// 横はまっすぐ、高さは山なり（真ん中で一番高い）
	Vector3 flat = BossUtility::Lerp(startPosition_, position_, t);
	float top = (std::max)(startPosition_.y, position_.y) + param_.arcHeight;
	float baseY = BossUtility::Lerp(startPosition_.y, position_.y, t);
	float arc = 4.0f * t * (1.0f - t);
	pos = { flat.x, baseY + (top - baseY) * arc, flat.z };

	// くるくる回る
	mineModel_.worldTransform_.transform_.rotate.x += param_.spinSpeed * FpsCounter::GetGameDeltaTime();
	mineModel_.worldTransform_.transform_.rotate.z += param_.spinSpeed * 0.7f * FpsCounter::GetGameDeltaTime();

	// 予告が着地に向けて溜まっていく
	indicator_.SetProgress(t);

	// 着地したら地面に置いて作動待ちへ
	if (t >= 1.0f) {
		pos = position_;
		mineModel_.worldTransform_.transform_.rotate = { 0.0f,0.0f,0.0f };
		indicator_.Hide();
		ChangeState(State::kArming);
	}
}

void Mine::ChangeState(State state) {
	state_ = state;
	timer_ = 0.0f;

	switch (state_) {
	case State::kArming:
		// 寿命は着地してから数える
		lifeTimer_ = 0.0f;
		break;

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
		GameSound::Play("mineArm");
		break;

	case State::kExplode:
		indicator_.Hide();
		GameEffect::Play("MineBlast", position_);
		GameSound::Play("mineExplosion");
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
