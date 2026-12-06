#include "pch.h"
#include "SkipGaugeUI.h"

#include <cmath>
#include <algorithm>

using namespace GameEngine;

SkipGaugeUI::SkipGaugeUI(uint32_t ringTexture) {
	// パラメータ機能
	debugParame_ = std::make_unique<DebugParameter>("SkipGauge");
	int index = 0;
	debugParame_->Register("Position", position_, index++);
	debugParame_->Register("Size", size_, index++);
	debugParame_->Register("BackColor", backColor_, index++);
	debugParame_->Register("FillColor", fillColor_, index++);
	debugParame_->Apply();

	// 中心を基準にして、画像の1コマ分だけ切り出して使う
	float textureSize = frameSize_ * static_cast<float>(frameGrid_);
	back_ = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, Vector2{ size_,size_ }, Vector2{ 0.5f,0.5f }, Vector4{ 1.0f,1.0f,1.0f,1.0f },
		Vector2{ 0.0f,0.0f }, Vector2{ frameSize_,frameSize_ }, Vector2{ textureSize,textureSize });
	back_->textureHandle_ = ringTexture;
	fill_ = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, Vector2{ size_,size_ }, Vector2{ 0.5f,0.5f }, Vector4{ 1.0f,1.0f,1.0f,1.0f },
		Vector2{ 0.0f,0.0f }, Vector2{ frameSize_,frameSize_ }, Vector2{ textureSize,textureSize });
	fill_->textureHandle_ = ringTexture;
}

void SkipGaugeUI::Initialize() {

}

void SkipGaugeUI::Update() {
	debugParame_->ApplyIfDirty();

	// 後ろの円は満タンのコマ、前の円は溜まり具合のコマ
	SetFrame(back_.get(), 1.0f);
	SetSprite(back_.get(), backColor_);
	SetFrame(fill_.get(), rate_);
	SetSprite(fill_.get(), fillColor_);
}

void SkipGaugeUI::Draw() {
	// 押していない時は出さない
	if (rate_ <= 0.0f) { return; }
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
