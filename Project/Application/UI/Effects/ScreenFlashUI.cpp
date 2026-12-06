#include "pch.h"
#include "ScreenFlashUI.h"
#include "Application/Boss/Boss.h"

using namespace GameEngine;

ScreenFlashUI::ScreenFlashUI(const Boss* boss, uint32_t texture) {
	boss_ = boss;

	// 白い画像を画面いっぱいに広げる
	sprite_.textureHandle_ = texture;
	sprite_.position_ = { 0.0f,0.0f };
	sprite_.size_ = { screenWidth_, screenHeight_ };
	sprite_.color_ = { 1.0f,1.0f,1.0f,0.0f };

	// 暗転は同じ白い画像を黒くして使う
	fadeSprite_.textureHandle_ = texture;
	fadeSprite_.position_ = { 0.0f,0.0f };
	fadeSprite_.size_ = { screenWidth_, screenHeight_ };
	fadeSprite_.color_ = { 0.0f,0.0f,0.0f,0.0f };
}

void ScreenFlashUI::Initialize() {

}

void ScreenFlashUI::Update() {
	// 濃さはボスの死亡演出に合わせる
	float rate = boss_ ? boss_->GetDeathFlashRate() : 0.0f;
	sprite_.color_ = { 1.0f,1.0f,1.0f,rate };
	sprite_.Update();

	// 暗転の濃さもボスに合わせる
	float fadeRate = boss_ ? boss_->GetScreenFadeRate() : 0.0f;
	fadeSprite_.color_ = { 0.0f,0.0f,0.0f,fadeRate };
	fadeSprite_.Update();
}

void ScreenFlashUI::Draw() {
	// 暗転（暗くない時は描画しない）
	if (fadeSprite_.color_.w > 0.0f) {
		renderQueue_->SubmitSprite(&fadeSprite_);
	}
	// 閃光（光っていない時は描画しない）
	if (sprite_.color_.w > 0.0f) {
		renderQueue_->SubmitSprite(&sprite_);
	}
}
