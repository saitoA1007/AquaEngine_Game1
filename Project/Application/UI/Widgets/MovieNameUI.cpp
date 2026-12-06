#include "pch.h"
#include "MovieNameUI.h"
#include "Application/Boss/Boss.h"

#include <cmath>
#include <algorithm>

using namespace GameEngine;

MovieNameUI::MovieNameUI(const Boss* boss, uint32_t raiLefTexture, uint32_t senTexture) {
	boss_ = boss;

	// 第2フェーズの名前は、二つ名の分だけ少し上に出す
	sen_.position = { 640.0f,540.0f };

	// パラメータ機能
	debugParame_ = std::make_unique<DebugParameter>("MovieName");
	int index = 0;
	debugParame_->Register("InTime", inTime_, index++, "Time");
	debugParame_->Register("OutTime", outTime_, index++, "Time");
	index = 0;
	debugParame_->Register("Position", raiLef_.position, index++, "RaiLef");
	debugParame_->Register("Scale", raiLef_.scale, index++, "RaiLef");
	index = 0;
	debugParame_->Register("Position", sen_.position, index++, "Sen");
	debugParame_->Register("Scale", sen_.scale, index++, "Sen");
	debugParame_->Apply();

	InitName(raiLef_, raiLefTexture);
	InitName(sen_, senTexture);
}

void MovieNameUI::Initialize() {

}

void MovieNameUI::Update() {
	debugParame_->ApplyIfDirty();

	float rate = CalcRevealRate();

	// 登場は「ライ＆レフ」、第2フェーズは「マスター セン」
	bool isAppearance = boss_ && boss_->GetState() == Boss::State::kAppearance;
	bool isSecondPhase = boss_ && boss_->GetState() == Boss::State::kSecondPhaseMovie;
	UpdateName(raiLef_, isAppearance ? rate : 0.0f);
	UpdateName(sen_, isSecondPhase ? rate : 0.0f);
}

void MovieNameUI::Draw() {
	if (raiLef_.isVisible) {
		renderQueue_->SubmitSprite(raiLef_.sprite.get());
	}
	if (sen_.isVisible) {
		renderQueue_->SubmitSprite(sen_.sprite.get());
	}
}

void MovieNameUI::InitName(Name& name, uint32_t texture) {
	// 中心を基準にして、画像の1コマ分だけ切り出して使う
	Vector2 textureSize = { frameSize_.x * static_cast<float>(columns_), frameSize_.y * static_cast<float>(rows_) };
	name.sprite = std::make_unique<Sprite>(Vector2{ 0.0f,0.0f }, frameSize_, Vector2{ 0.5f,0.5f }, Vector4{ 1.0f,1.0f,1.0f,1.0f },
		Vector2{ 0.0f,0.0f }, frameSize_, textureSize);
	name.sprite->textureHandle_ = texture;
}

void MovieNameUI::UpdateName(Name& name, float rate) {
	name.isVisible = rate > 0.0f;
	if (!name.isVisible) { return; }

	// コマは左上が出始め、右下が出きった形（左から右、上から下の順）
	int32_t frameCount = columns_ * rows_;
	int32_t frame = static_cast<int32_t>(std::round((std::clamp)(rate, 0.0f, 1.0f) * static_cast<float>(frameCount - 1)));
	int32_t column = frame % columns_;
	int32_t row = frame / columns_;

	// 作った時は左上のコマを切り出しているので、選んだコマの分だけUVをずらす
	float offsetU = static_cast<float>(column) / static_cast<float>(columns_);
	float offsetV = static_cast<float>(row) / static_cast<float>(rows_);
	name.sprite->SetUvMatrix({ { 1.0f,1.0f,1.0f },{ 0.0f,0.0f,0.0f },{ offsetU,offsetV,0.0f } });

	name.sprite->position_ = name.position;
	name.sprite->size_ = { frameSize_.x * name.scale, frameSize_.y * name.scale };
	name.sprite->Update();
}

float MovieNameUI::CalcRevealRate() const {
	// ムービー中で、雄たけびが始まっている時だけ
	if (!boss_ || !boss_->IsMovie()) { return 0.0f; }
	float timer = boss_->GetRoarTimer();
	if (timer <= 0.0f) { return 0.0f; }

	// 始まりから出てきて、終わりに向けて消える（消える時も同じ演出を逆に流す）
	float inRate = (inTime_ > 0.0f) ? timer / inTime_ : 1.0f;
	float outRate = (outTime_ > 0.0f) ? (boss_->GetRoarTime() - timer) / outTime_ : 1.0f;
	return (std::clamp)((std::min)(inRate, outRate), 0.0f, 1.0f);
}
