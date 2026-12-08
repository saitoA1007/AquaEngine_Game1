#include "pch.h"
#include "PillarManager.h"
#include "FPSCounter.h"
#include "Application/Player/Player.h"
#include "Application/Boss/BossUtility.h"
#include "Application/Boss/Boss.h"

#include <algorithm>
#include <cmath>

using namespace GameEngine;

PillarManager::PillarManager(GameEngine::GameObjectManager* gameObjectManager, GameEngine::Model* pillarModel,
	GameEngine::Model* circleModel, GameEngine::Model* rectModel, const Player* player) :
	randomEngine_(std::random_device{}()) {
	player_ = player;

	// 調整用の値を登録
	int index = 0;
	std::string subGroup = "Manager";
	debugParame_.Register("MaxCount", maxCount_, index++, subGroup);
	debugParame_.Register("RainCount", rainCount_, index++, subGroup);
	debugParame_.Register("CandidateCount", candidateCount_, index++, subGroup);
	debugParame_.Register("AvoidRadius", avoidRadius_, index++, subGroup);
	debugParame_.Register("DelaySpread", delaySpread_, index++, subGroup);
	debugParame_.Register("ArenaCenter", arenaCenter_, index++, subGroup);
	debugParame_.Register("ArenaRadius", arenaRadius_, index++, subGroup);

	subGroup = "Freeze";
	index = 0;
	debugParame_.Register("HitsToFreeze", param_.hitsToFreeze, index++, subGroup);
	debugParame_.Register("ThawTime", param_.thawTime, index++, subGroup);

	subGroup = "Drop";
	index = 0;
	debugParame_.Register("WarningTime", param_.warningTime, index++, subGroup);
	debugParame_.Register("DropHeight", param_.dropHeight, index++, subGroup);
	debugParame_.Register("DropSpeed", param_.dropSpeed, index++, subGroup);
	debugParame_.Register("LandingRadius", param_.landingRadius, index++, subGroup);
	debugParame_.Register("LandingHitTime", param_.landingHitTime, index++, subGroup);
	debugParame_.Register("GroundHeight", param_.groundHeight, index++, subGroup);
	debugParame_.Register("LandShake", param_.landShake, index++, subGroup);
	debugParame_.Register("LandShakeTime", param_.landShakeTime, index++, subGroup);

	subGroup = "Throw";
	index = 0;
	debugParame_.Register("HitRadius", param_.throwHitRadius, index++, subGroup);
	debugParame_.Register("Pitch", param_.throwPitch, index++, subGroup);
	debugParame_.Register("MaxDistance", param_.throwMaxDistance, index++, subGroup);
	debugParame_.Register("BreakShake", param_.throwBreakShake, index++, subGroup);
	debugParame_.Register("BreakShakeTime", param_.throwBreakShakeTime, index++, subGroup);

	subGroup = "Body";
	index = 0;
	debugParame_.Register("Scale", param_.scale, index++, subGroup);
	debugParame_.Register("HeightScale", param_.heightScale, index++, subGroup);
	debugParame_.Register("WidthScale", param_.widthScale, index++, subGroup);
	debugParame_.Register("ModelHeight", param_.modelHeight, index++, subGroup);
	debugParame_.Register("IceScale", param_.iceScale, index++, subGroup);
	debugParame_.Register("ColliderRadius", param_.colliderRadius, index++, subGroup);
	debugParame_.Register("CenterHeight", param_.centerHeight, index++, subGroup);
	debugParame_.Register("ColliderHeight", param_.colliderHeight, index++, subGroup);
	debugParame_.Register("BreakTime", param_.breakTime, index++, subGroup);
	debugParame_.Apply();

	// 柱を最大数だけ作っておく（数を変えたら再起動で反映）
	maxCount_ = (std::max)(maxCount_, 1);
	for (int32_t i = 0; i < maxCount_; i++) {
		pillars_.push_back(gameObjectManager->AddObject<IcePillar>(pillarModel, circleModel, rectModel, &param_));
	}
}

void PillarManager::Update() {
	debugParame_.ApplyIfDirty();
}

void PillarManager::StartRain() {
	// 落としている途中なら、新しく落とさない（両手が続けて立ち直った時用）
	if (IsRaining()) { return; }

	// 避ける位置（プレイヤー・ボス・両手）
	std::vector<Vector3> avoidPoints;
	if (player_) {
		avoidPoints.push_back(player_->GetPos());
	}
	if (boss_) {
		avoidPoints.push_back(boss_->GetPos());
		HandController* handController = boss_->GetHandController();
		if (handController) {
			avoidPoints.push_back(handController->GetHand(HandSide::kLeft)->GetPos());
			avoidPoints.push_back(handController->GetHand(HandSide::kRight)->GetPos());
		}
	}

	// 1本ずつ、周りが一番空いている所を選んでいく
	std::vector<Vector3> placed;
	for (int32_t i = 0; i < rainCount_; i++) {
		placed.push_back(ChooseRainPos(placed, avoidPoints));
	}

	// 選んだ位置に落とす
	std::uniform_real_distribution<float> delayDist(0.0f, (std::max)(delaySpread_, 0.0f));
	for (const Vector3& pos : placed) {
		IcePillar* pillar = FindFreePillar();
		spawnCount_++;
		pillar->SetSpawnOrder(spawnCount_);
		pillar->StartDrop(pos, delayDist(randomEngine_));
	}
}

void PillarManager::PlaceStanding(const Vector3& pos) {
	IcePillar* pillar = FindFreePillar();
	if (!pillar) { return; }
	spawnCount_++;
	pillar->SetSpawnOrder(spawnCount_);
	pillar->PlaceStanding(pos);
}

void PillarManager::BreakAll() {
	for (IcePillar* pillar : pillars_) {
		pillar->Break();
	}
}

void PillarManager::ClearAll() {
	for (IcePillar* pillar : pillars_) {
		pillar->Clear();
	}
}

bool PillarManager::IsRaining() const {
	for (IcePillar* pillar : pillars_) {
		if (pillar->IsDropping()) {
			return true;
		}
	}
	return false;
}

IcePillar* PillarManager::FindNearestFrozen(const Vector3& pos, float maxDistance) const {
	IcePillar* nearest = nullptr;
	float nearestDistance = maxDistance;
	for (IcePillar* pillar : pillars_) {
		if (!pillar->IsFrozen()) { continue; }
		float distance = BossUtility::DistanceXZ(pos, pillar->GetCenter());
		if (distance <= nearestDistance) {
			nearestDistance = distance;
			nearest = pillar;
		}
	}
	return nearest;
}

int32_t PillarManager::CountPullable() const {
	int32_t count = 0;
	for (IcePillar* pillar : pillars_) {
		if (pillar->CanPull()) {
			count++;
		}
	}
	return count;
}

void PillarManager::SelectPullPillars(int32_t count, const Vector3& nearPos, std::vector<IcePillar*>& outPillars) const {
	outPillars.clear();

	// 引き抜ける柱を集める
	std::vector<IcePillar*> candidates;
	for (IcePillar* pillar : pillars_) {
		if (pillar->CanPull()) {
			candidates.push_back(pillar);
		}
	}

	// 近い順に並べて、前から選ぶ
	std::sort(candidates.begin(), candidates.end(), [&nearPos](IcePillar* a, IcePillar* b) {
		return BossUtility::DistanceXZ(a->GetGroundPos(), nearPos) < BossUtility::DistanceXZ(b->GetGroundPos(), nearPos);
	});
	for (int32_t i = 0; i < count && i < static_cast<int32_t>(candidates.size()); i++) {
		outPillars.push_back(candidates[i]);
	}
}

IcePillar* PillarManager::FindFreePillar() const {
	// 使われていない柱を探す
	for (IcePillar* pillar : pillars_) {
		if (!pillar->IsActive()) {
			return pillar;
		}
	}

	// 全部使われていたら一番古い柱を使い直す
	IcePillar* oldest = pillars_[0];
	for (IcePillar* pillar : pillars_) {
		if (pillar->GetSpawnOrder() < oldest->GetSpawnOrder()) {
			oldest = pillar;
		}
	}
	return oldest;
}

Vector3 PillarManager::ChooseRainPos(const std::vector<Vector3>& placed, const std::vector<Vector3>& avoidPoints) {
	Vector3 bestPos = RandomPosInArena();
	float bestScore = -1.0f;

	for (int32_t i = 0; i < (std::max)(candidateCount_, 1); i++) {
		Vector3 candidate = RandomPosInArena();

		// 一番近い柱までの距離（大きいほど周りが空いている）
		float score = 100000.0f;
		for (const Vector3& pos : placed) {
			score = (std::min)(score, BossUtility::DistanceXZ(candidate, pos));
		}
		// 避ける位置は、その分だけ近いことにする
		for (const Vector3& pos : avoidPoints) {
			score = (std::min)(score, BossUtility::DistanceXZ(candidate, pos) - avoidRadius_);
		}

		// 一番空いている候補を残す
		if (score > bestScore) {
			bestScore = score;
			bestPos = candidate;
		}
	}
	return bestPos;
}

Vector3 PillarManager::RandomPosInArena() {
	// 円の中に均等に散らばるように、半径は平方根を取る
	std::uniform_real_distribution<float> dist01(0.0f, 1.0f);
	float angle = dist01(randomEngine_) * BossUtility::Pi() * 2.0f;
	float radius = arenaRadius_ * std::sqrt(dist01(randomEngine_));
	return { arenaCenter_.x + std::cos(angle) * radius, param_.groundHeight, arenaCenter_.z + std::sin(angle) * radius };
}
