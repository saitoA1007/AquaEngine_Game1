#include "pch.h"
#include "MinimapUI.h"
#include "Application/Player/Player.h"
#include "Application/Boss/Boss.h"
#include "Application/Boss/Pillar/PillarManager.h"
#include "Application/Stage/SealStone.h"
#include "Application/Common/UiFade.h"

#include <cmath>

using namespace GameEngine;

MinimapUI::MinimapUI(const Player* player, Boss* boss, const PillarManager* pillarManager, const Textures& textures) {
	player_ = player;
	boss_ = boss;
	pillarManager_ = pillarManager;
	textures_ = textures;

	// パラメータ機能
	debugParame_ = std::make_unique<DebugParameter>("Minimap");
	int index = 0;
	debugParame_->Register("Position", position_, index++, "Layout");
	debugParame_->Register("Size", size_, index++, "Layout");
	debugParame_->Register("Opacity", opacity_, index++, "Layout");
	index = 0;
	debugParame_->Register("Center", stageCenter_, index++, "Stage");
	debugParame_->Register("Radius", stageRadius_, index++, "Stage");
	debugParame_->Register("BaseFillRate", baseFillRate_, index++, "Stage");
	index = 0;
	debugParame_->Register("PlayerSize", playerSize_, index++, "Icon");
	debugParame_->Register("BossSize", bossSize_, index++, "Icon");
	debugParame_->Register("HandSize", handSize_, index++, "Icon");
	debugParame_->Register("PillarSize", pillarSize_, index++, "Icon");
	debugParame_->Register("ArrowRotateOffset", arrowRotateOffset_, index++, "Icon");
	debugParame_->Register("BossColor", bossColor_, index++, "Icon");
	debugParame_->Register("HandColor", handColor_, index++, "Icon");
	debugParame_->Register("PillarColor", pillarColor_, index++, "Icon");
	debugParame_->Register("FrozenPillarColor", frozenPillarColor_, index++, "Icon");
	debugParame_->Apply();

	// 背景（中心が基準）
	base_ = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, Vector2{ size_,size_ }, Vector2{ 0.5f,0.5f });
	base_->textureHandle_ = textures_.base;

	// アイコン
	InitIcon(playerIcon_, textures_.arrow);
	InitIcon(bossIcon_, textures_.dot);
	InitIcon(sealStoneIcon_, textures_.dot);
	InitIcon(handIcons_[0], textures_.dot);
	InitIcon(handIcons_[1], textures_.dot);
	RebuildPillars();
}

void MinimapUI::Initialize() {

}

void MinimapUI::Update() {
	debugParame_->ApplyIfDirty();

	// ムービー中は消して、終わったらフェードインする（ほかのUIと同じ濃さ）
	alpha_ = opacity_ * UiFade::GetAlpha() * extraAlpha_;

	// 背景
	base_->position_ = position_;
	base_->size_ = { size_, size_ };
	base_->color_ = { 1.0f,1.0f,1.0f,alpha_ };
	base_->Update();

	// 柱（奥に出すので先に置く。立っている柱だけ）
	if (pillarManager_) {
		const std::vector<IcePillar*>& pillars = pillarManager_->GetPillars();
		if (pillarIcons_.size() != pillars.size()) {
			RebuildPillars();
		}
		for (size_t i = 0; i < pillars.size(); i++) {
			const IcePillar* pillar = pillars[i];
			pillarIcons_[i].isVisible = pillar->IsStanding();
			if (!pillarIcons_[i].isVisible) { continue; }
			const Vector4& color = pillar->IsFrozen() ? frozenPillarColor_ : pillarColor_;
			SetIcon(pillarIcons_[i], pillar->GetGroundPos(), pillarSize_, color);
		}
	}

	// ボスと手
	bossIcon_.isVisible = false;
	handIcons_[0].isVisible = false;
	handIcons_[1].isVisible = false;
	if (boss_ && !boss_->IsBossDead()) {
		if (boss_->GetPhase() == Boss::Phase::kFirst) {
			// 第1フェーズは、倒れていない手だけ
			HandController* controller = boss_->GetHandController();
			for (int i = 0; i < 2; i++) {
				BossHand* hand = controller ? controller->GetHand(static_cast<HandSide>(i)) : nullptr;
				// 止めて隠している間（タイトル・チュートリアル）も出さない
				handIcons_[i].isVisible = hand && hand->IsActive() && !hand->IsStun();
				if (handIcons_[i].isVisible) {
					SetIcon(handIcons_[i], hand->GetPos(), handSize_, handColor_);
				}
			}
		} else {
			// 第2フェーズはボス本体（手は横に付いているので出さない）
			bossIcon_.isVisible = true;
			SetIcon(bossIcon_, boss_->GetPos(), bossSize_, bossColor_);
		}
	}

	// 封印石（見せている間だけ。ボスと同じ見た目）
	sealStoneIcon_.isVisible = sealStone_ && sealStone_->IsVisible() && !sealStone_->IsBroken();
	if (sealStoneIcon_.isVisible) {
		SetIcon(sealStoneIcon_, sealStone_->GetRushPosition(), bossSize_, bossColor_);
	}

	// プレイヤー（向いている方へ矢じりを回す）
	playerIcon_.isVisible = player_ != nullptr;
	if (player_) {
		Vector3 forward = player_->GetForward();
		float rotate = std::atan2(forward.x, forward.z) + arrowRotateOffset_;
		SetIcon(playerIcon_, player_->GetPos(), playerSize_, { 1.0f,1.0f,1.0f,1.0f }, rotate);
	}
}

void MinimapUI::Draw() {
	// ムービー中は出さない
	if (alpha_ <= 0.0f) { return; }

	// 奥から順に（背景→柱→手とボス→プレイヤー）
	renderQueue_->SubmitSprite(base_.get());
	for (Icon& icon : pillarIcons_) {
		if (icon.isVisible) { renderQueue_->SubmitSprite(icon.sprite.get()); }
	}
	for (Icon& icon : handIcons_) {
		if (icon.isVisible) { renderQueue_->SubmitSprite(icon.sprite.get()); }
	}
	if (bossIcon_.isVisible) { renderQueue_->SubmitSprite(bossIcon_.sprite.get()); }
	if (sealStoneIcon_.isVisible) { renderQueue_->SubmitSprite(sealStoneIcon_.sprite.get()); }
	if (playerIcon_.isVisible) { renderQueue_->SubmitSprite(playerIcon_.sprite.get()); }
}

void MinimapUI::InitIcon(Icon& icon, uint32_t texture) {
	// 中心を基準にして、その場で回せるようにする
	icon.sprite = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, Vector2{ 16.0f,16.0f }, Vector2{ 0.5f,0.5f });
	icon.sprite->textureHandle_ = texture;
}

void MinimapUI::SetIcon(Icon& icon, const Vector3& worldPos, float size, const Vector4& color, float rotate) {
	icon.sprite->position_ = WorldToMap(worldPos);
	icon.sprite->size_ = { size, size };
	icon.sprite->rotate_ = rotate;
	icon.sprite->color_ = { color.x, color.y, color.z, color.w * alpha_ };
	icon.sprite->Update();
}

Vector2 MinimapUI::WorldToMap(const Vector3& worldPos) const {
	// マップの円の半径（ピクセル）
	float mapRadius = size_ * 0.5f * baseFillRate_;
	float scale = (stageRadius_ > 0.0f) ? mapRadius / stageRadius_ : 0.0f;

	// ステージの中心からのずれ（画面は下向きが＋なので、zは反対にする）
	float dx = worldPos.x - stageCenter_.x;
	float dz = worldPos.z - stageCenter_.z;

	// マップの円からはみ出さないようにする
	float length = std::sqrt(dx * dx + dz * dz);
	if (length > stageRadius_ && length > 0.0001f) {
		dx = dx / length * stageRadius_;
		dz = dz / length * stageRadius_;
	}
	return { position_.x + dx * scale, position_.y - dz * scale };
}

void MinimapUI::RebuildPillars() {
	size_t count = pillarManager_ ? pillarManager_->GetPillars().size() : 0;
	pillarIcons_.clear();
	pillarIcons_.resize(count);
	for (Icon& icon : pillarIcons_) {
		InitIcon(icon, textures_.diamond);
	}
}
