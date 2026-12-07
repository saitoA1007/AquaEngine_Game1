#include "pch.h"
#include "PlayerHpUI.h"
#include "FPSCounter.h"
#include "Application/Common/UiFade.h"
#include "Application/Common/GamePause.h"

#include <cmath>
#include <algorithm>

using namespace GameEngine;

PlayerHpUI::PlayerHpUI(uint32_t faceTexture, uint32_t digitTexture) {
	// パラメータ機能
	debugParame_ = std::make_unique<DebugParameter>("PlayerHpUI");
	int index = 0;
	debugParame_->Register("Position", facePosition_, index++, "Face");
	debugParame_->Register("Size", faceSize_, index++, "Face");
	index = 0;
	debugParame_->Register("Position", crossPosition_, index++, "Cross");
	debugParame_->Register("Size", crossSize_, index++, "Cross");
	index = 0;
	debugParame_->Register("Position", numberPosition_, index++, "Number");
	debugParame_->Register("Size", numberSize_, index++, "Number");
	debugParame_->Register("Spacing", numberSpacing_, index++, "Number");
	index = 0;
	debugParame_->Register("BlinkTime", blinkTime_, index++, "Blink");
	debugParame_->Register("BlinkSpeed", blinkSpeed_, index++, "Blink");
	debugParame_->Apply();

	// 顔は画像全体を使う（中心が基準）
	face_ = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, faceSize_, Vector2{ 0.5f,0.5f });
	face_->textureHandle_ = faceTexture;

	// ×と数字は帯から1文字分を切り出して使う
	cross_ = CreateCell(digitTexture);
	digits_[0] = CreateCell(digitTexture);
	digits_[1] = CreateCell(digitTexture);
	SetCell(cross_.get(), 0);
}

void PlayerHpUI::Initialize() {

}

void PlayerHpUI::SetCurrentHp(int32_t hp) {
	hp = (std::max)(hp, 0);

	// 減った時だけ点滅させる（最初に設定した時はしない）
	if (isHpSet_ && hp < currentHp_) {
		blinkTimer_ = blinkTime_;
	}
	currentHp_ = hp;
	isHpSet_ = true;
}

void PlayerHpUI::Update() {
	debugParame_->ApplyIfDirty();

	// 点滅の時間を進める（スローでも同じ速さで点滅するように実時間）
	if (blinkTimer_ > 0.0f && !GamePause::IsPaused()) {
		blinkTimer_ -= FpsCounter::GetDeltaTime();
	}

	// ムービー中は消して、終わったらフェードインする（ほかのUIと同じ濃さ）
	float alpha = UiFade::GetAlpha() * extraAlpha_;
	currentAlpha_ = alpha;

	// 点滅中は数字を消したり出したりする
	float numberAlpha = alpha;
	if (blinkTimer_ > 0.0f) {
		bool isOn = std::fmod(blinkTimer_ * blinkSpeed_, 1.0f) < 0.5f;
		numberAlpha = isOn ? alpha : 0.0f;
	}

	// 顔と×
	SetSprite(face_.get(), facePosition_, faceSize_, alpha);
	SetSprite(cross_.get(), crossPosition_, crossSize_, alpha);

	// 数字（10以上なら二桁）
	int32_t hp = (std::min)(currentHp_, 99);
	isTensVisible_ = hp >= 10;
	if (isTensVisible_) {
		SetCell(digits_[0].get(), 1 + hp / 10);
		SetCell(digits_[1].get(), 1 + hp % 10);
		SetSprite(digits_[0].get(), numberPosition_, numberSize_, numberAlpha);
		SetSprite(digits_[1].get(), { numberPosition_.x + numberSpacing_, numberPosition_.y }, numberSize_, numberAlpha);
	} else {
		SetCell(digits_[1].get(), 1 + hp);
		SetSprite(digits_[1].get(), numberPosition_, numberSize_, numberAlpha);
	}
}

void PlayerHpUI::Draw() {
	// ムービー中やブレイクの演出中は出さない
	if (currentAlpha_ <= 0.0f) { return; }

	renderQueue_->SubmitSprite(face_.get());
	renderQueue_->SubmitSprite(cross_.get());
	if (isTensVisible_) {
		renderQueue_->SubmitSprite(digits_[0].get());
	}
	renderQueue_->SubmitSprite(digits_[1].get());
}

std::unique_ptr<GameEngine::Sprite> PlayerHpUI::CreateCell(uint32_t texture) {
	// 中心を基準にして、帯の左端の1文字分だけ切り出して使う
	Vector2 textureSize = { cellSize_.x * static_cast<float>(cellCount_), cellSize_.y };
	auto sprite = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, cellSize_, Vector2{ 0.5f,0.5f }, Vector4{ 1.0f,1.0f,1.0f,1.0f },
		Vector2{ 0.0f,0.0f }, cellSize_, textureSize);
	sprite->textureHandle_ = texture;
	return sprite;
}

void PlayerHpUI::SetCell(GameEngine::Sprite* sprite, int32_t cell) {
	// 作った時は左端の文字を切り出しているので、選んだ文字の分だけUVをずらす
	cell = (std::clamp)(cell, 0, cellCount_ - 1);
	float offsetU = static_cast<float>(cell) / static_cast<float>(cellCount_);
	sprite->SetUvMatrix({ { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ offsetU,0.0f,0.0f } });
}

void PlayerHpUI::SetSprite(GameEngine::Sprite* sprite, const Vector2& center, const Vector2& size, float alpha) {
	sprite->position_ = center;
	sprite->size_ = size;
	sprite->color_ = { 1.0f,1.0f,1.0f,alpha };
	sprite->Update();
}
