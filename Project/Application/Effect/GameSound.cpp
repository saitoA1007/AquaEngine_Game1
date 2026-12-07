#include "pch.h"
#include "GameSound.h"
#include "AudioManager.h"
#include "FPSCounter.h"

#include <algorithm>

using namespace GameEngine;

std::unique_ptr<GameEngine::DebugParameter> GameSound::debugParame_;
std::map<std::string, float> GameSound::volumes_;
std::map<std::string, float> GameSound::lastPlayTimes_;
float GameSound::time_ = 0.0f;
float GameSound::seVolume_ = 1.0f;
float GameSound::bgmVolume_ = 0.6f;
float GameSound::minInterval_ = 0.05f;
float GameSound::bgmFade_ = 0.0f;
std::string GameSound::currentBgm_ = "";
uint32_t GameSound::currentBgmHandle_ = 0;

void GameSound::Initialize() {
	// 音ごとの最初の音量（大きさがばらばらなので、ここで大体そろえる）
	const std::pair<const char*, float> kSeList[] = {
		{ "playerShot", 0.5f },
		{ "playerHit", 0.9f },
		{ "enemyHit", 0.4f },
		{ "playerDash", 0.6f },
		{ "rushAttack", 0.7f },
		{ "icePillarBreak", 0.8f },
		{ "pillarCrash", 0.8f },
		{ "bossIceBreak", 0.9f },
		{ "bossIceBreak_Ring", 0.7f },
		{ "handShot", 0.5f },
		{ "groundSlam", 0.9f },
		{ "fistAttack", 0.9f },
		{ "pincerClap", 0.9f },
		{ "pillarLand", 0.7f },
		{ "pillarFreeze", 0.7f },
		{ "bossFreeze", 0.9f },
		{ "pillarLift", 0.5f },
		{ "pillarThrow", 0.7f },
		{ "mineThrow", 0.6f },
		{ "mineArm", 0.5f },
		{ "mineExplosion", 0.8f },
		{ "bossBigExplosion", 1.0f },
		{ "bossRoar", 1.0f },
		{ "cursor", 0.6f },
		{ "decision", 0.7f },
	};
	const std::pair<const char*, float> kBgmList[] = {
		{ "titleBGM", 1.0f },
		{ "firstPhaseBGM", 1.0f },
		{ "secondPhaseBGM", 1.0f },
		{ "clearBGM", 1.0f },
		{ "defeatBGM", 1.0f },
	};

	// まだ入っていない音だけ、最初の音量を入れる（シーンを作り直しても前の値を残す）
	for (const auto& [name, volume] : kSeList) {
		if (volumes_.find(name) == volumes_.end()) { volumes_[name] = volume; }
	}
	for (const auto& [name, volume] : kBgmList) {
		if (volumes_.find(name) == volumes_.end()) { volumes_[name] = volume; }
	}

	// パラメータ機能
	debugParame_ = std::make_unique<DebugParameter>("Sound");
	int index = 0;
	debugParame_->Register("SEVolume", seVolume_, index++);
	debugParame_->Register("BGMVolume", bgmVolume_, index++);
	debugParame_->Register("MinInterval", minInterval_, index++);
	index = 0;
	for (const auto& [name, volume] : kSeList) {
		debugParame_->Register(name, volumes_[name], index++, "SE");
	}
	index = 0;
	for (const auto& [name, volume] : kBgmList) {
		debugParame_->Register(name, volumes_[name], index++, "BGM");
	}
	debugParame_->Apply();

	// 音量グループを用意する
	AudioManager& audio = AudioManager::GetInstance();
	if (!audio.HasGroup("SE")) { audio.RegisterGroup("SE", seVolume_); }
	if (!audio.HasGroup("BGM")) { audio.RegisterGroup("BGM", bgmVolume_); }

	bgmFade_ = 0.0f;
}

void GameSound::Update() {
	if (debugParame_) {
		debugParame_->ApplyIfDirty();
	}

	// 時間の速さに関係なく数える
	time_ += FpsCounter::GetDeltaTime();

	// グループの音量（BGMは暗転に合わせて小さくする）
	AudioManager& audio = AudioManager::GetInstance();
	float fade = (std::min)((std::max)(bgmFade_, 0.0f), 1.0f);
	audio.SetGroupVolume("SE", seVolume_);
	audio.SetGroupVolume("BGM", bgmVolume_ * (1.0f - fade));
}

void GameSound::Play(const std::string& name) {
	// 同じ音を、すぐに何回も重ねない
	auto last = lastPlayTimes_.find(name);
	if (last != lastPlayTimes_.end() && time_ - last->second < minInterval_) {
		return;
	}
	lastPlayTimes_[name] = time_;

	AudioManager::GetInstance().Play(GetHandle(name), GetVolume(name), false, "SE");
}

void GameSound::PlayBGM(const std::string& name) {
	// 同じ曲なら、そのまま鳴らし続ける
	if (name == currentBgm_) { return; }

	// 今の曲を止める
	StopBGM();
	if (name.empty()) { return; }

	// 新しい曲をループで鳴らす
	currentBgmHandle_ = GetHandle(name);
	AudioManager::GetInstance().Play(currentBgmHandle_, GetVolume(name), true, "BGM");
	currentBgm_ = name;
}

void GameSound::StopBGM() {
	if (currentBgm_.empty()) { return; }
	AudioManager::GetInstance().Stop(currentBgmHandle_);
	currentBgm_ = "";
}

uint32_t GameSound::GetHandle(const std::string& name) {
	return AudioManager::GetInstance().GetHandleByName(name + ".mp3");
}

float GameSound::GetVolume(const std::string& name) {
	auto it = volumes_.find(name);
	if (it == volumes_.end()) { return 1.0f; }
	return it->second;
}
