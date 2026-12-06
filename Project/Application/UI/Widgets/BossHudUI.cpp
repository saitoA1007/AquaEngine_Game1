#include "pch.h"
#include "BossHudUI.h"
#include "FPSCounter.h"
#include "Application/Boss/Boss.h"

#include <algorithm>
#include <cmath>
#include "Application/Common/UiFade.h"

using namespace GameEngine;

BossHudUI::BossHudUI(Boss* boss, uint32_t texture, uint32_t lefNameTexture, uint32_t raiNameTexture, uint32_t senNameTexture) {
	boss_ = boss;
	texture_ = texture;

	// パラメータ機能
	debugParame_ = std::make_unique<DebugParameter>("BossHud");
	int index = 0;
	debugParame_->Register("CenterX", centerX_, index++, "Layout");
	debugParame_->Register("TopY", topY_, index++, "Layout");
	debugParame_->Register("HandBarWidth", handBarWidth_, index++, "Layout");
	debugParame_->Register("HandBarGap", handBarGap_, index++, "Layout");
	debugParame_->Register("HpBarHeight", hpBarHeight_, index++, "Layout");
	debugParame_->Register("FreezeBarHeight", freezeBarHeight_, index++, "Layout");
	debugParame_->Register("RowGap", rowGap_, index++, "Layout");
	debugParame_->Register("FrameThickness", frameThickness_, index++, "Layout");
	debugParame_->Register("SpriteAnchor", spriteAnchor_, index++, "Layout");
	index = 0;
	debugParame_->Register("EffectDelay", effectDelay_, index++, "Effect");
	debugParame_->Register("EffectSpeed", effectSpeed_, index++, "Effect");
	debugParame_->Register("FreezeBlinkSpeed", freezeBlinkSpeed_, index++, "Effect");
	index = 0;
	debugParame_->Register("Frame", frameColor_, index++, "Color");
	debugParame_->Register("Back", backColor_, index++, "Color");
	debugParame_->Register("Hp", hpColor_, index++, "Color");
	debugParame_->Register("Effect", effectColor_, index++, "Color");
	debugParame_->Register("Freeze", freezeColor_, index++, "Color");
	debugParame_->Register("FreezeFull", freezeFullColor_, index++, "Color");
	debugParame_->Register("Stun", stunColor_, index++, "Color");
	index = 0;
	debugParame_->Register("Offset", nameOffset_, index++, "Name");
	debugParame_->Register("Scale", nameScale_, index++, "Name");
	debugParame_->Apply();

	// 名前（左手はレフ、右手はライ）
	handName_[0] = CreateName(lefNameTexture);
	handName_[1] = CreateName(raiNameTexture);
	bossName_ = CreateName(senNameTexture);

	// ゲージを作る
	for (int i = 0; i < 2; ++i) {
		InitGauge(handHp_[i]);
		InitGauge(handFreeze_[i]);
	}
	InitGauge(bossHp_);
	InitGauge(bossFreeze_);
}

void BossHudUI::Initialize() {

}

void BossHudUI::Update() {
	debugParame_->ApplyIfDirty();

	// 時間が止まったりスローになっても動くように実時間を使う
	float deltaTime = FpsCounter::GetDeltaTime();
	blinkTimer_ += deltaTime;
	bool isBlinkOn = std::fmod(blinkTimer_ * freezeBlinkSpeed_, 1.0f) < 0.5f;

	bool isFirstPhase = boss_ && boss_->GetPhase() == Boss::Phase::kFirst;
	bool isSecondPhase = boss_ && boss_->GetPhase() == Boss::Phase::kSecond && !boss_->IsBossDead();

	float hpTop = topY_;
	float freezeTop = topY_ + hpBarHeight_ + rowGap_;

	// -- 第1フェーズ：左右の手を横並び --
	HandController* controller = boss_ ? boss_->GetHandController() : nullptr;
	for (int i = 0; i < 2; ++i) {
		BossHand* hand = controller ? controller->GetHand(static_cast<HandSide>(i)) : nullptr;
		bool isVisible = isFirstPhase && hand;

		// 左手は中心の左、右手は中心の右
		float left = (i == 0) ? centerX_ - handBarGap_ * 0.5f - handBarWidth_ : centerX_ + handBarGap_ * 0.5f;

		float hpRatio = 0.0f;
		float freezeRatio = 0.0f;
		Vector4 hpFill = hpColor_;
		Vector4 freezeFill = freezeColor_;
		if (hand) {
			hpRatio = (hand->GetMaxHp() > 0.0f) ? hand->GetHp() / hand->GetMaxHp() : 0.0f;
			freezeRatio = hand->GetFreezeGauge().GetRatio();

			// 気絶したら暗く
			if (hand->IsStun()) {
				hpFill = stunColor_;
			}
			// 凍っている間は満タンで点滅
			if (hand->IsFreeze()) {
				freezeRatio = 1.0f;
				freezeFill = isBlinkOn ? freezeFullColor_ : freezeColor_;
			}
		}

		UpdateGauge(handHp_[i], left, hpTop, handBarWidth_, hpBarHeight_, hpRatio, hpFill, isVisible, true, deltaTime);
		isHandNameVisible_[i] = isVisible;
		SetName(handName_[i].get(), left, hpTop);
		UpdateGauge(handFreeze_[i], left, freezeTop, handBarWidth_, freezeBarHeight_, freezeRatio, freezeFill, isVisible, false, deltaTime);
	}

	// -- 第2フェーズ：ボスを中央に（幅は手の2本分＋間と同じ） --
	{
		float width = handBarWidth_ * 2.0f + handBarGap_;
		float left = centerX_ - width * 0.5f;

		float hpRatio = 0.0f;
		float freezeRatio = 0.0f;
		Vector4 freezeFill = freezeColor_;
		if (boss_) {
			hpRatio = (boss_->GetMaxHp() > 0.0f) ? boss_->GetHp() / boss_->GetMaxHp() : 0.0f;
			freezeRatio = boss_->GetFreezeGauge().GetRatio();

			// 凍っている間は満タンで点滅
			if (boss_->GetState() == Boss::State::kFreeze) {
				freezeRatio = 1.0f;
				freezeFill = isBlinkOn ? freezeFullColor_ : freezeColor_;
			}
		}

		UpdateGauge(bossHp_, left, hpTop, width, hpBarHeight_, hpRatio, hpColor_, isSecondPhase, true, deltaTime);
		isBossNameVisible_ = isSecondPhase;
		SetName(bossName_.get(), left, hpTop);
		UpdateGauge(bossFreeze_, left, freezeTop, width, freezeBarHeight_, freezeRatio, freezeFill, isSecondPhase, false, deltaTime);
	}
}

void BossHudUI::Draw() {
	// ムービー中は出さない
	if (!UiFade::IsVisible()) { return; }

	for (int i = 0; i < 2; ++i) {
		DrawGauge(handHp_[i]);
		DrawGauge(handFreeze_[i]);
	}
	DrawGauge(bossHp_);
	DrawGauge(bossFreeze_);

	// 名前
	for (int i = 0; i < 2; ++i) {
		if (isHandNameVisible_[i]) {
			renderQueue_->SubmitSprite(handName_[i].get());
		}
	}
	if (isBossNameVisible_) {
		renderQueue_->SubmitSprite(bossName_.get());
	}
}

std::unique_ptr<GameEngine::Sprite> BossHudUI::CreateName(uint32_t texture) {
	// 左上を基準にして、画像全体を使う
	auto sprite = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, nameTextureSize_, Vector2{ 0.0f,0.0f }, Vector4{ 1.0f,1.0f,1.0f,1.0f },
		Vector2{ 0.0f,0.0f }, nameTextureSize_, nameTextureSize_);
	sprite->textureHandle_ = texture;
	return sprite;
}

void BossHudUI::SetName(GameEngine::Sprite* sprite, float barLeft, float barTop) {
	sprite->position_ = { barLeft + nameOffset_.x, barTop + nameOffset_.y };
	sprite->size_ = { nameTextureSize_.x * nameScale_, nameTextureSize_.y * nameScale_ };
	// ムービー中は消して、終わったらフェードインする（ゲージと同じ濃さ）
	sprite->color_ = { 1.0f,1.0f,1.0f,UiFade::GetAlpha() };
	sprite->Update();
}

void BossHudUI::InitGauge(Gauge& gauge) {
	gauge.frame = std::make_unique<Sprite>();
	gauge.back = std::make_unique<Sprite>();
	gauge.effect = std::make_unique<Sprite>();
	gauge.fill = std::make_unique<Sprite>();

	// 白い画像に色を乗せて使う
	gauge.frame->textureHandle_ = texture_;
	gauge.back->textureHandle_ = texture_;
	gauge.effect->textureHandle_ = texture_;
	gauge.fill->textureHandle_ = texture_;
}

void BossHudUI::UpdateGauge(Gauge& gauge, float left, float top, float width, float height,
	float ratio, const Vector4& fillColor, bool isVisible, bool useEffect, float deltaTime) {

	gauge.isVisible = isVisible;
	ratio = (std::clamp)(ratio, 0.0f, 1.0f);

	// -- 遅れて縮む部分 --
	if (useEffect) {
		// 減った瞬間に待ち時間をセット
		if (ratio < gauge.prevRatio) {
			gauge.effectDelayTimer = effectDelay_;
		}

		if (gauge.effectRatio <= ratio) {
			// 回復した時はすぐ追いつく
			gauge.effectRatio = ratio;
		} else if (gauge.effectDelayTimer > 0.0f) {
			gauge.effectDelayTimer -= deltaTime;
		} else {
			// 少しずつ縮む
			gauge.effectRatio = (std::max)(gauge.effectRatio - effectSpeed_ * deltaTime, ratio);
		}
	} else {
		gauge.effectRatio = ratio;
	}
	gauge.prevRatio = ratio;

	// -- 配置 --
	float t = frameThickness_;
	SetRect(gauge.frame.get(), left - t, top - t, width + t * 2.0f, height + t * 2.0f, frameColor_);
	SetRect(gauge.back.get(), left, top, width, height, backColor_);
	SetRect(gauge.effect.get(), left, top, width * gauge.effectRatio, height, effectColor_);
	SetRect(gauge.fill.get(), left, top, width * ratio, height, fillColor);
}

void BossHudUI::SetRect(GameEngine::Sprite* sprite, float left, float top, float width, float height, const Vector4& color) {
	// 基準点に合わせて位置をずらす
	sprite->position_.x = left + width * spriteAnchor_.x;
	sprite->position_.y = top + height * spriteAnchor_.y;
	sprite->size_ = { width, height };
	sprite->color_ = color;
	// ムービー中は消して、終わったらフェードインする
	sprite->color_.w *= UiFade::GetAlpha();
	sprite->Update();
}

void BossHudUI::DrawGauge(const Gauge& gauge) {
	if (!gauge.isVisible) { return; }

	// 奥から順に描画
	renderQueue_->SubmitSprite(gauge.frame.get());
	renderQueue_->SubmitSprite(gauge.back.get());
	renderQueue_->SubmitSprite(gauge.effect.get());
	renderQueue_->SubmitSprite(gauge.fill.get());
}
