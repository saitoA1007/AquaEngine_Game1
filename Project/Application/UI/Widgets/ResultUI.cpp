#include "pch.h"
#include "ResultUI.h"
#include "FPSCounter.h"
#include "Application/Effect/GameSound.h"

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
	index = 0;
	debugParame_->Register("GlitchTime", glitchTime_, index++, "DefeatGlitch");
	debugParame_->Register("IdleAberration", idleAberration_, index++, "DefeatGlitch");
	debugParame_->Register("AppearAberration", appearAberration_, index++, "DefeatGlitch");
	debugParame_->Register("AppearJitter", appearJitter_, index++, "DefeatGlitch");
	debugParame_->Register("SliceShift", sliceShift_, index++, "DefeatGlitch");
	debugParame_->Register("SliceRate", sliceRate_, index++, "DefeatGlitch");
	debugParame_->Register("NoiseCount", noiseCount_, index++, "DefeatGlitch");
	debugParame_->Register("NoiseAlpha", noiseAlpha_, index++, "DefeatGlitch");
	debugParame_->Register("NoiseHeightMax", noiseHeightMax_, index++, "DefeatGlitch");
	debugParame_->Register("NoiseWidthMax", noiseWidthMax_, index++, "DefeatGlitch");
	debugParame_->Register("TwitchIntervalMin", twitchIntervalMin_, index++, "DefeatGlitch");
	debugParame_->Register("TwitchIntervalMax", twitchIntervalMax_, index++, "DefeatGlitch");
	debugParame_->Register("TwitchTime", twitchTime_, index++, "DefeatGlitch");
	debugParame_->Register("TwitchAberration", twitchAberration_, index++, "DefeatGlitch");
	debugParame_->Register("TwitchJitter", twitchJitter_, index++, "DefeatGlitch");
	debugParame_->Register("AberrationRedColor", aberrationRedColor_, index++, "DefeatGlitch");
	debugParame_->Register("AberrationCyanColor", aberrationCyanColor_, index++, "DefeatGlitch");
	index = 0;
	debugParame_->Register("BangTime", bangTime_, index++, "ClearBang");
	debugParame_->Register("BangStartScale", bangStartScale_, index++, "ClearBang");
	debugParame_->Register("BangUnderScale", bangUnderScale_, index++, "ClearBang");
	debugParame_->Register("SettleTime", settleTime_, index++, "ClearBang");
	debugParame_->Register("FadeInTime", bangFadeInTime_, index++, "ClearBang");
	debugParame_->Register("GhostTime", ghostTime_, index++, "ClearBang");
	debugParame_->Register("GhostFarScale", ghostFarScale_, index++, "ClearBang");
	debugParame_->Register("GhostNearScale", ghostNearScale_, index++, "ClearBang");
	debugParame_->Register("GhostFarAlpha", ghostFarAlpha_, index++, "ClearBang");
	debugParame_->Register("GhostNearAlpha", ghostNearAlpha_, index++, "ClearBang");
	debugParame_->Register("FlashTime", flashTime_, index++, "ClearBang");
	debugParame_->Register("FlashAlpha", flashAlpha_, index++, "ClearBang");
	debugParame_->Register("FlashColor", flashColor_, index++, "ClearBang");
	debugParame_->Register("ShakeTime", shakeTime_, index++, "ClearBang");
	debugParame_->Register("ShakeAmount", shakeAmount_, index++, "ClearBang");
	debugParame_->Register("SpreadDelay", spreadDelay_, index++, "ClearBang");
	debugParame_->Register("SpreadTime", spreadTime_, index++, "ClearBang");
	debugParame_->Register("LetterGap", letterGap_, index++, "ClearBang");
	debugParame_->Register("GlowPadding", glowPadding_, index++, "ClearBang");
	debugParame_->Register("GlowHeight", glowHeight_, index++, "ClearBang");
	debugParame_->Apply();

	// 画面いっぱいの物は左上が基準
	dim_ = CreateSprite(textures.white, screenSize_, { 0.0f,0.0f });
	gradient_ = CreateSprite(textures.gradient, screenSize_, { 0.0f,0.0f });
	black_ = CreateSprite(textures.white, screenSize_, { 0.0f,0.0f });

	// 文字（光→縁→塗りの順に重ねる）
	defeatGlow_ = CreateSprite(textures.defeatGlow, titleTextureSize_);
	defeatAberrationRed_ = CreateSprite(textures.defeatFill, titleTextureSize_);
	defeatAberrationCyan_ = CreateSprite(textures.defeatFill, titleTextureSize_);

	// DEFEATの縁と塗りを、横の帯に分ける
	float sliceHeight = titleTextureSize_.y / static_cast<float>(kSliceCount);
	for (int32_t i = 0; i < kSliceCount; i++) {
		Vector2 leftTop = { 0.0f, sliceHeight * static_cast<float>(i) };
		Vector2 cutSize = { titleTextureSize_.x, sliceHeight };
		defeatOutlineSlices_[i] = CreateSubSprite(textures.defeatOutline, leftTop, cutSize, titleTextureSize_);
		defeatFillSlices_[i] = CreateSubSprite(textures.defeatFill, leftTop, cutSize, titleTextureSize_);
	}

	// ノイズの線（白い画像に色を付ける）
	for (int32_t i = 0; i < kNoiseMax; i++) {
		noiseLines_[i] = CreateSprite(textures.white, { 1.0f,1.0f }, { 0.0f,0.5f });
	}

	// CLEARを1文字ずつのマスから切り出す
	Vector2 lettersTextureSize = { letterCellSize_.x * static_cast<float>(kLetterCount), letterCellSize_.y };
	for (int32_t i = 0; i < kLetterCount; i++) {
		Vector2 leftTop = { letterCellSize_.x * static_cast<float>(i), 0.0f };
		clearLetterOutlines_[i] = CreateSubSprite(textures.clearLettersOutline, leftTop, letterCellSize_, lettersTextureSize);
		clearLetterFills_[i] = CreateSubSprite(textures.clearLettersFill, leftTop, letterCellSize_, lettersTextureSize);
		clearGhosts_[0][i] = CreateSubSprite(textures.clearLettersFill, leftTop, letterCellSize_, lettersTextureSize);
		clearGhosts_[1][i] = CreateSubSprite(textures.clearLettersFill, leftTop, letterCellSize_, lettersTextureSize);
	}
	clearGlowBand_ = CreateSprite(textures.clearGlowBand, { 1024.0f,256.0f });
	flash_ = CreateSprite(textures.white, screenSize_, { 0.0f,0.0f });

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
	twitchTimer_ = Random(twitchIntervalMin_, twitchIntervalMax_);
	twitchRemain_ = 0.0f;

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
	float deltaTime = FpsCounter::GetDeltaTime();
	showTimer_ += deltaTime;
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
		// 選ぶ物が変わったら音を鳴らす（選択肢が1つの時は鳴らさない）
		if (count > 1 && ((isUp && !wasUp_) || (isDown && !wasDown_))) {
			GameSound::Play("cursor");
		}
		wasUp_ = isUp;
		wasDown_ = isDown;

		if (inputCommand_->IsCommandActive("Decision")) {
			isDecided_ = true;
			GameSound::Play("decision");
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

	// -- 文字 --
	if (type_ == Type::kDefeat) {
		UpdateDefeatTitle(deltaTime);
	} else {
		UpdateClearTitle();
	}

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
			// 左右にゆらゆら揺らす
			float sway = std::sin(showTimer_ * cursorSwaySpeed_ * 2.0f * 3.14159265f) * cursorSwayAmount_;
			Vector2 cursorPos = { center.x + cursorOffset_.x + sway, center.y + cursorOffset_.y };
			SetSprite(cursor_.get(), cursorPos, { cursorSize_, cursorSize_ }, { 1.0f,1.0f,1.0f,appear });
		}
	}
}

void ResultUI::Draw() {
	if (isShowing_) {
		renderQueue_->SubmitSprite(dim_.get());
		renderQueue_->SubmitSprite(gradient_.get());
		if (type_ == Type::kDefeat) {
			// 光→色ずれ→縁→塗り→ノイズの順に重ねる
			renderQueue_->SubmitSprite(defeatGlow_.get());
			renderQueue_->SubmitSprite(defeatAberrationRed_.get());
			renderQueue_->SubmitSprite(defeatAberrationCyan_.get());
			for (int32_t i = 0; i < kSliceCount; i++) {
				renderQueue_->SubmitSprite(defeatOutlineSlices_[i].get());
			}
			for (int32_t i = 0; i < kSliceCount; i++) {
				renderQueue_->SubmitSprite(defeatFillSlices_[i].get());
			}
			for (int32_t i = 0; i < kNoiseMax; i++) {
				renderQueue_->SubmitSprite(noiseLines_[i].get());
			}
		} else {
			// 残像→光→縁→塗り→フラッシュの順に重ねる
			for (int32_t g = 0; g < 2; g++) {
				for (int32_t i = 0; i < kLetterCount; i++) {
					renderQueue_->SubmitSprite(clearGhosts_[g][i].get());
				}
			}
			renderQueue_->SubmitSprite(clearGlowBand_.get());
			for (int32_t i = 0; i < kLetterCount; i++) {
				renderQueue_->SubmitSprite(clearLetterOutlines_[i].get());
			}
			for (int32_t i = 0; i < kLetterCount; i++) {
				renderQueue_->SubmitSprite(clearLetterFills_[i].get());
			}
			renderQueue_->SubmitSprite(flash_.get());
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

std::unique_ptr<GameEngine::Sprite> ResultUI::CreateSubSprite(uint32_t texture, const Vector2& leftTop, const Vector2& cutSize, const Vector2& textureSize) {
	auto sprite = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, cutSize, Vector2{ 0.5f,0.5f }, Vector4{ 1.0f,1.0f,1.0f,1.0f },
		leftTop, cutSize, textureSize);
	sprite->textureHandle_ = texture;
	return sprite;
}

void ResultUI::UpdateDefeatTitle(float deltaTime) {
	const Look& look = GetLook();

	// 出てすぐは派手に崩れる（時間とともに弱くなる）
	float glitch = 0.0f;
	if (showTimer_ < glitchTime_ && glitchTime_ > 0.0f) {
		glitch = 1.0f - (showTimer_ / glitchTime_) * 0.6f;
	}

	// 出た後は、たまに小さくずれるだけ
	float twitch = UpdateTwitch(deltaTime);

	// だんだん見えてくる。崩れが強い間はチラつく
	float appear = (appearTime_ > 0.0f) ? (std::min)(showTimer_ / appearTime_, 1.0f) : 1.0f;
	float flicker = 1.0f;
	if (glitch > 0.5f) {
		float r = Random(0.0f, 1.0f);
		if (r < 0.2f) {
			flicker = 0.0f;
		} else if (r < 0.45f) {
			flicker = 0.4f;
		}
	}
	float alpha = appear * flicker;

	// 色ずれの量と、全体の揺れ
	float aberration = idleAberration_ + appearAberration_ * glitch + twitchAberration_ * twitch;
	float twitchSide = (Random(0.0f, 1.0f) < 0.5f) ? -1.0f : 1.0f;
	Vector2 jitter = {
		Random(-1.0f, 1.0f) * appearJitter_.x * glitch + twitchSide * twitchJitter_ * twitch,
		Random(-1.0f, 1.0f) * appearJitter_.y * glitch
	};
	Vector2 center = { titlePosition_.x + jitter.x, titlePosition_.y + jitter.y };
	Vector2 size = { titleTextureSize_.x * titleScale_, titleTextureSize_.y * titleScale_ };

	// 光
	Vector4 glowColor = look.title.glow;
	glowColor.w *= alpha;
	SetSprite(defeatGlow_.get(), center, size, glowColor);

	// 色ずれ（赤は左、水色は右）
	Vector4 redColor = aberrationRedColor_;
	Vector4 cyanColor = aberrationCyanColor_;
	redColor.w *= alpha;
	cyanColor.w *= alpha;
	SetSprite(defeatAberrationRed_.get(), { center.x - aberration, center.y }, size, redColor);
	SetSprite(defeatAberrationCyan_.get(), { center.x + aberration, center.y }, size, cyanColor);

	// 縁と塗りの帯（崩れている間だけ、帯ごとに横へずらす）
	Vector4 outlineColor = look.title.outline;
	Vector4 fillColor = look.title.fill;
	outlineColor.w *= alpha;
	fillColor.w *= alpha;
	float sliceHeight = size.y / static_cast<float>(kSliceCount);
	for (int32_t i = 0; i < kSliceCount; i++) {
		float shift = 0.0f;
		if (glitch > 0.0f && Random(0.0f, 1.0f) < sliceRate_ * glitch) {
			shift = Random(-1.0f, 1.0f) * sliceShift_ * glitch;
		}
		float y = center.y - size.y * 0.5f + sliceHeight * (static_cast<float>(i) + 0.5f);
		SetSprite(defeatOutlineSlices_[i].get(), { center.x + shift, y }, { size.x, sliceHeight }, outlineColor);
		SetSprite(defeatFillSlices_[i].get(), { center.x + shift, y }, { size.x, sliceHeight }, fillColor);
	}

	// ノイズの線（崩れが強い間だけ）
	int32_t noiseNum = 0;
	if (glitch > 0.3f) {
		noiseNum = (std::min)(static_cast<int32_t>(static_cast<float>(noiseCount_) * glitch), kNoiseMax);
	}
	for (int32_t i = 0; i < kNoiseMax; i++) {
		if (i >= noiseNum) {
			SetSprite(noiseLines_[i].get(), { 0.0f,0.0f }, { 1.0f,1.0f }, { 0.0f,0.0f,0.0f,0.0f });
			continue;
		}
		// 文字のあたりに、横長の線を出す（色は赤・水色・白から選ぶ）
		float x = Random(center.x - size.x * 0.5f, center.x);
		float y = Random(center.y - size.y * 0.5f, center.y + size.y * 0.5f);
		float width = Random(noiseWidthMax_ * 0.1f, noiseWidthMax_);
		float height = Random(1.0f, noiseHeightMax_);
		Vector4 color = { 1.0f,1.0f,1.0f,noiseAlpha_ * glitch };
		float pick = Random(0.0f, 3.0f);
		if (pick < 1.0f) {
			color = { aberrationRedColor_.x, aberrationRedColor_.y, aberrationRedColor_.z, color.w };
		} else if (pick < 2.0f) {
			color = { aberrationCyanColor_.x, aberrationCyanColor_.y, aberrationCyanColor_.z, color.w };
		}
		SetSprite(noiseLines_[i].get(), { x, y }, { width, height }, color);
	}
}

void ResultUI::UpdateClearTitle() {
	const Look& look = GetLook();
	float t = showTimer_;

	// バァン：大きい所から一気に縮んで、少し行き過ぎてから戻る
	float scale = 1.0f;
	if (t < bangTime_ && bangTime_ > 0.0f) {
		scale = bangStartScale_ + (bangUnderScale_ - bangStartScale_) * EaseOutCubic(t / bangTime_);
	} else if (t < bangTime_ + settleTime_ && settleTime_ > 0.0f) {
		scale = bangUnderScale_ + (1.0f - bangUnderScale_) * EaseOutCubic((t - bangTime_) / settleTime_);
	}
	float alpha = (bangFadeInTime_ > 0.0f) ? (std::min)(t / bangFadeInTime_, 1.0f) : 1.0f;

	// 揺れ（だんだん弱くなる）
	float shakeRate = (shakeTime_ > 0.0f) ? (std::max)(1.0f - t / shakeTime_, 0.0f) : 0.0f;
	Vector2 shake = { Random(-1.0f, 1.0f) * shakeAmount_.x * shakeRate, Random(-1.0f, 1.0f) * shakeAmount_.y * shakeRate };

	// 開く割合
	float spread = (spreadTime_ > 0.0f) ? (t - spreadDelay_) / spreadTime_ : 1.0f;
	spread = EaseOutCubic((std::min)((std::max)(spread, 0.0f), 1.0f));

	// 開いた後の、各文字の真ん中の位置（Eを0にして、すき間が同じになるように外へ並べる）
	float finalX[kLetterCount] = {};
	int32_t centerIndex = kLetterCount / 2;
	finalX[centerIndex] = 0.0f;
	for (int32_t i = centerIndex + 1; i < kLetterCount; i++) {
		finalX[i] = finalX[i - 1] + letterWidth_[i - 1] * 0.5f + letterGap_ + letterWidth_[i] * 0.5f;
	}
	for (int32_t i = centerIndex - 1; i >= 0; i--) {
		finalX[i] = finalX[i + 1] - letterWidth_[i + 1] * 0.5f - letterGap_ - letterWidth_[i] * 0.5f;
	}

	// 色
	Vector4 glowColor = look.title.glow;
	Vector4 outlineColor = look.title.outline;
	Vector4 fillColor = look.title.fill;
	glowColor.w *= alpha;
	outlineColor.w *= alpha;
	fillColor.w *= alpha;

	// 残像の濃さ（出てすぐだけ）
	float ghostRate = (t < ghostTime_) ? alpha : 0.0f;
	float ghostScales[2] = { ghostFarScale_, ghostNearScale_ };
	float ghostAlphas[2] = { ghostFarAlpha_, ghostNearAlpha_ };

	float drawScale = titleScale_ * scale;
	// 文字全体の左端と右端（後ろの光の幅に使う）
	float leftEdge = 0.0f;
	float rightEdge = 0.0f;

	for (int32_t i = 0; i < kLetterCount; i++) {
		// 文字の真ん中を、元の位置から開いた位置へ動かす
		float letterX = letterCenterX_[i] + (finalX[i] - letterCenterX_[i]) * spread;
		// マスの真ん中は、文字の真ん中から少しずれている
		float cellX = letterX - (letterCenterX_[i] - letterCellX_[i]);

		// 両端の文字から、文字全体の幅を求める
		if (i == 0) {
			leftEdge = letterX - letterWidth_[i] * 0.5f;
		}
		if (i == kLetterCount - 1) {
			rightEdge = letterX + letterWidth_[i] * 0.5f;
		}

		Vector2 pos = { titlePosition_.x + cellX * drawScale + shake.x, titlePosition_.y + shake.y };
		Vector2 size = { letterCellSize_.x * drawScale, letterCellSize_.y * drawScale };
		SetSprite(clearLetterOutlines_[i].get(), pos, size, outlineColor);
		SetSprite(clearLetterFills_[i].get(), pos, size, fillColor);

		// 残像は、もっと大きく薄く重ねる
		for (int32_t g = 0; g < 2; g++) {
			float ghostScale = drawScale * ghostScales[g];
			Vector2 ghostPos = { titlePosition_.x + cellX * ghostScale + shake.x, titlePosition_.y + shake.y };
			Vector2 ghostSize = { letterCellSize_.x * ghostScale, letterCellSize_.y * ghostScale };
			Vector4 ghostColor = fillColor;
			ghostColor.w = ghostAlphas[g] * ghostRate;
			SetSprite(clearGhosts_[g][i].get(), ghostPos, ghostSize, ghostColor);
		}
	}

	// 後ろの光（文字全体の幅＋余白に伸ばす）
	float bandCenterX = (leftEdge + rightEdge) * 0.5f * drawScale;
	float bandWidth = (rightEdge - leftEdge) * drawScale + glowPadding_ * scale;
	Vector2 bandPos = { titlePosition_.x + bandCenterX + shake.x, titlePosition_.y + shake.y };
	SetSprite(clearGlowBand_.get(), bandPos, { bandWidth, glowHeight_ * scale }, glowColor);

	// 白いフラッシュ
	float flashRate = (flashTime_ > 0.0f) ? (std::max)(1.0f - t / flashTime_, 0.0f) : 0.0f;
	Vector4 flashColor = flashColor_;
	flashColor.w = flashAlpha_ * flashRate;
	SetSprite(flash_.get(), { 0.0f,0.0f }, screenSize_, flashColor);
}

float ResultUI::UpdateTwitch(float deltaTime) {
	// 出る時の崩れが終わるまでは数えない
	if (showTimer_ < glitchTime_) { return 0.0f; }

	// ずれている間
	if (twitchRemain_ > 0.0f) {
		twitchRemain_ -= deltaTime;
		return 1.0f;
	}

	// 時間が来たら、少しだけずらす
	twitchTimer_ -= deltaTime;
	if (twitchTimer_ <= 0.0f) {
		twitchTimer_ = Random(twitchIntervalMin_, twitchIntervalMax_);
		twitchRemain_ = twitchTime_;
		return 1.0f;
	}
	return 0.0f;
}

float ResultUI::Random(float min, float max) {
	if (max <= min) { return min; }
	std::uniform_real_distribution<float> dist(min, max);
	return dist(randomEngine_);
}

float ResultUI::EaseOutCubic(float t) const {
	float inv = 1.0f - t;
	return 1.0f - inv * inv * inv;
}
