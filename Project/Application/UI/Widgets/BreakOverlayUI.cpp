#include "pch.h"
#include "BreakOverlayUI.h"
#include "FPSCounter.h"
#include "Application/Player/Player.h"
#include "Application/Common/GamePause.h"

#include <cmath>
#include <algorithm>

using namespace GameEngine;

BreakOverlayUI::BreakOverlayUI(const Player* player, uint32_t chevronTexture, uint32_t textTexture, uint32_t whiteTexture) {
	player_ = player;

	// 右下の帯は、左上と逆向きに流れる
	bottomRight_.start = { 1480.0f,560.0f };
	bottomRight_.angle = 164.0f;

	// パラメータ機能
	debugParame_ = std::make_unique<DebugParameter>("BreakOverlay");
	int index = 0;
	debugParame_->Register("Start", topLeft_.start, index++, "TopLeft");
	debugParame_->Register("Angle", topLeft_.angle, index++, "TopLeft");
	debugParame_->Register("Color", topLeft_.color, index++, "TopLeft");
	index = 0;
	debugParame_->Register("Start", bottomRight_.start, index++, "BottomRight");
	debugParame_->Register("Angle", bottomRight_.angle, index++, "BottomRight");
	debugParame_->Register("Color", bottomRight_.color, index++, "BottomRight");
	index = 0;
	debugParame_->Register("Count", chevronCount_, index++, "Chevron");
	debugParame_->Register("Spacing", chevronSpacing_, index++, "Chevron");
	debugParame_->Register("Size", chevronSize_, index++, "Chevron");
	debugParame_->Register("TailFade", chevronTailFade_, index++, "Chevron");
	debugParame_->Register("EnterTime", enterTime_, index++, "Chevron");
	debugParame_->Register("EnterDistance", enterDistance_, index++, "Chevron");
	debugParame_->Register("FlowSpeed", flowSpeed_, index++, "Chevron");
	debugParame_->Register("ExitAccel", exitAccel_, index++, "Chevron");
	debugParame_->Register("ExitTime", exitTime_, index++, "Chevron");
	index = 0;
	debugParame_->Register("Position", textPosition_, index++, "Text");
	debugParame_->Register("Scale", textScale_, index++, "Text");
	debugParame_->Register("Delay", textDelay_, index++, "Text");
	debugParame_->Register("PopScale", textPopScale_, index++, "Text");
	debugParame_->Register("PopTime", textPopTime_, index++, "Text");
	debugParame_->Register("Bounce", textBounce_, index++, "Text");
	debugParame_->Register("BounceSpeed", textBounceSpeed_, index++, "Text");
	debugParame_->Register("ExitScaleUp", textExitScaleUp_, index++, "Text");
	debugParame_->Register("ExitTime", textExitTime_, index++, "Text");
	debugParame_->Register("Color", textColor_, index++, "Text");
	index = 0;
	debugParame_->Register("Alpha", flashAlpha_, index++, "Flash");
	debugParame_->Register("Time", flashTime_, index++, "Flash");
	debugParame_->Apply();

	InitBand(topLeft_, chevronTexture);
	InitBand(bottomRight_, chevronTexture);

	// BREAK!は、縦に並んだコマの一番上（ぼかしなし）を切り出して使う
	Vector2 textTextureSize = { textFrameSize_.x, textFrameSize_.y * static_cast<float>(textFrameCount_) };
	text_ = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, textFrameSize_, Vector2{ 0.5f,0.5f }, Vector4{ 1.0f,1.0f,1.0f,1.0f },
		Vector2{ 0.0f,0.0f }, textFrameSize_, textTextureSize);
	text_->textureHandle_ = textTexture;

	// 白い光は画面いっぱい
	flash_ = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, Vector2{ 1280.0f,720.0f });
	flash_->textureHandle_ = whiteTexture;
}

void BreakOverlayUI::Initialize() {

}

void BreakOverlayUI::Update() {
	debugParame_->ApplyIfDirty();

	// 矢印の数を変えたら作り直す
	if (static_cast<int32_t>(topLeft_.chevrons.size()) != chevronCount_) {
		uint32_t texture = topLeft_.chevrons.empty() ? 0 : topLeft_.chevrons[0]->textureHandle_;
		InitBand(topLeft_, texture);
		InitBand(bottomRight_, texture);
	}

	// 砕いた時のカメラになった瞬間に始めて、カメラが戻り始めたら消していく
	bool isBreakFocus = player_ && player_->IsBreakFocus();
	if (isBreakFocus && !wasBreakFocus_) {
		state_ = State::kPlay;
		playTimer_ = 0.0f;
		exitTimer_ = 0.0f;
	}
	if (!isBreakFocus && wasBreakFocus_ && state_ == State::kPlay) {
		state_ = State::kExit;
		exitTimer_ = 0.0f;
		// 今の位置から流れ去る
		for (Band* band : { &topLeft_, &bottomRight_ }) {
			band->exitStart.resize(band->chevrons.size());
			for (size_t i = 0; i < band->chevrons.size(); i++) {
				band->exitStart[i] = CalcPlayPos(static_cast<int32_t>(i));
			}
		}
	}
	wasBreakFocus_ = isBreakFocus;

	// 時間を進める（スロー中も同じ速さで動くように実時間。一時停止中は止める）
	if (state_ != State::kNone && !GamePause::IsPaused()) {
		float deltaTime = FpsCounter::GetDeltaTime();
		if (state_ == State::kPlay) {
			playTimer_ += deltaTime;
		} else {
			exitTimer_ += deltaTime;
			if (exitTimer_ >= (std::max)(exitTime_, textExitTime_)) {
				state_ = State::kNone;
			}
		}
	}

	if (state_ == State::kNone) { return; }

	UpdateBand(topLeft_);
	UpdateBand(bottomRight_);
	UpdateText();

	// 出た瞬間の白い光
	float flashRate = (flashTime_ > 0.0f && state_ == State::kPlay) ? 1.0f - (std::min)((playTimer_ - textDelay_) / flashTime_, 1.0f) : 0.0f;
	if (playTimer_ < textDelay_) { flashRate = 0.0f; }
	flash_->color_ = { 1.0f,1.0f,1.0f,flashAlpha_ * (std::max)(flashRate, 0.0f) };
	flash_->Update();
}

void BreakOverlayUI::Draw() {
	if (state_ == State::kNone) { return; }

	for (Band* band : { &topLeft_, &bottomRight_ }) {
		for (auto& chevron : band->chevrons) {
			if (chevron->color_.w > 0.0f) {
				renderQueue_->SubmitSprite(chevron.get());
			}
		}
	}
	if (text_->color_.w > 0.0f) {
		renderQueue_->SubmitSprite(text_.get());
	}
	if (flash_->color_.w > 0.0f) {
		renderQueue_->SubmitSprite(flash_.get());
	}
}

float BreakOverlayUI::ToRadian(float degree) {
	return degree * 3.14159265f / 180.0f;
}

void BreakOverlayUI::InitBand(Band& band, uint32_t texture) {
	band.chevrons.clear();
	band.exitStart.clear();
	int32_t count = (std::max)(chevronCount_, 1);
	for (int32_t i = 0; i < count; i++) {
		// 中心を基準にして、その場で回せるようにする
		auto sprite = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, Vector2{ chevronSize_,chevronSize_ }, Vector2{ 0.5f,0.5f });
		sprite->textureHandle_ = texture;
		sprite->color_.w = 0.0f;
		band.chevrons.push_back(std::move(sprite));
	}
}

float BreakOverlayUI::CalcPlayPos(int32_t index) const {
	// 入ってくる間は遠くから一気に来て、その後は一定の速さで流れる
	float offset = 0.0f;
	if (playTimer_ < enterTime_ && enterTime_ > 0.0f) {
		float rest = 1.0f - playTimer_ / enterTime_;
		offset = -enterDistance_ * rest * rest * rest;
	} else {
		offset = flowSpeed_ * (playTimer_ - enterTime_);
	}

	// 帯の長さでぐるぐる回す（列の一番前を過ぎたら、一番後ろに戻る）
	float length = chevronSpacing_ * static_cast<float>(chevronCount_);
	float pos = static_cast<float>(index) * chevronSpacing_ + offset;
	if (playTimer_ >= enterTime_ && length > 0.0f) {
		pos = std::fmod(pos, length);
		if (pos < 0.0f) { pos += length; }
	}
	return pos - chevronSpacing_;
}

void BreakOverlayUI::UpdateBand(Band& band) {
	float radian = ToRadian(band.angle);
	float length = chevronSpacing_ * static_cast<float>(chevronCount_);

	for (size_t i = 0; i < band.chevrons.size(); i++) {
		// 帯の中での位置（進む向きに＋）
		float pos = 0.0f;
		if (state_ == State::kExit && i < band.exitStart.size()) {
			// 一気に加速して流れ去る
			float u = exitTimer_;
			pos = band.exitStart[i] + flowSpeed_ * u + exitAccel_ * u * u;
		} else {
			pos = CalcPlayPos(static_cast<int32_t>(i));
		}

		// 帯の前ほど大きく濃く、後ろほど小さく薄く
		float rate = (length > 0.0f) ? (std::clamp)((pos + chevronSpacing_) / length, 0.0f, 1.0f) : 1.0f;
		float fade = 1.0f - chevronTailFade_ * (1.0f - rate);
		float size = chevronSize_ * (0.75f + 0.35f * rate);

		Sprite* sprite = band.chevrons[i].get();
		sprite->position_ = { band.start.x + std::cos(radian) * pos, band.start.y + std::sin(radian) * pos };
		sprite->size_ = { size, size };
		sprite->rotate_ = radian;
		sprite->color_ = { band.color.x, band.color.y, band.color.z, band.color.w * fade };
		// 流れ去った後は出さない
		if (state_ == State::kExit && exitTimer_ >= exitTime_) {
			sprite->color_.w = 0.0f;
		}
		sprite->Update();
	}
}

void BreakOverlayUI::UpdateText() {
	float scale = 1.0f;
	float alpha = 1.0f;
	int32_t frame = 0;

	if (state_ == State::kPlay) {
		float t = playTimer_ - textDelay_;
		if (t < 0.0f) {
			// まだ出ていない
			alpha = 0.0f;
		} else if (t < textPopTime_ && textPopTime_ > 0.0f) {
			// バンッと大きく出て、一瞬で縮む
			float k = t / textPopTime_;
			scale = textPopScale_ + (1.0f - textPopScale_) * k;
		} else {
			// 縮んだ後に少し弾む
			float u = t - textPopTime_;
			scale = 1.0f + textBounce_ * std::exp(-u * 25.0f) * std::cos(u * textBounceSpeed_);
		}
	} else {
		// ぼやけながら少し大きくなって、スゥッと消える
		float k = (textExitTime_ > 0.0f) ? (std::min)(exitTimer_ / textExitTime_, 1.0f) : 1.0f;
		scale = 1.0f + textExitScaleUp_ * k;
		alpha = 1.0f - k;
		// ぼかしの段階を進める（コマが下に行くほどぼやけている）
		frame = (std::min)(static_cast<int32_t>(k * static_cast<float>(textFrameCount_)), textFrameCount_ - 1);
	}

	// 選んだコマの分だけUVを下にずらす
	float offsetV = static_cast<float>(frame) / static_cast<float>(textFrameCount_);
	text_->SetUvMatrix({ { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ 0.0f,offsetV,0.0f } });

	float size = textScale_ * scale;
	text_->position_ = textPosition_;
	text_->size_ = { textFrameSize_.x * size, textFrameSize_.y * size };
	text_->color_ = { textColor_.x, textColor_.y, textColor_.z, textColor_.w * alpha };
	text_->Update();
}
