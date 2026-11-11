#include "pch.h"
#include "FreezeGauge.h"

#include <algorithm>

using namespace GameEngine;

void FreezeGauge::RegisterParam(GameEngine::DebugParameter& debugParame, Param& param, const std::string& subGroup) {
	int index = 0;
	debugParame.Register("Max", param.max, index++, subGroup);
	debugParame.Register("HitAmount", param.hitAmount, index++, subGroup);
	debugParame.Register("DecayDelay", param.decayDelay, index++, subGroup);
	debugParame.Register("DecaySpeed", param.decaySpeed, index++, subGroup);
	debugParame.Register("Stage1Ratio", param.stage1Ratio, index++, subGroup);
	debugParame.Register("Stage2Ratio", param.stage2Ratio, index++, subGroup);
}

void FreezeGauge::Update(float deltaTime) {
	if (!param_) { return; }

	// 当たってない時間を数える
	noHitTimer_ += deltaTime;

	// しばらく当たってなければ減らす
	if (noHitTimer_ >= param_->decayDelay) {
		value_ = (std::max)(value_ - param_->decaySpeed * deltaTime, 0.0f);
	}
}

void FreezeGauge::AddHit() {
	if (!param_) { return; }
	Add(param_->hitAmount);
}

void FreezeGauge::Add(float amount) {
	if (!param_) { return; }

	value_ = (std::min)(value_ + amount, param_->max);
	// 当たったので減り始めるまでの時間をリセット
	noHitTimer_ = 0.0f;
}

void FreezeGauge::Reset() {
	value_ = 0.0f;
	noHitTimer_ = 0.0f;
}

bool FreezeGauge::IsFull() const {
	if (!param_) { return false; }
	return value_ >= param_->max;
}

float FreezeGauge::GetRatio() const {
	if (!param_ || param_->max <= 0.0f) { return 0.0f; }
	return value_ / param_->max;
}

int FreezeGauge::GetStage() const {
	if (!param_) { return 0; }

	float ratio = GetRatio();
	if (IsFull()) { return 3; }
	if (ratio >= param_->stage2Ratio) { return 2; }
	if (ratio >= param_->stage1Ratio) { return 1; }
	return 0;
}
