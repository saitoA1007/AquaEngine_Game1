#include "pch.h"
#include "TitleUI.h"
#include "FPSCounter.h"
#include "Application/Effect/GameSound.h"

#include <algorithm>
#include <cmath>

using namespace GameEngine;

TitleUI::TitleUI(GameEngine::InputCommand* inputCommand, const Textures& textures) {
	inputCommand_ = inputCommand;

	// パラメータ機能
	debugParame_ = std::make_unique<DebugParameter>("TitleUI");
	int index = 0;
	debugParame_->Register("Position", titlePosition_, index++, "Title");
	debugParame_->Register("Scale", titleScale_, index++, "Title");
	debugParame_->Register("Color", titleColor_, index++, "Title");
	index = 0;
	debugParame_->Register("Position", optionPosition_, index++, "Option");
	debugParame_->Register("Spacing", optionSpacing_, index++, "Option");
	debugParame_->Register("BarScale", barScale_, index++, "Option");
	debugParame_->Register("LabelScale", labelScale_, index++, "Option");
	debugParame_->Register("CursorOffset", cursorOffset_, index++, "Option");
	debugParame_->Register("CursorSize", cursorSize_, index++, "Option");
	debugParame_->Register("CursorSwayAmount", cursorSwayAmount_, index++, "Option");
	debugParame_->Register("CursorSwaySpeed", cursorSwaySpeed_, index++, "Option");
	debugParame_->Register("BarColor", barColor_, index++, "Option");
	debugParame_->Register("SelectedBarColor", selectedBarColor_, index++, "Option");
	debugParame_->Register("LabelColor", labelColor_, index++, "Option");
	debugParame_->Register("UnselectedLabelColor", unselectedLabelColor_, index++, "Option");
	debugParame_->Register("InputDelay", inputDelay_, index++, "Option");
	index = 0;
	debugParame_->Register("FadeOutTime", fadeOutTime_, index++, "Fade");
	debugParame_->Apply();

	// 文字の画像（真ん中を基準にする）
	logo_ = CreateSprite(textures.logo, logoTextureSize_);
	labels_[0] = CreateSprite(textures.labelStart, labelTextureSize_);
	labels_[1] = CreateSprite(textures.labelQuit, labelTextureSize_);
	for (int i = 0; i < 2; i++) {
		bars_[i] = CreateSprite(textures.optionBar, barTextureSize_);
	}
	cursor_ = CreateSprite(textures.cursor, { 64.0f,64.0f });

	// 画面いっぱいの暗転は左上が基準
	black_ = CreateSprite(textures.white, screenSize_, { 0.0f,0.0f });
}

void TitleUI::Initialize() {

}

void TitleUI::Show() {
	state_ = State::kShow;
	showTimer_ = 0.0f;
	fadeTimer_ = 0.0f;
	blackAlpha_ = 0.0f;
	selectIndex_ = 0;
	choice_ = Choice::kNone;
	wasUp_ = true;
	wasDown_ = true;
}

void TitleUI::Hide() {
	state_ = State::kHide;
	blackAlpha_ = 0.0f;
}

TitleUI::Choice TitleUI::ConsumeChoice() {
	Choice choice = choice_;
	choice_ = Choice::kNone;
	return choice;
}

void TitleUI::Update() {
	debugParame_->ApplyIfDirty();

	if (state_ == State::kHide) { return; }

	// 時間の速さに関係なく動くように実時間を使う
	float deltaTime = FpsCounter::GetDeltaTime();
	showTimer_ += deltaTime;

	switch (state_) {
	case State::kShow:
		UpdateSelect();
		break;

	case State::kFadeOut:
	{
		// だんだん暗くして、真っ暗になったら知らせる
		fadeTimer_ += deltaTime;
		blackAlpha_ = (fadeOutTime_ > 0.0f) ? (std::min)(fadeTimer_ / fadeOutTime_, 1.0f) : 1.0f;
		if (blackAlpha_ >= 1.0f) {
			choice_ = Choice::kStart;
			state_ = State::kBlack;
		}
		break;
	}

	case State::kBlack:
		// シーンが消すまで真っ暗のまま
		blackAlpha_ = 1.0f;
		break;

	default:
		break;
	}

	// 文字や帯の濃さ（暗転は一番上に重ねるので、ここでは薄くしない）
	float alpha = 1.0f;

	// -- タイトルの文字 --
	Vector4 titleColor = titleColor_;
	titleColor.w *= alpha;
	SetSprite(logo_.get(), titlePosition_, { logoTextureSize_.x * titleScale_, logoTextureSize_.y * titleScale_ }, titleColor);

	// -- 選択肢 --
	for (int32_t i = 0; i < 2; i++) {
		Vector2 center = { optionPosition_.x, optionPosition_.y + optionSpacing_ * static_cast<float>(i) };
		bool isSelected = (i == selectIndex_);
		Vector4 barColor = isSelected ? selectedBarColor_ : barColor_;
		Vector4 labelColor = isSelected ? labelColor_ : unselectedLabelColor_;
		barColor.w *= alpha;
		labelColor.w *= alpha;
		SetSprite(bars_[i].get(), center, { barTextureSize_.x * barScale_, barTextureSize_.y * barScale_ }, barColor);
		SetSprite(labels_[i].get(), center, { labelTextureSize_.x * labelScale_, labelTextureSize_.y * labelScale_ }, labelColor);
		if (isSelected) {
			// 左右にゆらゆら揺らす
			float sway = std::sin(showTimer_ * cursorSwaySpeed_ * 2.0f * 3.14159265f) * cursorSwayAmount_;
			Vector2 cursorPos = { center.x + cursorOffset_.x + sway, center.y + cursorOffset_.y };
			SetSprite(cursor_.get(), cursorPos, { cursorSize_, cursorSize_ }, { 1.0f,1.0f,1.0f,alpha });
		}
	}

	// -- 暗転 --
	SetSprite(black_.get(), { 0.0f,0.0f }, screenSize_, { 0.0f,0.0f,0.0f,blackAlpha_ });
}

void TitleUI::UpdateSelect() {
	// 出てすぐは選べない
	if (showTimer_ < inputDelay_ || !inputCommand_) { return; }

	// 上下で選ぶ（押した瞬間だけ動かす）
	bool isUp = inputCommand_->IsCommandActive("SelectUp");
	bool isDown = inputCommand_->IsCommandActive("SelectDown");
	if (isUp && !wasUp_) { selectIndex_ = (selectIndex_ + 1) % 2; }
	if (isDown && !wasDown_) { selectIndex_ = (selectIndex_ + 1) % 2; }
	// 選ぶ物が変わったら音を鳴らす
	if ((isUp && !wasUp_) || (isDown && !wasDown_)) {
		GameSound::Play("cursor");
	}
	wasUp_ = isUp;
	wasDown_ = isDown;

	// 決定
	if (inputCommand_->IsCommandActive("Decision")) {
		GameSound::Play("decision");
		if (selectIndex_ == 0) {
			// スタートは暗転してから知らせる
			state_ = State::kFadeOut;
			fadeTimer_ = 0.0f;
		} else {
			// やめる時はすぐ知らせる
			choice_ = Choice::kQuit;
		}
	}
}

void TitleUI::Draw() {
	if (state_ == State::kHide) { return; }

	renderQueue_->SubmitSprite(logo_.get());
	for (int32_t i = 0; i < 2; i++) {
		renderQueue_->SubmitSprite(bars_[i].get());
		renderQueue_->SubmitSprite(labels_[i].get());
	}
	renderQueue_->SubmitSprite(cursor_.get());

	// 暗転は一番上
	if (blackAlpha_ > 0.0f) {
		renderQueue_->SubmitSprite(black_.get());
	}
}

std::unique_ptr<GameEngine::Sprite> TitleUI::CreateSprite(uint32_t texture, const Vector2& size, const Vector2& anchor) {
	auto sprite = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, size, anchor);
	sprite->textureHandle_ = texture;
	return sprite;
}

void TitleUI::SetSprite(GameEngine::Sprite* sprite, const Vector2& position, const Vector2& size, const Vector4& color) {
	sprite->position_ = position;
	sprite->size_ = size;
	sprite->color_ = color;
	sprite->Update();
}
