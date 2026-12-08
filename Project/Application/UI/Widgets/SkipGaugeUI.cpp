#include "pch.h"
#include "SkipGaugeUI.h"
#include "FPSCounter.h"

#include <cmath>
#include <algorithm>

using namespace GameEngine;

SkipGaugeUI::SkipGaugeUI(uint32_t ringTexture, uint32_t textTexture) {
	// パラメータ機能
	debugParame_ = std::make_unique<DebugParameter>("SkipGauge");
	int index = 0;
	debugParame_->Register("Position", position_, index++);
	debugParame_->Register("Size", size_, index++);
	debugParame_->Register("BackColor", backColor_, index++);
	debugParame_->Register("FillColor", fillColor_, index++);
	debugParame_->Register("TextOffset", textOffset_, index++);
	debugParame_->Register("TextScale", textScale_, index++);
	debugParame_->Register("TextFadeTime", textFadeTime_, index++);
	debugParame_->Register("TextColor", textColor_, index++);
	debugParame_->Apply();

	// 中心を基準にして、画像の1コマ分だけ切り出して使う
	float textureSize = frameSize_ * static_cast<float>(frameGrid_);
	back_ = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, Vector2{ size_,size_ }, Vector2{ 0.5f,0.5f }, Vector4{ 1.0f,1.0f,1.0f,1.0f },
		Vector2{ 0.0f,0.0f }, Vector2{ frameSize_,frameSize_ }, Vector2{ textureSize,textureSize });
	back_->textureHandle_ = ringTexture;
	fill_ = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, Vector2{ size_,size_ }, Vector2{ 0.5f,0.5f }, Vector4{ 1.0f,1.0f,1.0f,1.0f },
		Vector2{ 0.0f,0.0f }, Vector2{ frameSize_,frameSize_ }, Vector2{ textureSize,textureSize });
	fill_->textureHandle_ = ringTexture;

	// 文字は右端の真ん中を基準にする（輪の左に並べる）
	text_ = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, textTextureSize_, Vector2{ 1.0f,0.5f }, textColor_);
	text_->textureHandle_ = textTexture;
}

void SkipGaugeUI::Initialize() {

}

void SkipGaugeUI::Update() {
	debugParame_->ApplyIfDirty();

	// 文字はフェードインする（スローでも同じ速さになるように実時間）
	if (isTextVisible_) {
		textTimer_ += FpsCounter::GetDeltaTime();
	}
	float textAlpha = GetTextAlpha();

	// 輪は、文字が出ている間か、押している間に出す
	float ringAlpha = (rate_ > 0.0f) ? 1.0f : textAlpha;
	Vector4 backColor = backColor_;
	backColor.w *= ringAlpha;
	Vector4 fillColor = fillColor_;
	fillColor.w *= ringAlpha;

	// 後ろの円は満タンのコマ、前の円は溜まり具合のコマ
	SetFrame(back_.get(), 1.0f);
	SetSprite(back_.get(), backColor);
	SetFrame(fill_.get(), rate_);
	SetSprite(fill_.get(), fillColor);

	// 文字は輪の左に並べる
	Vector4 textColor = textColor_;
	textColor.w *= textAlpha;
	text_->position_ = { position_.x + textOffset_.x, position_.y + textOffset_.y };
	text_->size_ = { textTextureSize_.x * textScale_, textTextureSize_.y * textScale_ };
	text_->color_ = textColor;
	text_->Update();
}

void SkipGaugeUI::SetTextVisible(bool isVisible) {
	// 出し始めた時だけフェードを最初から
	if (isVisible && !isTextVisible_) {
		textTimer_ = 0.0f;
	}
	isTextVisible_ = isVisible;
}

float SkipGaugeUI::GetTextAlpha() const {
	if (!isTextVisible_) { return 0.0f; }
	if (textFadeTime_ <= 0.0f) { return 1.0f; }
	return (std::min)(textTimer_ / textFadeTime_, 1.0f);
}

void SkipGaugeUI::Draw() {
	// 押していなくて、文字も出ていない時は出さない
	if (rate_ <= 0.0f && !isTextVisible_) { return; }
	if (isTextVisible_) {
		renderQueue_->SubmitSprite(text_.get());
	}
	renderQueue_->SubmitSprite(back_.get());
	renderQueue_->SubmitSprite(fill_.get());
}

void SkipGaugeUI::SetFrame(GameEngine::Sprite* sprite, float rate) {
	// コマは左上が空、右下が満タン（左から右、上から下の順）
	int32_t frameCount = frameGrid_ * frameGrid_;
	int32_t frame = static_cast<int32_t>(std::round((std::clamp)(rate, 0.0f, 1.0f) * static_cast<float>(frameCount - 1)));
	int32_t column = frame % frameGrid_;
	int32_t row = frame / frameGrid_;

	// 作った時は左上のコマを切り出しているので、選んだコマの分だけUVをずらす
	float textureSize = frameSize_ * static_cast<float>(frameGrid_);
	float offsetU = static_cast<float>(column) * frameSize_ / textureSize;
	float offsetV = static_cast<float>(row) * frameSize_ / textureSize;
	sprite->SetUvMatrix({ { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ offsetU,offsetV,0.0f } });
}

void SkipGaugeUI::SetSprite(GameEngine::Sprite* sprite, const Vector4& color) {
	sprite->position_ = position_;
	sprite->size_ = { size_, size_ };
	sprite->color_ = color;
	sprite->Update();
}
