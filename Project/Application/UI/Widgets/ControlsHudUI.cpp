#include "pch.h"
#include "ControlsHudUI.h"
#include "Application/Common/UiFade.h"

#include <Windows.h>
#include <Xinput.h>

using namespace GameEngine;

ControlsHudUI::ControlsHudUI(uint32_t padTexture, uint32_t keyboardTexture) {
	// パラメータ機能
	debugParame_ = std::make_unique<DebugParameter>("ControlsHud");
	int index = 0;
	debugParame_->Register("Position", position_, index++);
	debugParame_->Register("Scale", scale_, index++);
	debugParame_->Register("Alpha", alpha_, index++);
	debugParame_->Apply();

	// 右下を基準にして、画像全体を使う
	pad_ = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, padTextureSize_, Vector2{ 1.0f,1.0f });
	pad_->textureHandle_ = padTexture;
	keyboard_ = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, keyboardTextureSize_, Vector2{ 1.0f,1.0f });
	keyboard_->textureHandle_ = keyboardTexture;
}

void ControlsHudUI::Initialize() {

}

void ControlsHudUI::Update() {
	debugParame_->ApplyIfDirty();

	// パッドがつながっているかで出す絵を変える
	isPad_ = IsPadConnected();

	// ムービー中は消して、終わったらフェードインする（ほかのUIと同じ濃さ）
	float alpha = alpha_ * UiFade::GetAlpha() * extraAlpha_;
	currentAlpha_ = alpha;
	SetSprite(pad_.get(), padTextureSize_, alpha);
	SetSprite(keyboard_.get(), keyboardTextureSize_, alpha);
}

void ControlsHudUI::Draw() {
	// ムービー中やブレイクの演出中は出さない
	if (currentAlpha_ <= 0.0f) { return; }

	if (isPad_) {
		renderQueue_->SubmitSprite(pad_.get());
	} else {
		renderQueue_->SubmitSprite(keyboard_.get());
	}
}

bool ControlsHudUI::IsPadConnected() const {
	XINPUT_STATE state{};
	return XInputGetState(0, &state) == ERROR_SUCCESS;
}

void ControlsHudUI::SetSprite(GameEngine::Sprite* sprite, const Vector2& textureSize, float alpha) {
	sprite->position_ = position_;
	sprite->size_ = { textureSize.x * scale_, textureSize.y * scale_ };
	sprite->color_ = { 1.0f,1.0f,1.0f,alpha };
	sprite->Update();
}
