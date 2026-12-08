#include "pch.h"
#include "SealStone.h"
#include "Application/CollisionConfig.h"
#include "Application/Effect/GameEffect.h"
#include "Application/Effect/GameSound.h"

#include <algorithm>

using namespace GameEngine;

SealStone::SealStone(GameEngine::Model* model, GameEngine::Model* iceModel) : modelComponent_(model), iceComponent_(iceModel) {

	// パラメータ機能
	int index = 0;
	debugParame_ = std::make_unique<DebugParameter>("SealStone");
	debugParame_->Register("Position", position_, index++);
	debugParame_->Register("Scale", scale_, index++);
	debugParame_->Register("HitsToFreeze", hitsToFreeze_, index++);
	debugParame_->Register("ColliderRadius", colliderRadius_, index++);
	debugParame_->Register("ColliderHeight", colliderHeight_, index++);
	debugParame_->Register("RushRadius", rushRadius_, index++);
	debugParame_->Register("RushHeight", rushHeight_, index++);
	debugParame_->Register("IceScale", iceScale_, index++);
	debugParame_->Register("GaugeHeight", gaugeHeight_, index++);
	debugParame_->Apply();

	// 位置・回転・大きさ
	modelComponent_.worldTransform_.Initialize({ {scale_,scale_,scale_},{0.0f,0.0f,0.0f},position_ });
	iceComponent_.worldTransform_.Initialize({ {scale_,scale_,scale_},{0.0f,0.0f,0.0f},position_ });

	// 氷のマテリアルでレイトレ描画する
	iceComponent_.SetBufferMaterial(0, iceMaterial_.GetMaterialSrvIndex());
	iceComponent_.SetHitGroup(1);
	iceComponent_.SetInstanceMask(static_cast<uint32_t>(RayInstanceMask::kRayMaskIce));

	// 弾を受ける当たり判定（プレイヤーの弾にだけ当たる）
	collider_.SetCollisionAttribute(kCollisionAttributeEnemy);
	collider_.SetCollisionMask(kCollisionAttributePlayer);
	UserData userData;
	userData.typeID = static_cast<uint32_t>(CollisionTypeID::kSealStone);
	userData.object = this;
	collider_.SetUserData(userData);
	collider_.SetOnCollisionEnterCallback([this](const CollisionResult& result) {
		OnCollision(result);
	});
}

SealStone::~SealStone() {
	// 冷気を止める（出ている粒は自然に消える）
	GameEffect::Stop(frostEffect_);
}

void SealStone::Initialize() {

}

void SealStone::Update() {
	debugParame_->ApplyIfDirty();

	// 位置と大きさ（エディタで変えてもすぐ反映される）
	modelComponent_.worldTransform_.transform_.translate = position_;
	modelComponent_.worldTransform_.transform_.scale = { scale_,scale_,scale_ };
	float iceSize = scale_ * iceScale_;
	iceComponent_.worldTransform_.transform_.translate = position_;
	iceComponent_.worldTransform_.transform_.scale = { iceSize,iceSize,iceSize };

	// 当たり判定を合わせる（隠している間と、砕けた後は受けない）
	collider_.SetRadius(colliderRadius_ * scale_);
	collider_.SetWorldPosition({ position_.x, position_.y + colliderHeight_ * scale_, position_.z });
	collider_.SetActive(isVisible_ && !isBroken_);

	// 凍っている間は冷気
	GameEffect::UpdateLoop(frostEffect_, "FrostMist", isVisible_ && isFrozen_ && !isBroken_, { position_.x, position_.y + colliderHeight_ * scale_, position_.z });

	// 更新処理
	modelComponent_.Update();
	iceComponent_.Update();
}

void SealStone::Draw() {
	// 隠している間と、砕けた後は描かない
	if (!isVisible_ || isBroken_) { return; }

	modelComponent_.DrawRaytracing(renderQueue_);
	if (isFrozen_) {
		iceComponent_.DrawRaytracing(renderQueue_);
	}
}

bool SealStone::CanRush() const {
	return isVisible_ && isFrozen_ && !isBroken_;
}

Vector3 SealStone::GetRushPosition() const {
	return { position_.x, position_.y + rushHeight_, position_.z };
}

void SealStone::OnRushHit() {
	if (!CanRush()) { return; }

	// 砕ける
	isBroken_ = true;
	collider_.SetActive(false);
	GameEffect::Stop(frostEffect_);
	GameEffect::Play("BossIceBreak", { position_.x, position_.y + colliderHeight_ * scale_, position_.z });
	GameSound::Play("bossIceBreak");
	GameSound::Play("bossIceBreak_Ring");
}

float SealStone::GetFreezeRate() const {
	if (isFrozen_) { return 1.0f; }
	if (hitsToFreeze_ <= 0) { return 1.0f; }
	return (std::min)(static_cast<float>(hitCount_) / static_cast<float>(hitsToFreeze_), 1.0f);
}

Vector3 SealStone::GetGaugePos() const {
	return { position_.x, position_.y + gaugeHeight_ * scale_, position_.z };
}

void SealStone::SetVisible(bool isVisible) {
	isVisible_ = isVisible;
	if (!isVisible_) {
		collider_.SetActive(false);
		GameEffect::Stop(frostEffect_);
	}
}

void SealStone::OnCollision(const GameEngine::CollisionResult& result) {
	// プレイヤーの弾だけ
	if (result.userData.typeID != static_cast<uint32_t>(CollisionTypeID::kPlayerBullet)) { return; }
	if (isFrozen_ || isBroken_) { return; }

	// 決まった数当てたら凍る（凍ったら解けない）
	hitCount_++;
	if (hitCount_ >= hitsToFreeze_) {
		isFrozen_ = true;
		GameSound::Play("bossFreeze");
	}
}
