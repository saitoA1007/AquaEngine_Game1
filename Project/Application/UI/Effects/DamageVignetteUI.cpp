#include "pch.h"
#include "DamageVignetteUI.h"
#include "Application/Player/Player.h"

using namespace GameEngine;

DamageVignetteUI::DamageVignetteUI(const Player* player, uint32_t texture) {
	player_ = player;

	// パラメータ機能
	debugParame_ = std::make_unique<DebugParameter>("DamageVignette");
	int index = 0;
	debugParame_->Register("Color", color_, index++);
	debugParame_->Apply();

	// 画面いっぱいに広げる
	sprite_.textureHandle_ = texture;
	sprite_.position_ = { 0.0f,0.0f };
	sprite_.size_ = { screenWidth_, screenHeight_ };
	sprite_.color_ = { color_.x,color_.y,color_.z,0.0f };
}

void DamageVignetteUI::Initialize() {

}

void DamageVignetteUI::Update() {
	debugParame_->ApplyIfDirty();

	// 濃さはプレイヤーに合わせる
	float rate = player_ ? player_->GetDamageFlashRate() : 0.0f;
	sprite_.color_ = { color_.x,color_.y,color_.z,rate };
	sprite_.Update();
}

void DamageVignetteUI::Draw() {
	// 光っていない時は描画しない
	if (sprite_.color_.w <= 0.0f) { return; }
	renderQueue_->SubmitSprite(&sprite_);
}
