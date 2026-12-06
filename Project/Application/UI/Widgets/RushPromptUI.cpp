#include "pch.h"
#include "RushPromptUI.h"
#include "FPSCounter.h"
#include "Application/Player/Player.h"
#include "Application/Player/IRushTarget.h"

#include <cmath>
#include <algorithm>
#include <Windows.h>
#include <Xinput.h>
#include "Application/Common/UiFade.h"
#pragma comment(lib, "xinput.lib")

using namespace GameEngine;

RushPromptUI::RushPromptUI(const Player* player, const GameEngine::Camera* camera, uint32_t whiteTexture, uint32_t spaceTexture, uint32_t rbTexture) {
	player_ = player;
	camera_ = camera;

	whiteTexture_ = whiteTexture;

	// ボタンのスプライトを作る
	spaceButton_ = std::make_unique<Sprite>();
	spaceButton_->textureHandle_ = spaceTexture;
	rbButton_ = std::make_unique<Sprite>();
	rbButton_->textureHandle_ = rbTexture;

	// パラメータ機能
	debugParame_ = std::make_unique<DebugParameter>("RushPrompt");
	int index = 0;
	debugParame_->Register("ScreenWidth", screenWidth_, index++, "Screen");
	debugParame_->Register("ScreenHeight", screenHeight_, index++, "Screen");
	debugParame_->Register("SpriteAnchor", spriteAnchor_, index++, "Screen");
	index = 0;
	debugParame_->Register("Size", ringSize_, index++, "Ring");
	debugParame_->Register("Thickness", ringThickness_, index++, "Ring");
	debugParame_->Register("SegmentCount", ringSegmentCount_, index++, "Ring");
	debugParame_->Register("Color", ringColor_, index++, "Ring");
	index = 0;
	debugParame_->Register("OffsetY", buttonOffsetY_, index++, "Button");
	debugParame_->Register("SpaceSize", spaceButtonSize_, index++, "Button");
	debugParame_->Register("RBSize", rbButtonSize_, index++, "Button");
	debugParame_->Register("PulseSpeed", buttonPulseSpeed_, index++, "Button");
	debugParame_->Register("PulseAmount", buttonPulseAmount_, index++, "Button");
	debugParame_->Register("PadCheckInterval", padCheckInterval_, index++, "Button");
	debugParame_->Apply();

	// リングの棒を作る
	RebuildRingSegments();

	// 最初に一回調べておく
	isPad_ = IsPadConnected();
}

void RushPromptUI::Initialize() {

}

void RushPromptUI::Update() {
	debugParame_->ApplyIfDirty();

	// 棒の本数が変わったら作り直す
	if (static_cast<int32_t>(ringSegments_.size()) != ringSegmentCount_) {
		RebuildRingSegments();
	}

	// スローや一時停止中も動くように実時間を使う
	float deltaTime = FpsCounter::GetDeltaTime();
	pulseTimer_ += deltaTime;

	// パッドがつながっているかをたまに調べる
	padCheckTimer_ -= deltaTime;
	if (padCheckTimer_ <= 0.0f) {
		padCheckTimer_ = padCheckInterval_;
		isPad_ = IsPadConnected();
	}

	// 狙える相手がいなければ出さない
	isVisible_ = false;
	if (!player_ || !camera_) { return; }
	const IRushTarget* target = player_->GetRushTarget();
	if (!target) { return; }

	// 相手の位置を画面の位置にする
	Vector2 center;
	if (!WorldToScreen(target->GetRushPosition(), center)) { return; }
	isVisible_ = true;

	// -- リング：解けるまでの残り時間で、真上から時計回りに欠けていく --
	float rate = target->GetRushTimeRate();
	float radius = ringSize_ * 0.5f;
	float pi = 3.14159265f;
	int32_t count = static_cast<int32_t>(ringSegments_.size());
	float step = pi * 2.0f / static_cast<float>(count);
	// 真上の角度（画面はyが下向きなので、角度を増やすと時計回り）
	float topAngle = -pi * 0.5f;
	// 欠けた所の角度（真上からここまでが欠けている）
	float lostAngle = topAngle + (1.0f - rate) * pi * 2.0f;

	firstVisibleSegment_ = count;
	for (int32_t i = 0; i < count; i++) {
		// この棒の始まりと終わりの角度
		float startAngle = topAngle + static_cast<float>(i) * step;
		float endAngle = startAngle + step;

		// 全部欠けている棒は出さない
		if (endAngle <= lostAngle) { continue; }
		if (firstVisibleSegment_ == count) { firstVisibleSegment_ = i; }

		// 境目の棒は、欠けていない所だけの長さにする（これで欠けていく先端が滑らかに動く）
		float visibleStart = (std::max)(startAngle, lostAngle);
		float visibleAngle = endAngle - visibleStart;
		float angle = (visibleStart + endAngle) * 0.5f;
		// 隙間ができないように少し長くする
		float segmentLength = radius * visibleAngle + 1.0f;

		Sprite* segment = ringSegments_[i].get();
		segment->position_ = { center.x + std::cos(angle) * radius, center.y + std::sin(angle) * radius };
		segment->size_ = { segmentLength, ringThickness_ };
		// 円に沿う向きにする
		segment->rotate_ = angle + pi * 0.5f;
		segment->color_ = ringColor_;
		// ムービー中は消して、終わったらフェードインする
		segment->color_.w *= UiFade::GetAlpha();
		segment->Update();
	}

	// -- ボタン：相手の上で拡大縮小させて目立たせる --
	float pulse = 1.0f + std::sin(pulseTimer_ * buttonPulseSpeed_) * buttonPulseAmount_;
	Vector2 buttonCenter = { center.x, center.y - buttonOffsetY_ };
	Vector4 white = { 1.0f,1.0f,1.0f,1.0f };
	SetSprite(spaceButton_.get(), buttonCenter, { spaceButtonSize_.x * pulse, spaceButtonSize_.y * pulse }, white);
	SetSprite(rbButton_.get(), buttonCenter, { rbButtonSize_.x * pulse, rbButtonSize_.y * pulse }, white);
}

void RushPromptUI::Draw() {
	if (!isVisible_) { return; }
	// ムービー中は出さない
	if (!UiFade::IsVisible()) { return; }

	// 欠けていないリングの棒（欠けるのは前の方からなので、後ろの棒だけ出す）
	int32_t count = static_cast<int32_t>(ringSegments_.size());
	for (int32_t i = firstVisibleSegment_; i < count; i++) {
		renderQueue_->SubmitSprite(ringSegments_[i].get());
	}
	// パッドならRB、キーボードならSpace
	if (isPad_) {
		renderQueue_->SubmitSprite(rbButton_.get());
	} else {
		renderQueue_->SubmitSprite(spaceButton_.get());
	}
}

bool RushPromptUI::WorldToScreen(const Vector3& world, Vector2& screen) const {
	// ビュープロジェクション行列を掛ける
	Matrix4x4 vp = camera_->GetVPMatrix();
	float x = world.x * vp.m[0][0] + world.y * vp.m[1][0] + world.z * vp.m[2][0] + vp.m[3][0];
	float y = world.x * vp.m[0][1] + world.y * vp.m[1][1] + world.z * vp.m[2][1] + vp.m[3][1];
	float w = world.x * vp.m[0][3] + world.y * vp.m[1][3] + world.z * vp.m[2][3] + vp.m[3][3];

	// カメラの後ろにある
	if (w <= 0.0001f) { return false; }

	// -1~1 を画面のピクセルにする（yは上下が逆）
	float ndcX = x / w;
	float ndcY = y / w;
	screen.x = (ndcX + 1.0f) * 0.5f * screenWidth_;
	screen.y = (1.0f - ndcY) * 0.5f * screenHeight_;
	return true;
}

void RushPromptUI::RebuildRingSegments() {
	// 少なすぎると円にならないので最低限の本数にする
	ringSegmentCount_ = (std::max)(ringSegmentCount_, 8);

	// 中心を基準にして、その場で回せるようにする
	ringSegments_.clear();
	for (int32_t i = 0; i < ringSegmentCount_; i++) {
		auto segment = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, Vector2{ 1.0f,1.0f }, Vector2{ 0.5f,0.5f });
		segment->textureHandle_ = whiteTexture_;
		ringSegments_.push_back(std::move(segment));
	}
	firstVisibleSegment_ = ringSegmentCount_;
}

bool RushPromptUI::IsPadConnected() const {
	XINPUT_STATE state{};
	return XInputGetState(0, &state) == ERROR_SUCCESS;
}

void RushPromptUI::SetSprite(GameEngine::Sprite* sprite, const Vector2& center, const Vector2& size, const Vector4& color) {
	// 中心から左上を出して、基準点に合わせてずらす
	float left = center.x - size.x * 0.5f;
	float top = center.y - size.y * 0.5f;
	sprite->position_.x = left + size.x * spriteAnchor_.x;
	sprite->position_.y = top + size.y * spriteAnchor_.y;
	sprite->size_ = size;
	sprite->color_ = color;
	// ムービー中は消して、終わったらフェードインする
	sprite->color_.w *= UiFade::GetAlpha();
	sprite->Update();
}
