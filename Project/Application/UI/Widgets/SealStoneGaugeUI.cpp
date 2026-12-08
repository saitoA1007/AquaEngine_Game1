#include "pch.h"
#include "SealStoneGaugeUI.h"
#include "Application/Stage/SealStone.h"

#include <algorithm>

using namespace GameEngine;

SealStoneGaugeUI::SealStoneGaugeUI(const SealStone* sealStone, const GameEngine::Camera* camera, uint32_t whiteTexture, uint32_t lowerRightTriangle, uint32_t upperLeftTriangle) {
	sealStone_ = sealStone;
	camera_ = camera;
	texture_ = whiteTexture;
	lowerRightTriangle_ = lowerRightTriangle;
	upperLeftTriangle_ = upperLeftTriangle;

	// パラメータ機能
	debugParame_ = std::make_unique<DebugParameter>("SealStoneGauge");
	int index = 0;
	debugParame_->Register("ScreenWidth", screenWidth_, index++, "Screen");
	debugParame_->Register("ScreenHeight", screenHeight_, index++, "Screen");
	index = 0;
	debugParame_->Register("Width", width_, index++, "Bar");
	debugParame_->Register("Height", height_, index++, "Bar");
	debugParame_->Register("FrameThickness", frameThickness_, index++, "Bar");
	debugParame_->Register("Slant", slant_, index++, "Bar");
	debugParame_->Register("FrameColor", frameColor_, index++, "Bar");
	debugParame_->Register("BackColor", backColor_, index++, "Bar");
	debugParame_->Register("FreezeColor", freezeColor_, index++, "Bar");
	debugParame_->Register("FreezeFullColor", freezeFullColor_, index++, "Bar");
	debugParame_->Apply();

	InitSlant(frame_);
	InitSlant(back_);
	InitSlant(fill_);
}

void SealStoneGaugeUI::Initialize() {

}

void SealStoneGaugeUI::Update() {
	debugParame_->ApplyIfDirty();
	isVisible_ = false;
	if (!sealStone_ || !camera_) { return; }

	// 砕けた後と、まだ弾が当たっていない時は出さない
	if (sealStone_->IsBroken()) { return; }
	float rate = sealStone_->GetFreezeRate();
	if (rate <= 0.0f) { return; }

	// 石の頭上を画面の位置にする（バーの真ん中をそこに合わせる）
	Vector2 center;
	if (!WorldToScreen(sealStone_->GetGaugePos(), center)) { return; }
	isVisible_ = true;

	float top = center.y - height_ * 0.5f;
	float bottomLeft = center.x - width_ * 0.5f;
	float t = frameThickness_;
	Vector4 fillColor = sealStone_->IsFrozen() ? freezeFullColor_ : freezeColor_;
	SetSlant(frame_, bottomLeft - t - slant_ * t, top - t, width_ + t * 2.0f, height_ + t * 2.0f, frameColor_);
	SetSlant(back_, bottomLeft, top, width_, height_, backColor_);
	SetSlant(fill_, bottomLeft, top, width_ * (std::clamp)(rate, 0.0f, 1.0f), height_, fillColor);
}

void SealStoneGaugeUI::Draw() {
	if (!isVisible_) { return; }
	DrawSlant(frame_);
	DrawSlant(back_);
	DrawSlant(fill_);
}

void SealStoneGaugeUI::InitSlant(Slant& slant) {
	slant.left = std::make_unique<Sprite>();
	slant.mid = std::make_unique<Sprite>();
	slant.right = std::make_unique<Sprite>();

	// 白い画像に色を乗せて使う（両端は三角の画像）
	slant.left->textureHandle_ = lowerRightTriangle_;
	slant.mid->textureHandle_ = texture_;
	slant.right->textureHandle_ = upperLeftTriangle_;
}

void SealStoneGaugeUI::SetSlant(Slant& slant, float bottomLeft, float top, float width, float height, const Vector4& color) {
	// 上の辺が下の辺より右にずれる量
	float shift = slant_ * height;
	width = (std::max)(width, 0.0f);

	// 左の三角：左下の角から右上へ斜めに上がる
	SetRect(slant.left.get(), bottomLeft, top, shift, height, color);
	// 真ん中の四角
	SetRect(slant.mid.get(), bottomLeft + shift, top, (std::max)(width - shift, 0.0f), height, color);
	// 右の三角：右下の角から右上へ斜めに上がる
	SetRect(slant.right.get(), bottomLeft + (std::max)(width, shift), top, shift, height, color);

	// 長さが0の時は端も出さない
	if (width <= 0.0f) {
		slant.left->size_ = { 0.0f,0.0f };
		slant.right->size_ = { 0.0f,0.0f };
		slant.left->Update();
		slant.right->Update();
	}
}

void SealStoneGaugeUI::SetRect(GameEngine::Sprite* sprite, float left, float top, float width, float height, const Vector4& color) {
	// 左上を基準にする
	sprite->position_ = { left, top };
	sprite->size_ = { width, height };
	sprite->color_ = color;
	sprite->Update();
}

void SealStoneGaugeUI::DrawSlant(const Slant& slant) {
	renderQueue_->SubmitSprite(slant.left.get());
	renderQueue_->SubmitSprite(slant.mid.get());
	renderQueue_->SubmitSprite(slant.right.get());
}

bool SealStoneGaugeUI::WorldToScreen(const Vector3& world, Vector2& screen) const {
	// ビュープロジェクション行列を掛ける
	Matrix4x4 vp = camera_->GetVPMatrix();
	float x = world.x * vp.m[0][0] + world.y * vp.m[1][0] + world.z * vp.m[2][0] + vp.m[3][0];
	float y = world.x * vp.m[0][1] + world.y * vp.m[1][1] + world.z * vp.m[2][1] + vp.m[3][1];
	float w = world.x * vp.m[0][3] + world.y * vp.m[1][3] + world.z * vp.m[2][3] + vp.m[3][3];

	// カメラの後ろにある
	if (w <= 0.0001f) { return false; }

	// -1~1 を画面のピクセルにする（yは上下が逆）
	screen.x = (x / w + 1.0f) * 0.5f * screenWidth_;
	screen.y = (1.0f - y / w) * 0.5f * screenHeight_;
	return true;
}
