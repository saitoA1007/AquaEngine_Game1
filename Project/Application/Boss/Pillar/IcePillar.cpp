#include "pch.h"
#include "IcePillar.h"
#include "FPSCounter.h"
#include "Application/CollisionConfig.h"

#include <algorithm>
#include <random>

using namespace GameEngine;

IcePillar::IcePillar(GameEngine::Model* model, GameEngine::Model* circleModel, GameEngine::Model* rectModel, const PillarParam* param) :
	modelComponent_(model), iceComponent_(model), indicator_(circleModel, rectModel) {
	param_ = param;

	// 位置・回転・大きさ
	modelComponent_.worldTransform_.Initialize({ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f} });
	iceComponent_.worldTransform_.Initialize({ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f} });

	// 氷のマテリアルでレイトレ描画する
	iceComponent_.SetBufferMaterial(0, iceMaterial_.GetMaterialSrvIndex());
	iceComponent_.SetHitGroup(1);
	iceComponent_.SetInstanceMask(static_cast<uint32_t>(RayInstanceMask::kRayMaskIce));

	// 弾を受ける当たり判定（プレイヤーの弾にだけ当たる）
	bodyCollider_.SetCollisionAttribute(kCollisionAttributeEnemy);
	bodyCollider_.SetCollisionMask(kCollisionAttributePlayer);
	UserData bodyData;
	bodyData.typeID = static_cast<uint32_t>(CollisionTypeID::kIcePillar);
	bodyData.object = this;
	bodyCollider_.SetUserData(bodyData);
	bodyCollider_.SetOnCollisionEnterCallback([this](const CollisionResult& result) {
		OnCollision(result);
	});
	bodyCollider_.SetActive(false);

	// 刺さった時のダメージ（ボスの攻撃と同じ扱い）
	landingCollider_.SetCollisionAttribute(kCollisionAttributeEnemyAttack);
	landingCollider_.SetCollisionMask(kCollisionAttributePlayer);
	UserData landingData;
	landingData.typeID = static_cast<uint32_t>(CollisionTypeID::kBossAttack);
	landingData.object = this;
	landingCollider_.SetUserData(landingData);
	landingCollider_.SetActive(false);
}

void IcePillar::Initialize() {

}

void IcePillar::Update() {
	if (state_ == State::kNone) { return; }

	float deltaTime = FpsCounter::GetGameDeltaTime();
	stateTimer_ += deltaTime;
	Vector3& pos = modelComponent_.worldTransform_.transform_.translate;
	float scale = param_->scale;
	float heightScale = param_->heightScale;
	float widthScale = param_->widthScale;

	switch (state_) {
	case State::kWarning:
	{
		// 上空で待っておく
		pos = { groundPos_.x, groundPos_.y + param_->dropHeight, groundPos_.z };

		// 予告を出し始めるまで待つ
		if (stateTimer_ < startDelay_) { break; }

		// 落下地点に予告を出す（だんだん溜まっていく）
		float t = (param_->warningTime > 0.0f) ? (stateTimer_ - startDelay_) / param_->warningTime : 1.0f;
		indicator_.groundHeight_ = param_->groundHeight;
		indicator_.SetCircle(groundPos_, param_->landingRadius);
		indicator_.SetProgress((std::min)(t, 1.0f));
		indicator_.Show();

		if (t >= 1.0f) {
			state_ = State::kFalling;
			stateTimer_ = 0.0f;
		}
		break;
	}

	case State::kFalling:
		// すごい速さで落ちてくる
		pos.y -= param_->dropSpeed * deltaTime;
		if (pos.y <= groundPos_.y) {
			pos.y = groundPos_.y;
			Land();
		}
		break;

	case State::kStanding:
		// 刺さった時のダメージは一瞬だけ
		if (stateTimer_ >= param_->landingHitTime) {
			landingCollider_.SetActive(false);
		}

		// 凍っていたら、時間で解ける
		if (isFrozen_) {
			thawTimer_ -= deltaTime;
			if (thawTimer_ <= 0.0f) {
				// 解けたら、また数発当てないと凍らない
				isFrozen_ = false;
				hitCount_ = 0;
			}
		}
		break;

	case State::kBreaking:
	{
		// 縮んで消える
		float t = (param_->breakTime > 0.0f) ? stateTimer_ / param_->breakTime : 1.0f;
		scale *= (1.0f - (std::min)(t, 1.0f));
		if (t >= 1.0f) {
			state_ = State::kNone;
		}
		break;
	}

	default:
		break;
	}

	// 見た目を合わせる
	modelComponent_.worldTransform_.transform_.scale = { scale * widthScale,scale * heightScale,scale * widthScale };
	modelComponent_.worldTransform_.transform_.rotate = { 0.0f,rotateY_,0.0f };
	modelComponent_.Update();
	iceComponent_.worldTransform_.transform_ = modelComponent_.worldTransform_.transform_;
	float iceScale = scale * param_->iceScale;
	iceComponent_.worldTransform_.transform_.scale = { iceScale * widthScale,iceScale * heightScale,iceScale * widthScale };
	iceComponent_.Update();
	indicator_.Update();

	// 当たり判定を合わせる
	bodyCollider_.SetRadius(param_->colliderRadius * param_->scale * param_->widthScale);
	bodyCollider_.SetWorldPosition(GetColliderPos());
	landingCollider_.SetRadius(param_->landingRadius);
	landingCollider_.SetWorldPosition(GetCenter());
}

void IcePillar::Draw() {
	if (state_ == State::kNone) { return; }

	// 予告の間は地面の円だけ
	if (state_ == State::kWarning) {
		indicator_.Draw(renderQueue_);
		return;
	}

	modelComponent_.DrawRaytracing(renderQueue_);
	if (isFrozen_) {
		iceComponent_.DrawRaytracing(renderQueue_);
	}
	if (state_ == State::kFalling) {
		indicator_.Draw(renderQueue_);
	}
}

void IcePillar::StartDrop(const Vector3& groundPos, float startDelay) {
	groundPos_ = groundPos;
	groundPos_.y = param_->groundHeight;
	state_ = State::kWarning;
	stateTimer_ = 0.0f;
	startDelay_ = startDelay;
	indicator_.Hide();
	isFrozen_ = false;
	hitCount_ = 0;
	thawTimer_ = 0.0f;
	bodyCollider_.SetActive(false);
	landingCollider_.SetActive(false);

	// 向きはばらばらにする
	static std::mt19937 randomEngine{ std::random_device{}() };
	std::uniform_real_distribution<float> dist(0.0f, 6.2831853f);
	rotateY_ = dist(randomEngine);
}

void IcePillar::Break() {
	// 落ちる前なら、そのまま消す
	if (IsDropping()) {
		state_ = State::kNone;
		indicator_.Hide();
		landingCollider_.SetActive(false);
		return;
	}

	if (state_ != State::kStanding) { return; }
	state_ = State::kBreaking;
	stateTimer_ = 0.0f;
	isFrozen_ = false;
	bodyCollider_.SetActive(false);
	landingCollider_.SetActive(false);
}

Vector3 IcePillar::GetCenter() const {
	const Vector3& pos = modelComponent_.worldTransform_.transform_.translate;
	return { pos.x, pos.y + param_->centerHeight * param_->scale * param_->heightScale, pos.z };
}

Vector3 IcePillar::GetColliderPos() const {
	const Vector3& pos = modelComponent_.worldTransform_.transform_.translate;
	return { pos.x, pos.y + param_->colliderHeight, pos.z };
}

Vector3 IcePillar::GetTopPos() const {
	const Vector3& pos = modelComponent_.worldTransform_.transform_.translate;
	return { pos.x, pos.y + param_->modelHeight * param_->scale * param_->heightScale, pos.z };
}

float IcePillar::GetFreezeRate() const {
	if (param_->hitsToFreeze <= 0) { return 1.0f; }
	return (std::min)(static_cast<float>(hitCount_) / static_cast<float>(param_->hitsToFreeze), 1.0f);
}

float IcePillar::GetThawRate() const {
	if (param_->thawTime <= 0.0f) { return 0.0f; }
	return (std::clamp)(thawTimer_ / param_->thawTime, 0.0f, 1.0f);
}

void IcePillar::OnCollision(const GameEngine::CollisionResult& result) {
	// プレイヤーの弾だけ
	if (result.userData.typeID != static_cast<uint32_t>(CollisionTypeID::kPlayerBullet)) { return; }
	if (state_ != State::kStanding) { return; }

	// 凍っていたら、解けるまでの時間を満タンに戻す
	if (isFrozen_) {
		thawTimer_ = param_->thawTime;
		return;
	}

	// 決まった数当てたら凍る
	hitCount_++;
	if (hitCount_ >= param_->hitsToFreeze) {
		isFrozen_ = true;
		thawTimer_ = param_->thawTime;
	}
}

void IcePillar::Land() {
	state_ = State::kStanding;
	stateTimer_ = 0.0f;
	indicator_.Hide();

	// 弾を受けられるようにして、刺さった瞬間だけダメージを出す
	bodyCollider_.SetActive(true);
	landingCollider_.SetActive(true);
}
