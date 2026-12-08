#include "pch.h"
#include "IcePillar.h"
#include "FPSCounter.h"
#include "Application/CollisionConfig.h"
#include "Application/Camera/CameraShake.h"
#include "Application/Boss/BossUtility.h"
#include "Application/Effect/GameEffect.h"
#include "Application/Effect/GameSound.h"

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
	// 投げられて飛んでいる時は、プレイヤーに当たったら砕ける
	landingCollider_.SetOnCollisionEnterCallback([this](const CollisionResult&) {
		if (state_ == State::kThrown) {
			Break();
		}
	});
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

	case State::kPulled:
	{
		// 地面から浮き上がって、持たれる位置へ（着いたらそこに付いていく）
		float t = (pullTime_ > 0.0f) ? BossUtility::Clamp01(stateTimer_ / pullTime_) : 1.0f;
		pos = BossUtility::Lerp(pullStartPos_, holdPos_, BossUtility::EaseOutCubic(t));
		break;
	}

	case State::kThrown:
	{
		// まっすぐ飛ぶ
		float move = throwSpeed_ * deltaTime;
		pos += throwDir_ * move;
		throwMoved_ += move;

		// 地面に当たるか、遠くまで飛んだら砕ける
		if (GetThrownCenter().y <= param_->groundHeight || throwMoved_ >= param_->throwMaxDistance) {
			Break();
		}
		// 柱の先が壁に着いたら砕ける
		else if (BossUtility::DistanceXZ(GetThrownTipPos(), wallCenter_) >= wallRadius_) {
			Break();
		}
		break;
	}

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
	modelComponent_.worldTransform_.transform_.rotate = { rotateX_,rotateY_,0.0f };
	modelComponent_.Update();
	iceComponent_.worldTransform_.transform_ = modelComponent_.worldTransform_.transform_;
	float iceScale = scale * param_->iceScale;
	iceComponent_.worldTransform_.transform_.scale = { iceScale * widthScale,iceScale * heightScale,iceScale * widthScale };
	iceComponent_.Update();
	indicator_.Update();

	// 凍っている間は冷気
	GameEffect::UpdateLoop(frostEffect_, "FrostMist", IsFrozen(), GetCenter());

	// 当たり判定を合わせる
	bodyCollider_.SetRadius(param_->colliderRadius * param_->scale * param_->widthScale);
	bodyCollider_.SetWorldPosition(GetColliderPos());
	landingCollider_.SetRadius(param_->landingRadius);
	landingCollider_.SetWorldPosition(GetCenter());
	// 投げられている間は、飛んでいる柱の真ん中で当たる
	if (state_ == State::kThrown) {
		landingCollider_.SetRadius(param_->throwHitRadius);
		landingCollider_.SetWorldPosition(GetThrownCenter());
	}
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
	rotateX_ = 0.0f;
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

void IcePillar::PlaceStanding(const Vector3& groundPos) {
	// 落とす時と同じように中身を初期化してから、刺さった状態にする
	StartDrop(groundPos, 0.0f);
	modelComponent_.worldTransform_.transform_.translate = groundPos_;
	state_ = State::kStanding;
	stateTimer_ = 0.0f;

	// 弾は受けるが、刺さった時のダメージは出さない
	bodyCollider_.SetActive(true);
	landingCollider_.SetActive(false);
}

void IcePillar::Break() {
	// 落ちる前なら、そのまま消す
	if (IsDropping()) {
		state_ = State::kNone;
		indicator_.Hide();
		landingCollider_.SetActive(false);
		return;
	}

	// 持たれている・投げられている時も砕ける
	if (state_ == State::kPulled || state_ == State::kThrown) {
		Vector3 center = (state_ == State::kThrown) ? GetThrownCenter() : GetCenter();
		GameEffect::Play("PillarBreak", center);
		if (state_ == State::kThrown) {
			CameraShake::Add(param_->throwBreakShake, param_->throwBreakShakeTime);
			GameSound::Play("pillarCrash");
		} else {
			GameSound::Play("icePillarBreak");
		}
		state_ = State::kBreaking;
		stateTimer_ = 0.0f;
		bodyCollider_.SetActive(false);
		landingCollider_.SetActive(false);
		return;
	}

	if (state_ != State::kStanding) { return; }
	GameEffect::Play("PillarBreak", GetCenter());
	GameSound::Play("icePillarBreak");
	state_ = State::kBreaking;
	stateTimer_ = 0.0f;
	isFrozen_ = false;
	bodyCollider_.SetActive(false);
	landingCollider_.SetActive(false);
}

void IcePillar::Clear() {
	// 何も出さずに、使われていない状態に戻す
	state_ = State::kNone;
	stateTimer_ = 0.0f;
	isFrozen_ = false;
	hitCount_ = 0;
	thawTimer_ = 0.0f;
	indicator_.Hide();
	bodyCollider_.SetActive(false);
	landingCollider_.SetActive(false);
}

void IcePillar::StartPull(const Vector3& holdPos, float pullTime) {
	if (!CanPull()) { return; }
	state_ = State::kPulled;
	stateTimer_ = 0.0f;
	pullStartPos_ = modelComponent_.worldTransform_.transform_.translate;
	holdPos_ = holdPos;
	pullTime_ = pullTime;
	GameSound::Play("pillarLift");
	// 持たれている間は弾も受けない
	bodyCollider_.SetActive(false);
	landingCollider_.SetActive(false);
}

void IcePillar::MoveHoldPos(const Vector3& holdPos, float moveTime) {
	if (state_ != State::kPulled) { return; }
	// 今いる位置から、新しい位置へ動き直す
	stateTimer_ = 0.0f;
	pullStartPos_ = modelComponent_.worldTransform_.transform_.translate;
	holdPos_ = holdPos;
	pullTime_ = moveTime;
}

void IcePillar::SetAim(const Vector3& dir, float tiltRate) {
	if (state_ != State::kPulled) { return; }
	rotateY_ = BossUtility::DirectionToRotateY(dir);
	rotateX_ = param_->throwPitch * tiltRate;
}

void IcePillar::Throw(const Vector3& dir, float speed, const Vector3& wallCenter, float wallRadius) {
	if (state_ != State::kPulled) { return; }
	state_ = State::kThrown;
	stateTimer_ = 0.0f;
	throwDir_ = dir;
	throwSpeed_ = speed;
	throwMoved_ = 0.0f;
	wallCenter_ = wallCenter;
	wallRadius_ = wallRadius;

	// 柱の先を飛ぶ向きへ向ける
	rotateY_ = BossUtility::DirectionToRotateY(dir);
	rotateX_ = param_->throwPitch;

	// 飛んでいる間はプレイヤーに当たる
	landingCollider_.SetActive(true);
	GameSound::Play("pillarThrow");
}

Vector3 IcePillar::GetThrownCenter() const {
	// 根元から、飛ぶ向きに柱の半分だけ進んだ所
	const Vector3& pos = modelComponent_.worldTransform_.transform_.translate;
	float halfLength = param_->centerHeight * param_->scale * param_->heightScale;
	return pos + throwDir_ * halfLength;
}

Vector3 IcePillar::GetThrownTipPos() const {
	// 根元から、飛ぶ向きに柱の長さだけ進んだ所
	const Vector3& pos = modelComponent_.worldTransform_.transform_.translate;
	float length = param_->modelHeight * param_->scale * param_->heightScale;
	return pos + throwDir_ * length;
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
		GameSound::Play("pillarFreeze");
	}
}

void IcePillar::Land() {
	state_ = State::kStanding;
	stateTimer_ = 0.0f;
	indicator_.Hide();

	// 刺さった時の揺れ（同じ時に何本刺さっても、揺れは1回分）
	CameraShake::Add(param_->landShake, param_->landShakeTime);
	// 根元から砂埃
	GameEffect::Play("PillarLandDust", groundPos_);
	GameSound::Play("pillarLand");

	// 弾を受けられるようにして、刺さった瞬間だけダメージを出す
	bodyCollider_.SetActive(true);
	landingCollider_.SetActive(true);
}
