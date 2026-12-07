#include "pch.h"
#include "ChainCounterUI.h"
#include "FPSCounter.h"
#include "Application/Player/Player.h"
#include "Application/Common/GamePause.h"

#include <algorithm>

using namespace GameEngine;

ChainCounterUI::ChainCounterUI(const Player* player, uint32_t digitTexture, uint32_t labelTexture) {
	player_ = player;

	// パラメータ機能
	debugParame_ = std::make_unique<DebugParameter>("ChainCounter");
	int index = 0;
	debugParame_->Register("Position", position_, index++, "Layout");
	debugParame_->Register("Scale", scale_, index++, "Layout");
	debugParame_->Register("Gap", gap_, index++, "Layout");
	debugParame_->Register("DigitSpacing", digitSpacing_, index++, "Layout");
	debugParame_->Register("DigitOffsetY", digitOffsetY_, index++, "Layout");
	debugParame_->Register("Color", color_, index++, "Layout");
	index = 0;
	debugParame_->Register("EnterTime", enterTime_, index++, "Motion");
	debugParame_->Register("EnterDistance", enterDistance_, index++, "Motion");
	debugParame_->Register("PopScale", popScale_, index++, "Motion");
	debugParame_->Register("PopTime", popTime_, index++, "Motion");
	debugParame_->Register("ExitTime", exitTime_, index++, "Motion");
	debugParame_->Register("ExitDistance", exitDistance_, index++, "Motion");
	debugParame_->Apply();

	// 数字は帯（0から9）から1つ分を切り出して使う。右下が基準
	Vector2 digitTextureSize = { digitCellSize_.x * 10.0f, digitCellSize_.y };
	for (auto& digit : digits_) {
		digit = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, digitCellSize_, Vector2{ 1.0f,1.0f }, Vector4{ 1.0f,1.0f,1.0f,1.0f },
			Vector2{ 0.0f,0.0f }, digitCellSize_, digitTextureSize);
		digit->textureHandle_ = digitTexture;
	}
	label_ = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, labelTextureSize_, Vector2{ 1.0f,1.0f });
	label_->textureHandle_ = labelTexture;
}

void ChainCounterUI::Initialize() {

}

void ChainCounterUI::Update() {
	debugParame_->ApplyIfDirty();
	if (!player_) { return; }

	// 時間が止まっていても動くように実時間を使う（一時停止中は止める）
	float deltaTime = GamePause::IsPaused() ? 0.0f : FpsCounter::GetDeltaTime();

	int32_t chainCount = player_->GetChainCount();
	bool isActive = player_->IsRushing() || player_->IsBreakFocus();

	switch (state_) {
	case State::kNone:
		// 突進中に1本目の柱に当たったら入ってくる
		if (player_->IsRushing() && chainCount >= 1) {
			state_ = State::kShow;
			showTimer_ = 0.0f;
			popTimer_ = 0.0f;
			count_ = chainCount;
		}
		break;

	case State::kShow:
		showTimer_ += deltaTime;
		popTimer_ += deltaTime;
		// 柱に当たって数が増えたら、数字を飛び出させる
		if (chainCount > count_) {
			count_ = chainCount;
			popTimer_ = 0.0f;
		}
		// 砕いた時のカメラが戻り始めたら（砕かずに突進が終わったら）消えていく
		if (!isActive) {
			state_ = State::kExit;
			exitTimer_ = 0.0f;
		}
		break;

	case State::kExit:
		exitTimer_ += deltaTime;
		if (exitTimer_ >= exitTime_) {
			state_ = State::kNone;
		}
		break;

	default:
		break;
	}

	if (state_ == State::kNone) { return; }

	// -- 横の位置と濃さ --
	float offsetX = 0.0f;
	float alpha = 1.0f;
	if (enterTime_ > 0.0f && showTimer_ < enterTime_) {
		// 右からスッと入る（最初は速く、最後はゆっくり）
		float rest = 1.0f - showTimer_ / enterTime_;
		offsetX = enterDistance_ * rest * rest * rest;
		alpha = 1.0f - rest;
	}
	if (state_ == State::kExit) {
		// 右へだんだん速く消える
		float k = (exitTime_ > 0.0f) ? (std::min)(exitTimer_ / exitTime_, 1.0f) : 1.0f;
		offsetX += exitDistance_ * k * k;
		alpha *= 1.0f - k;
	}

	// -- 「CHAIN」（右下を基準に置く） --
	Vector2 labelPos = { position_.x + offsetX, position_.y };
	Vector2 labelSize = { labelTextureSize_.x * scale_, labelTextureSize_.y * scale_ };
	SetSprite(label_.get(), labelPos, labelSize, alpha);

	// -- 数字（「CHAIN」の左。切り替わった瞬間は大きく） --
	float pop = 1.0f;
	if (popTime_ > 0.0f && popTimer_ < popTime_) {
		pop = popScale_ + (1.0f - popScale_) * (popTimer_ / popTime_);
	}
	Vector2 digitSize = { digitCellSize_.x * scale_ * pop, digitCellSize_.y * scale_ * pop };
	// 大きくなった分は、数字の真ん中から広がるように右下の位置もずらす
	float growX = digitCellSize_.x * scale_ * (pop - 1.0f) * 0.5f;
	float growY = digitCellSize_.y * scale_ * (pop - 1.0f) * 0.5f;
	Vector2 onesPos = { labelPos.x - labelSize.x - gap_ * scale_ + growX, labelPos.y + digitOffsetY_ + growY };

	int32_t count = (std::min)(count_, 99);
	isTensVisible_ = count >= 10;
	SetDigit(digits_[1].get(), count % 10);
	SetSprite(digits_[1].get(), onesPos, digitSize, alpha);
	if (isTensVisible_) {
		SetDigit(digits_[0].get(), count / 10);
		SetSprite(digits_[0].get(), { onesPos.x - digitSpacing_ * scale_ * pop, onesPos.y }, digitSize, alpha);
	}
}

void ChainCounterUI::Draw() {
	if (state_ == State::kNone) { return; }

	renderQueue_->SubmitSprite(label_.get());
	if (isTensVisible_) {
		renderQueue_->SubmitSprite(digits_[0].get());
	}
	renderQueue_->SubmitSprite(digits_[1].get());
}

void ChainCounterUI::SetDigit(GameEngine::Sprite* sprite, int32_t digit) {
	// 作った時は「0」を切り出しているので、選んだ数字の分だけUVをずらす
	float offsetU = static_cast<float>((std::clamp)(digit, 0, 9)) / 10.0f;
	sprite->SetUvMatrix({ { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ offsetU,0.0f,0.0f } });
}

void ChainCounterUI::SetSprite(GameEngine::Sprite* sprite, const Vector2& position, const Vector2& size, float alpha) {
	sprite->position_ = position;
	sprite->size_ = size;
	sprite->color_ = { color_.x, color_.y, color_.z, color_.w * alpha };
	sprite->Update();
}
