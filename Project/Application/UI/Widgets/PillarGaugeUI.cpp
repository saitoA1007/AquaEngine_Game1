#include "pch.h"
#include "PillarGaugeUI.h"
#include "Application/Boss/Pillar/PillarManager.h"

#include <cmath>
#include <algorithm>
#include "Application/Common/UiFade.h"

using namespace GameEngine;

PillarGaugeUI::PillarGaugeUI(const PillarManager* pillarManager, const GameEngine::Camera* camera, uint32_t ringTexture) {
	pillarManager_ = pillarManager;
	camera_ = camera;
	ringTexture_ = ringTexture;

	// パラメータ機能
	debugParame_ = std::make_unique<DebugParameter>("PillarGauge");
	int index = 0;
	debugParame_->Register("ScreenWidth", screenWidth_, index++, "Screen");
	debugParame_->Register("ScreenHeight", screenHeight_, index++, "Screen");
	index = 0;
	debugParame_->Register("OffsetY", offsetY_, index++, "Ring");
	debugParame_->Register("Size", size_, index++, "Ring");
	debugParame_->Register("BackColor", backColor_, index++, "Ring");
	debugParame_->Register("FreezeColor", freezeColor_, index++, "Ring");
	debugParame_->Register("FrozenColor", frozenColor_, index++, "Ring");
	debugParame_->Apply();

	RebuildRings();
}

void PillarGaugeUI::Initialize() {

}

void PillarGaugeUI::Update() {
	debugParame_->ApplyIfDirty();
	if (!pillarManager_ || !camera_) { return; }

	// 柱の数が変わったら作り直す
	const std::vector<IcePillar*>& pillars = pillarManager_->GetPillars();
	if (rings_.size() != pillars.size()) {
		RebuildRings();
	}

	for (size_t i = 0; i < pillars.size(); i++) {
		IcePillar* pillar = pillars[i];
		Ring& ring = rings_[i];
		ring.isVisible = false;

		// 立っていて、凍っているか弾が当たっている柱だけ出す
		if (!pillar->IsStanding()) { continue; }
		bool isFrozen = pillar->IsFrozen();
		float freezeRate = pillar->GetFreezeRate();
		if (!isFrozen && freezeRate <= 0.0f) { continue; }

		// 柱の上の位置を画面の位置にする
		Vector3 top = pillar->GetTopPos();
		top.y += offsetY_;
		Vector2 center;
		if (!WorldToScreen(top, center)) { continue; }
		ring.isVisible = true;

		// 後ろの円は満タンのコマ
		SetFrame(ring.back.get(), 1.0f);
		SetSprite(ring.back.get(), center, backColor_);

		// 前の円は溜まり具合のコマ
		float rate = isFrozen ? pillar->GetThawRate() : freezeRate;
		ring.isFillVisible = rate > 0.0f;
		SetFrame(ring.fill.get(), rate);
		SetSprite(ring.fill.get(), center, isFrozen ? frozenColor_ : freezeColor_);
	}
}

void PillarGaugeUI::Draw() {
	// ムービー中は出さない
	if (!UiFade::IsVisible()) { return; }

	for (Ring& ring : rings_) {
		if (!ring.isVisible) { continue; }
		renderQueue_->SubmitSprite(ring.back.get());
		if (ring.isFillVisible) {
			renderQueue_->SubmitSprite(ring.fill.get());
		}
	}
}

void PillarGaugeUI::RebuildRings() {
	size_t pillarCount = pillarManager_ ? pillarManager_->GetPillars().size() : 0;
	float textureSize = frameSize_ * static_cast<float>(frameGrid_);

	rings_.clear();
	rings_.resize(pillarCount);
	for (Ring& ring : rings_) {
		// 中心を基準にして、画像の1コマ分だけ切り出して使う
		ring.back = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, Vector2{ size_,size_ }, Vector2{ 0.5f,0.5f }, Vector4{ 1.0f,1.0f,1.0f,1.0f },
			Vector2{ 0.0f,0.0f }, Vector2{ frameSize_,frameSize_ }, Vector2{ textureSize,textureSize });
		ring.back->textureHandle_ = ringTexture_;
		ring.fill = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, Vector2{ size_,size_ }, Vector2{ 0.5f,0.5f }, Vector4{ 1.0f,1.0f,1.0f,1.0f },
			Vector2{ 0.0f,0.0f }, Vector2{ frameSize_,frameSize_ }, Vector2{ textureSize,textureSize });
		ring.fill->textureHandle_ = ringTexture_;
	}
}

void PillarGaugeUI::SetFrame(GameEngine::Sprite* sprite, float rate) {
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

void PillarGaugeUI::SetSprite(GameEngine::Sprite* sprite, const Vector2& center, const Vector4& color) {
	sprite->position_ = center;
	sprite->size_ = { size_, size_ };
	sprite->color_ = color;
	// ムービー中は消して、終わったらフェードインする
	sprite->color_.w *= UiFade::GetAlpha();
	sprite->Update();
}

bool PillarGaugeUI::WorldToScreen(const Vector3& world, Vector2& screen) const {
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
