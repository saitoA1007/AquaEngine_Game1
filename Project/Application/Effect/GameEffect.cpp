#include "pch.h"
#include "GameEffect.h"

using namespace GameEngine;

EffectsManager* GameEffect::effectsManager_ = nullptr;

void GameEffect::Play(const std::string& name, const Vector3& pos) {
	if (!effectsManager_) { return; }
	effectsManager_->Play(name, pos);
}

void GameEffect::UpdateLoop(GameEngine::EffectObject*& effect, const std::string& name, bool isActive, const Vector3& pos) {
	// 出さない時は止める
	if (!isActive) {
		Stop(effect);
		return;
	}

	// まだ出していなければ出し始める
	if (!effect) {
		if (!effectsManager_) { return; }
		effect = effectsManager_->Play(name, pos);
		return;
	}

	// 出している間は位置を合わせる
	effect->SetPosition(pos);
}

void GameEffect::Stop(GameEngine::EffectObject*& effect) {
	if (effect) {
		effect->Stop();
		effect = nullptr;
	}
}

GameEngine::EffectObject* GameEffect::PlayFollow(const std::string& name, const Matrix4x4* parentMatrix) {
	if (!effectsManager_) { return nullptr; }

	// 原点で出して、粒を親の行列にくっつける
	EffectObject* effect = effectsManager_->Play(name, { 0.0f,0.0f,0.0f });
	if (effect) {
		effect->SetParent(parentMatrix);
	}
	return effect;
}

void GameEffect::StopFollow(GameEngine::EffectObject*& effect) {
	if (effect) {
		// 親がいなくなると粒が原点に飛ぶので、残さずすぐ消す
		effect->StopImmediate();
		effect->SetParent(nullptr);
		effect = nullptr;
	}
}

void GameEffect::StopAll() {
	if (!effectsManager_) { return; }
	effectsManager_->StopAll();
}
