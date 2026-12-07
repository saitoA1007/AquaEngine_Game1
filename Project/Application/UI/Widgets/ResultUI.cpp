#include "pch.h"
#include "ResultUI.h"
#include "FPSCounter.h"

#include <algorithm>
#include <cmath>

using namespace GameEngine;

ResultUI::ResultUI(GameEngine::InputCommand* inputCommand, const Textures& textures) {
	inputCommand_ = inputCommand;

	// パラメータ機能
	debugParame_ = std::make_unique<DebugParameter>("Result");
	int index = 0;
	debugParame_->Register("DimAlpha", dimAlpha_, index++, "Back");
	debugParame_->Register("AppearTime", appearTime_, index++, "Back");
	index = 0;
	debugParame_->Register("Position", titlePosition_, index++, "Title");
	debugParame_->Register("Scale", titleScale_, index++, "Title");
	debugParame_->Register("PopScale", titlePopScale_, index++, "Title");
	index = 0;
	debugParame_->Register("Position", optionPosition_, index++, "Option");
	debugParame_->Register("Spacing", optionSpacing_, index++, "Option");
	debugParame_->Register("BarScale", barScale_, index++, "Option");
	debugParame_->Register("LabelScale", labelScale_, index++, "Option");
	debugParame_->Register("CursorOffset", cursorOffset_, index++, "Option");
	debugParame_->Register("CursorSize", cursorSize_, index++, "Option");
	debugParame_->Register("BarColor", barColor_, index++, "Option");
	debugParame_->Register("LabelColor", labelColor_, index++, "Option");
	debugParame_->Register("UnselectedLabelColor", unselectedLabelColor_, index++, "Option");
	debugParame_->Register("InputDelay", inputDelay_, index++, "Option");
	index = 0;
	debugParame_->Register("GradientColor", defeatLook_.gradientColor, index++, "Defeat");
	debugParame_->Register("FillColor", defeatLook_.title.fill, index++, "Defeat");
	debugParame_->Register("OutlineColor", defeatLook_.title.outline, index++, "Defeat");
	debugParame_->Register("GlowColor", defeatLook_.title.glow, index++, "Defeat");
	debugParame_->Register("SelectedBarColor", defeatLook_.selectedBarColor, index++, "Defeat");
	index = 0;
	debugParame_->Register("GradientColor", clearLook_.gradientColor, index++, "Clear");
	debugParame_->Register("FillColor", clearLook_.title.fill, index++, "Clear");
	debugParame_->Register("OutlineColor", clearLook_.title.outline, index++, "Clear");
	debugParame_->Register("GlowColor", clearLook_.title.glow, index++, "Clear");
	debugParame_->Register("SelectedBarColor", clearLook_.selectedBarColor, index++, "Clear");
	debugParame_->Apply();

	// 画面いっぱいの物は左上が基準
	dim_ = CreateSprite(textures.white, screenSize_, { 0.0f,0.0f });
	gradient_ = CreateSprite(textures.gradient, screenSize_, { 0.0f,0.0f });
	black_ = CreateSprite(textures.white, screenSize_, { 0.0f,0.0f });

	// 文字（光→縁→塗りの順に重ねる）
	defeatGlow_ = CreateSprite(textures.defeatGlow, titleTextureSize_);
	defeatOutline_ = CreateSprite(textures.defeatOutline, titleTextureSize_);
	defeatFill_ = CreateSprite(textures.defeatFill, titleTextureSize_);
	clearGlow_ = CreateSprite(textures.clearGlow, titleTextureSize_);
	clearOutline_ = CreateSprite(textures.clearOutline, titleTextureSize_);
	clearFill_ = CreateSprite(textures.clearFill, titleTextureSize_);

	// 選択肢
	labelRetryTexture_ = textures.labelRetry;
	labelTitleTexture_ = textures.labelTitle;
	for (int i = 0; i < 2; i++) {
		bars_[i] = CreateSprite(textures.optionBar, barTextureSize_);
		labels_[i] = CreateSprite(textures.labelRetry, labelTextureSize_);
	}
	cursor_ = CreateSprite(textures.cursor, cursorTextureSize_);
}

void ResultUI::Initialize() {

}

void ResultUI::Show(Type type) {
	isShowing_ = true;
	type_ = type;
	showTimer_ = 0.0f;
	selectIndex_ = 0;
	choice_ = Choice::kNone;
	isDecided_ = false;
	wasUp_ = true;
	wasDown_ = true;

	// 負けた時は「リトライ」「タイトルへ」、勝った時は「タイトルへ」だけ
	if (type_ == Type::kDefeat) {
		labels_[0]->textureHandle_ = labelRetryTexture_;
		labels_[1]->textureHandle_ = labelTitleTexture_;
	} else {
		labels_[0]->textureHandle_ = labelTitleTexture_;
	}
}

ResultUI::Choice ResultUI::ConsumeChoice() {
	Choice choice = choice_;
	choice_ = Choice::kNone;
	return choice;
}

void ResultUI::Update() {
	debugParame_->ApplyIfDirty();

	// 暗転（出していなくても使う）
	SetSprite(black_.get(), { 0.0f,0.0f }, screenSize_, { 0.0f,0.0f,0.0f,blackAlpha_ });

	if (!isShowing_) { return; }

	// 時間が止まっていても動くように実時間を使う
	showTimer_ += FpsCounter::GetDeltaTime();
	float appear = (appearTime_ > 0.0f) ? (std::min)(showTimer_ / appearTime_, 1.0f) : 1.0f;
	// 最初に一気に出て、最後はゆっくり止まる
	float ease = 1.0f - (1.0f - appear) * (1.0f - appear) * (1.0f - appear);

	// -- 選ぶ（少し待ってから。決めた後は動かさない） --
	if (!isDecided_ && showTimer_ >= inputDelay_ && inputCommand_) {
		bool isUp = inputCommand_->IsCommandActive("SelectUp");
		bool isDown = inputCommand_->IsCommandActive("SelectDown");
		int32_t count = GetOptionCount();
		if (isUp && !wasUp_) { selectIndex_ = (selectIndex_ + count - 1) % count; }
		if (isDown && !wasDown_) { selectIndex_ = (selectIndex_ + 1) % count; }
		wasUp_ = isUp;
		wasDown_ = isDown;

		if (inputCommand_->IsCommandActive("Decision")) {
			isDecided_ = true;
			if (type_ == Type::kDefeat && selectIndex_ == 0) {
				choice_ = Choice::kRetry;
			} else {
				choice_ = Choice::kTitle;
			}
		}
	}

	const Look& look = GetLook();

	// -- 背景 --
	SetSprite(dim_.get(), { 0.0f,0.0f }, screenSize_, { 0.0f,0.0f,0.0f,dimAlpha_ * ease });
	Vector4 gradientColor = look.gradientColor;
	gradientColor.w *= ease;
	SetSprite(gradient_.get(), { 0.0f,0.0f }, screenSize_, gradientColor);

	// -- 文字（大きく出て縮む） --
	float titleSize = titleScale_ * (titlePopScale_ + (1.0f - titlePopScale_) * ease);
	Vector2 size = { titleTextureSize_.x * titleSize, titleTextureSize_.y * titleSize };
	Sprite* glow = (type_ == Type::kDefeat) ? defeatGlow_.get() : clearGlow_.get();
	Sprite* outline = (type_ == Type::kDefeat) ? defeatOutline_.get() : clearOutline_.get();
	Sprite* fill = (type_ == Type::kDefeat) ? defeatFill_.get() : clearFill_.get();
	Vector4 glowColor = look.title.glow;
	Vector4 outlineColor = look.title.outline;
	Vector4 fillColor = look.title.fill;
	glowColor.w *= appear;
	outlineColor.w *= appear;
	fillColor.w *= appear;
	SetSprite(glow, titlePosition_, size, glowColor);
	SetSprite(outline, titlePosition_, size, outlineColor);
	SetSprite(fill, titlePosition_, size, fillColor);

	// -- 選択肢 --
	for (int32_t i = 0; i < GetOptionCount(); i++) {
		Vector2 center = { optionPosition_.x, optionPosition_.y + optionSpacing_ * static_cast<float>(i) };
		bool isSelected = (i == selectIndex_);
		Vector4 barColor = isSelected ? look.selectedBarColor : barColor_;
		Vector4 labelColor = isSelected ? labelColor_ : unselectedLabelColor_;
		barColor.w *= appear;
		labelColor.w *= appear;
		SetSprite(bars_[i].get(), center, { barTextureSize_.x * barScale_, barTextureSize_.y * barScale_ }, barColor);
		SetSprite(labels_[i].get(), center, { labelTextureSize_.x * labelScale_, labelTextureSize_.y * labelScale_ }, labelColor);
		if (isSelected) {
			Vector2 cursorPos = { center.x + cursorOffset_.x, center.y + cursorOffset_.y };
			SetSprite(cursor_.get(), cursorPos, { cursorSize_, cursorSize_ }, { 1.0f,1.0f,1.0f,appear });
		}
	}
}

void ResultUI::Draw() {
	if (isShowing_) {
		renderQueue_->SubmitSprite(dim_.get());
		renderQueue_->SubmitSprite(gradient_.get());
		if (type_ == Type::kDefeat) {
			renderQueue_->SubmitSprite(defeatGlow_.get());
			renderQueue_->SubmitSprite(defeatOutline_.get());
			renderQueue_->SubmitSprite(defeatFill_.get());
		} else {
			renderQueue_->SubmitSprite(clearGlow_.get());
			renderQueue_->SubmitSprite(clearOutline_.get());
			renderQueue_->SubmitSprite(clearFill_.get());
		}
		for (int32_t i = 0; i < GetOptionCount(); i++) {
			renderQueue_->SubmitSprite(bars_[i].get());
			renderQueue_->SubmitSprite(labels_[i].get());
		}
		renderQueue_->SubmitSprite(cursor_.get());
	}

	// 暗転は一番上
	if (blackAlpha_ > 0.0f) {
		renderQueue_->SubmitSprite(black_.get());
	}
}

std::unique_ptr<GameEngine::Sprite> ResultUI::CreateSprite(uint32_t texture, const Vector2& size, const Vector2& anchor) {
	auto sprite = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, size, anchor);
	sprite->textureHandle_ = texture;
	return sprite;
}

void ResultUI::SetSprite(GameEngine::Sprite* sprite, const Vector2& position, const Vector2& size, const Vector4& color) {
	sprite->position_ = position;
	sprite->size_ = size;
	sprite->color_ = color;
	sprite->Update();
}
