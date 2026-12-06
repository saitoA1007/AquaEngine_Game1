#include "pch.h"
#include "HandController.h"
#include "FPSCounter.h"
#include "ImguiManager.h"
#include "Application/Player/Player.h"
#include "Application/Boss/BossUtility.h"
#include "Application/Boss/Pillar/PillarManager.h"

#include <vector>
#include <cmath>
#include <algorithm>

using namespace GameEngine;

HandController::HandController(const BossModels& models, GameEngine::GameObjectManager* gameObjectManager, const Player* player) :
	randomEngine_(std::random_device{}()) {

	player_ = player;

	// 調整用の値を登録
	RegisterParam();

	// 両手を生成
	hands_[static_cast<int>(HandSide::kLeft)] = gameObjectManager->AddObject<BossHand>(HandSide::kLeft, models, gameObjectManager, player, &handParam_);
	hands_[static_cast<int>(HandSide::kRight)] = gameObjectManager->AddObject<BossHand>(HandSide::kRight, models, gameObjectManager, player, &handParam_);
}

void HandController::Update(const Vector3& bossPos, bool canAttack, float bossRotateY) {
	debugParame_.ApplyIfDirty();

	// 待機位置をボスの位置から決める（左手はxを反転）
	Vector3 homes[2];
	for (int i = 0; i < 2; i++) {
		BossHand* hand = hands_[i];
		// ボスはプレイヤー側(-z)を向いているので、ボスの右手は-x側になる
		float sign = (hand->GetSide() == HandSide::kLeft) ? 1.0f : -1.0f;
		// 登場演出中は、演出で決めた開き具合を使う
		float width = isAppearanceWidth_ ? appearanceWidth_ : handParam_.homeOffset.x;
		homes[i] = {
			bossPos.x + width * sign,
			handParam_.homeHeight + handParam_.homeOffset.y,
			bossPos.z + handParam_.homeOffset.z
		};
	}

	// 第2フェーズは、ボスの向きに合わせて横に付く
	if (isAttachMode_) {
		// 演出中はボスがカメラの方を向いていて、終わるとプレイヤーの方を向くので、
		// 手はいつもプレイヤーの方を向いた時の位置に付ける（演出の前後で左右が入れ替わらないように）
		float faceRotateY = bossRotateY;
		if (player_) {
			Vector3 toPlayer = BossUtility::DirectionXZ(bossPos, player_->GetPos(), { std::sin(bossRotateY), 0.0f, std::cos(bossRotateY) });
			faceRotateY = BossUtility::DirectionToRotateY(toPlayer);
		}

		// ボスの前と右（ボスの右手はボスの右側）
		Vector3 forward = { std::sin(faceRotateY), 0.0f, std::cos(faceRotateY) };
		Vector3 right = { std::cos(faceRotateY), 0.0f, -std::sin(faceRotateY) };
		const Vector3& offset = handParam_.attachOffset;
		for (int i = 0; i < 2; i++) {
			float sign = (hands_[i]->GetSide() == HandSide::kRight) ? 1.0f : -1.0f;
			homes[i] = {
				bossPos.x + right.x * offset.x * sign + forward.x * offset.z,
				bossPos.y + offset.y,
				bossPos.z + right.z * offset.x * sign + forward.z * offset.z
			};
		}
	} else {
		// 左右が入れ替わらないように押し出す
		KeepSides(homes);
	}

	for (int i = 0; i < 2; i++) {
		hands_[i]->SetHomePosition(homes[i]);
	}

	// 手が砕かれたら、次の攻撃は柱落としにする（片手になっていても）
	for (BossHand* hand : hands_) {
		if (hand->ConsumeBroken()) {
			isPillarAttackPending_ = true;
		}
	}

	// 柱落としの柱を落とす
	UpdatePillarDrop();

	// 攻撃してはいけない時は待つだけ
	if (!canAttack) {
		return;
	}

	// 攻撃を選ぶ
	SelectAttack(FpsCounter::GetGameDeltaTime());
}

void HandController::DrawDebugGui() {
#ifdef USE_IMGUI
	const char* stateNames[] = { "Idle", "Attack", "Freeze", "Stun", "Appearance", "Recover" };

	ImGui::Separator();
	ImGui::Text("Hands");
	ImGui::Text("Mode : %s", IsPairMode() ? "Pair" : "Solo");
	ImGui::Text("NextAttack : %.2f", attackTimer_);

	for (BossHand* hand : hands_) {
		const char* name = (hand->GetSide() == HandSide::kLeft) ? "Left" : "Right";
		ImGui::PushID(name);
		ImGui::Text("%s : %s  HP %.1f  Freeze %.1f (Stage %d)", name, stateNames[static_cast<int>(hand->GetState())],
			hand->GetHp(), hand->GetFreezeGauge().GetValue(), hand->GetFreezeGauge().GetStage());

		// 突進ができるまでの確認用
		if (ImGui::Button("Freeze")) { hand->ForceFreeze(); }
		ImGui::SameLine();
		if (ImGui::Button("BreakFreeze")) { hand->BreakFreeze(); }
		ImGui::PopID();
	}

	// 攻撃を指定して出す
	static int soloType = 0;
	static int pairType = 0;
	const char* soloNames[] = { "Slam", "Punch", "ShotHoming", "Shot" };
	const char* pairNames[] = { "Pincer", "Shot" };
	ImGui::Combo("SoloAttack", &soloType, soloNames, IM_ARRAYSIZE(soloNames));
	if (ImGui::Button("Left Solo")) { hands_[0]->StartAction(static_cast<HandActionType>(soloType)); }
	ImGui::SameLine();
	if (ImGui::Button("Right Solo")) { hands_[1]->StartAction(static_cast<HandActionType>(soloType)); }
	ImGui::Combo("PairAttack", &pairType, pairNames, IM_ARRAYSIZE(pairNames));
	if (ImGui::Button("Pair")) {
		if (pairType == 0) {
			hands_[0]->StartAction(HandActionType::kPincer);
			hands_[1]->StartAction(HandActionType::kPincer);
		} else {
			hands_[0]->StartAction(HandActionType::kPairShot);
			hands_[1]->StartAction(HandActionType::kPairShot, handParam_.pairShotInterval * 0.5f);
		}
	}
	if (ImGui::Button("PillarAttack")) { StartPillarAttack(); }
#endif
}

void HandController::SetArena(const Vector3& center, float radius) {
	for (BossHand* hand : hands_) {
		hand->SetArena(center, radius);
	}
}

void HandController::SetPillarManager(PillarManager* pillarManager) {
	pillarManager_ = pillarManager;
	for (BossHand* hand : hands_) {
		hand->SetPillarManager(pillarManager);
	}
}

void HandController::StartAppearance(float height, float time) {
	for (BossHand* hand : hands_) {
		hand->StartAppearance(height, time);
	}
}

Vector3 HandController::GetHandsCenter() const {
	const Vector3& left = hands_[0]->GetPos();
	const Vector3& right = hands_[1]->GetPos();
	return { (left.x + right.x) * 0.5f, (left.y + right.y) * 0.5f, (left.z + right.z) * 0.5f };
}

void HandController::StartAttach(float height, float time) {
	isAttachMode_ = true;
	for (BossHand* hand : hands_) {
		hand->StartAttach(height, time);
	}
}

void HandController::EndAppearance() {
	for (BossHand* hand : hands_) {
		hand->EndAppearance();
	}
}

void HandController::FinishAppearance() {
	for (BossHand* hand : hands_) {
		hand->FinishAppearance();
	}
}

void HandController::SetAppearanceWidth(float closedWidth, float openRate) {
	isAppearanceWidth_ = true;
	appearanceWidth_ = closedWidth + (handParam_.homeOffset.x - closedWidth) * openRate;
}

bool HandController::IsAllStun() const {
	return hands_[0]->IsStun() && hands_[1]->IsStun();
}

bool HandController::IsPairMode() const {
	return !hands_[0]->IsStun() && !hands_[1]->IsStun();
}

void HandController::SelectAttack(float deltaTime) {

	// 動ける手（凍結中・気絶中じゃない手）を集める
	std::vector<BossHand*> movableHands;
	for (BossHand* hand : hands_) {
		if (!hand->IsFreeze() && !hand->IsStun() && !hand->IsRecovering()) {
			movableHands.push_back(hand);
		}
	}

	// 動ける手がない
	if (movableHands.empty()) {
		return;
	}

	// 誰かが攻撃中なら終わるまで待つ
	for (BossHand* hand : movableHands) {
		if (!hand->IsIdle()) {
			return;
		}
	}

	// 片方が凍っている間は、もう片方も次の攻撃を選ばずに待つ（砕かれたら柱落とし、解けたら普段の攻撃へ）
	for (BossHand* hand : hands_) {
		if (hand->IsFreeze()) {
			return;
		}
	}

	// 最初の攻撃は少し待つ
	if (!isStarted_) {
		isStarted_ = true;
		attackTimer_ = firstAttackDelay_;
	}

	// 攻撃の間隔を待つ
	attackTimer_ -= deltaTime;
	if (attackTimer_ > 0.0f) {
		return;
	}

	// 登場明けと手が砕かれた後は、動ける手で柱を落とす
	if (isPillarAttackPending_) {
		isPillarAttackPending_ = false;
		StartPillarAttack();
		attackTimer_ = IsPairMode() ? pairAttackInterval_ : soloModeInterval_;
		return;
	}

	// 両手とも動けるなら、同時攻撃か単独攻撃を選ぶ
	if (IsPairMode() && movableHands.size() == 2) {
		if (Random01() < pairAttackRate_) {
			StartPairAttack();
			attackTimer_ = pairAttackInterval_;
		} else {
			SoloHandAttackType type = RandomSoloType();
			// その場で撃つ攻撃はどっちの手でもいい
			BossHand* hand = movableHands[RandomIndex(2)];
			// プレイヤーの方へ動く攻撃は、プレイヤーがいる側の手にやらせる（左右が入れ替わらないように）
			if (!IsShotType(type)) {
				hand = GetHandOnPlayerSide();
			}
			StartSoloAttack(hand, type);
			attackTimer_ = pairModeSoloInterval_;
		}
		return;
	}

	// 片手しか動けないなら単独攻撃だけ
	SoloHandAttackType type = RandomSoloType();
	// もう片方が凍っている時は、プレイヤーが反対側にいたら動かずに撃つ攻撃にする
	if (IsPairMode() && !IsShotType(type) && GetHandOnPlayerSide() != movableHands[0]) {
		type = (Random01() < 0.5f) ? SoloHandAttackType::kShotHoming : SoloHandAttackType::kShot;
	}
	StartSoloAttack(movableHands[0], type);
	attackTimer_ = IsPairMode() ? pairModeSoloInterval_ : soloModeInterval_;
}

SoloHandAttackType HandController::RandomSoloType() {
	return static_cast<SoloHandAttackType>(RandomIndex(static_cast<int>(SoloHandAttackType::kCount)));
}

bool HandController::IsShotType(SoloHandAttackType type) const {
	return type == SoloHandAttackType::kShotHoming || type == SoloHandAttackType::kShot;
}

BossHand* HandController::GetHandOnPlayerSide() {
	BossHand* left = hands_[static_cast<int>(HandSide::kLeft)];
	BossHand* right = hands_[static_cast<int>(HandSide::kRight)];
	if (!player_) { return left; }

	// 両手の真ん中より+x側にプレイヤーがいれば左手
	float centerX = (left->GetPos().x + right->GetPos().x) * 0.5f;
	return (player_->GetPos().x >= centerX) ? left : right;
}

void HandController::KeepSides(Vector3 homes[2]) {
	// 片手でも気絶したら自由に動く
	if (!IsPairMode()) { return; }

	BossHand* left = hands_[static_cast<int>(HandSide::kLeft)];
	BossHand* right = hands_[static_cast<int>(HandSide::kRight)];
	int leftIndex = static_cast<int>(HandSide::kLeft);
	int rightIndex = static_cast<int>(HandSide::kRight);

	// 8の字の揺れの分も空ける
	float gap = sideGap_ + handParam_.swayWidth;

	// 左手は右手より+x側にいる
	if (left->IsIdle() || left->IsReturning()) {
		homes[leftIndex].x = (std::max)(homes[leftIndex].x, right->GetPos().x + gap);
	}
	// 右手は左手より-x側にいる
	if (right->IsIdle() || right->IsReturning()) {
		homes[rightIndex].x = (std::min)(homes[rightIndex].x, left->GetPos().x - gap);
	}
}

void HandController::StartSoloAttack(BossHand* hand, SoloHandAttackType type) {
	// 単独攻撃の種類をそのまま手の動きにする

	switch (type) {
	case SoloHandAttackType::kSlam:
		hand->StartAction(HandActionType::kSlam);
		break;
	case SoloHandAttackType::kPunch:
		hand->StartAction(HandActionType::kPunch);
		break;
	case SoloHandAttackType::kShotHoming:
		hand->StartAction(HandActionType::kShotHoming);
		break;
	case SoloHandAttackType::kShot:
		hand->StartAction(HandActionType::kShot);
		break;
	default:
		break;
	}
}

void HandController::StartPairAttack() {
	PairHandAttackType type = static_cast<PairHandAttackType>(RandomIndex(static_cast<int>(PairHandAttackType::kCount)));

	BossHand* left = hands_[static_cast<int>(HandSide::kLeft)];
	BossHand* right = hands_[static_cast<int>(HandSide::kRight)];

	switch (type) {
	case PairHandAttackType::kPincer:
		// 両手で同時に左右から挟む
		left->StartAction(HandActionType::kPincer);
		right->StartAction(HandActionType::kPincer);
		break;

	case PairHandAttackType::kShot:
		// 右手を半分ずらして交互に撃つ
		left->StartAction(HandActionType::kPairShot);
		right->StartAction(HandActionType::kPairShot, handParam_.pairShotInterval * 0.5f);
		break;

	default:
		break;
	}
}

void HandController::StartPillarAttack() {
	for (BossHand* hand : hands_) {
		// 前に殴った時の知らせが残っていたら消しておく
		hand->ConsumePunchLanded();
		// グーで地面を殴る（第2フェーズと同じ動き）
		hand->StartAction(HandActionType::kGroundPunch);
	}
	// 殴ったら落とす（殴れなかった時のために、待ちすぎたら落とす）
	isPillarDropWaiting_ = true;
	pillarDropTimer_ = handParam_.pillarAttackWaitTime;
}

void HandController::UpdatePillarDrop() {
	if (!isPillarDropWaiting_) { return; }

	// どちらかの手が殴ったら落とす（両方とも聞いて、知らせを残さない）
	bool isLeftLanded = hands_[0]->ConsumePunchLanded();
	bool isRightLanded = hands_[1]->ConsumePunchLanded();
	pillarDropTimer_ -= FpsCounter::GetGameDeltaTime();
	if (!isLeftLanded && !isRightLanded && pillarDropTimer_ > 0.0f) { return; }

	isPillarDropWaiting_ = false;
	if (pillarManager_) {
		pillarManager_->StartRain();
	}
}

float HandController::Random01() {
	std::uniform_real_distribution<float> dist(0.0f, 1.0f);
	return dist(randomEngine_);
}

int HandController::RandomIndex(int count) {
	std::uniform_int_distribution<int> dist(0, (std::max)(count - 1, 0));
	return dist(randomEngine_);
}

void HandController::RegisterParam() {
	HandParam& p = handParam_;
	int index = 0;

	// -- 攻撃の間隔 --
	std::string subGroup = "Controller";
	debugParame_.Register("PairAttackInterval", pairAttackInterval_, index++, subGroup);
	debugParame_.Register("PairModeSoloInterval", pairModeSoloInterval_, index++, subGroup);
	debugParame_.Register("SoloModeInterval", soloModeInterval_, index++, subGroup);
	debugParame_.Register("PairAttackRate", pairAttackRate_, index++, subGroup);
	debugParame_.Register("FirstAttackDelay", firstAttackDelay_, index++, subGroup);
	debugParame_.Register("SideGap", sideGap_, index++, subGroup);

	// -- 共通 --
	subGroup = "Common";
	index = 0;
	debugParame_.Register("HomeOffset", p.homeOffset, index++, subGroup);
	debugParame_.Register("HomeHeight", p.homeHeight, index++, subGroup);
	debugParame_.Register("AttachOffset", p.attachOffset, index++, subGroup);
	debugParame_.Register("FollowSpeed", p.followSpeed, index++, subGroup);
	debugParame_.Register("FloatAmplitude", p.floatAmplitude, index++, subGroup);
	debugParame_.Register("FloatSpeed", p.floatSpeed, index++, subGroup);
	debugParame_.Register("SwayWidth", p.swayWidth, index++, subGroup);
	debugParame_.Register("SwayDepth", p.swayDepth, index++, subGroup);
	debugParame_.Register("SwaySpeed", p.swaySpeed, index++, subGroup);
	debugParame_.Register("ShotTurnSpeed", p.shotTurnSpeed, index++, subGroup);
	debugParame_.Register("ShotYawOffset", p.shotYawOffset, index++, subGroup);
	debugParame_.Register("MuzzleOffset", p.muzzleOffset, index++, subGroup);
	debugParame_.Register("Scale", p.scale, index++, subGroup);
	debugParame_.Register("BodyRadius", p.bodyRadius, index++, subGroup);
	debugParame_.Register("AttackRadius", p.attackRadius, index++, subGroup);
	debugParame_.Register("GroundHeight", p.groundHeight, index++, subGroup);
	debugParame_.Register("ReturnTime", p.returnTime, index++, subGroup);
	debugParame_.Register("ArenaMargin", p.arenaMargin, index++, subGroup);
	debugParame_.Register("BulletScale", p.bulletScale, index++, subGroup);
	debugParame_.Register("BulletLifeTime", p.bulletLifeTime, index++, subGroup);

	// -- たたきつけ --
	subGroup = "Slam";
	index = 0;
	debugParame_.Register("Height", p.slamHeight, index++, subGroup);
	debugParame_.Register("WindupTime", p.slamWindupTime, index++, subGroup);
	debugParame_.Register("TrackRatio", p.slamTrackRatio, index++, subGroup);
	debugParame_.Register("TrackSpeed", p.slamTrackSpeed, index++, subGroup);
	debugParame_.Register("FallSpeed", p.slamFallSpeed, index++, subGroup);
	debugParame_.Register("Radius", p.slamRadius, index++, subGroup);
	debugParame_.Register("HitTime", p.slamHitTime, index++, subGroup);
	debugParame_.Register("RecoveryTime", p.slamRecoveryTime, index++, subGroup);
	debugParame_.Register("ShakeMax", p.slamShakeMax, index++, subGroup);
	debugParame_.Register("ShakeSpeed", p.slamShakeSpeed, index++, subGroup);
	debugParame_.Register("LandShake", p.slamLandShake, index++, subGroup);
	debugParame_.Register("LandShakeTime", p.slamLandShakeTime, index++, subGroup);

	// -- 薙ぎ払い --
	subGroup = "Punch";
	index = 0;
	debugParame_.Register("StartDistance", p.punchStartDistance, index++, subGroup);
	debugParame_.Register("Height", p.punchHeight, index++, subGroup);
	debugParame_.Register("WindupTime", p.punchWindupTime, index++, subGroup);
	debugParame_.Register("Length", p.punchLength, index++, subGroup);
	debugParame_.Register("Speed", p.punchSpeed, index++, subGroup);
	debugParame_.Register("RecoveryTime", p.punchRecoveryTime, index++, subGroup);

	// -- 3連時間差追尾射撃 --
	subGroup = "ShotHoming";
	index = 0;
	debugParame_.Register("Count", p.homingShotCount, index++, subGroup);
	debugParame_.Register("WindupTime", p.homingShotWindupTime, index++, subGroup);
	debugParame_.Register("Interval", p.homingShotInterval, index++, subGroup);
	debugParame_.Register("Speed", p.homingShotSpeed, index++, subGroup);
	debugParame_.Register("TurnSpeed", p.homingShotTurnSpeed, index++, subGroup);
	debugParame_.Register("HomingTime", p.homingShotTime, index++, subGroup);
	debugParame_.Register("RecoveryTime", p.homingShotRecoveryTime, index++, subGroup);

	// -- 5連時間差射撃 --
	subGroup = "Shot";
	index = 0;
	debugParame_.Register("Count", p.shotCount, index++, subGroup);
	debugParame_.Register("WindupTime", p.shotWindupTime, index++, subGroup);
	debugParame_.Register("SpawnInterval", p.shotSpawnInterval, index++, subGroup);
	debugParame_.Register("ReleaseDelay", p.shotReleaseDelay, index++, subGroup);
	debugParame_.Register("SpreadAngle", p.shotSpreadAngle, index++, subGroup);
	debugParame_.Register("SpawnDistance", p.shotSpawnDistance, index++, subGroup);
	debugParame_.Register("Speed", p.shotSpeed, index++, subGroup);
	debugParame_.Register("RecoveryTime", p.shotRecoveryTime, index++, subGroup);

	// -- 挟み撃ち --
	subGroup = "Pincer";
	index = 0;
	debugParame_.Register("Distance", p.pincerDistance, index++, subGroup);
	debugParame_.Register("Height", p.pincerHeight, index++, subGroup);
	debugParame_.Register("WindupTime", p.pincerWindupTime, index++, subGroup);
	debugParame_.Register("ActionTime", p.pincerActionTime, index++, subGroup);
	debugParame_.Register("ContactGap", p.pincerContactGap, index++, subGroup);
	debugParame_.Register("RecoveryTime", p.pincerRecoveryTime, index++, subGroup);

	// -- 交互射撃 --
	subGroup = "PairShot";
	index = 0;
	debugParame_.Register("Count", p.pairShotCount, index++, subGroup);
	debugParame_.Register("WindupTime", p.pairShotWindupTime, index++, subGroup);
	debugParame_.Register("Interval", p.pairShotInterval, index++, subGroup);
	debugParame_.Register("Speed", p.pairShotSpeed, index++, subGroup);
	debugParame_.Register("RecoveryTime", p.pairShotRecoveryTime, index++, subGroup);

	// -- 柱落とし --
	subGroup = "PillarAttack";
	index = 0;
	debugParame_.Register("WaitTime", p.pillarAttackWaitTime, index++, subGroup);

	// -- 地面殴り（柱落とし。第1フェーズも第2フェーズも同じ動き） --
	subGroup = "GroundPunch";
	index = 0;
	debugParame_.Register("RaiseHeight", p.groundPunchRaiseHeight, index++, subGroup);
	debugParame_.Register("WindupTime", p.groundPunchWindupTime, index++, subGroup);
	debugParame_.Register("FallSpeed", p.groundPunchFallSpeed, index++, subGroup);
	debugParame_.Register("RecoveryTime", p.groundPunchRecoveryTime, index++, subGroup);
	debugParame_.Register("Shake", p.groundPunchShake, index++, subGroup);
	debugParame_.Register("ShakeTime", p.groundPunchShakeTime, index++, subGroup);

	// -- 体力 --
	subGroup = "Health";
	index = 0;
	debugParame_.Register("MaxHp", p.maxHp, index++, subGroup);
	debugParame_.Register("BulletDamage", p.bulletDamage, index++, subGroup);
	debugParame_.Register("BreakDamage", p.breakDamage, index++, subGroup);

	// -- 凍結 --
	subGroup = "Freeze";
	index = 0;
	debugParame_.Register("FreezeDuration", p.freezeDuration, index++, subGroup);
	FreezeGauge::RegisterParam(debugParame_, p.freeze, "Freeze/Gauge");

	// -- 凍結の氷 --
	subGroup = "Shatter";
	index = 0;
	debugParame_.Register("Damage", p.shatterDamage, index++, subGroup);
	debugParame_.Register("Radius", p.shatterRadius, index++, subGroup);
	debugParame_.Register("ShowTime", p.shatterShowTime, index++, subGroup);
	debugParame_.Register("FadeTime", p.shatterFadeTime, index++, subGroup);
	debugParame_.Register("ThawFadeTime", p.thawFadeTime, index++, subGroup);
	debugParame_.Register("StageIceFadeTime", p.stageIceFadeTime, index++, subGroup);
	debugParame_.Register("SinkDepth", p.shatterSinkDepth, index++, subGroup);

	// -- 見た目 --
	subGroup = "Color";
	index = 0;
	debugParame_.Register("TintColor", p.isTintColor, index++, subGroup);
	debugParame_.Register("Normal", p.normalColor, index++, subGroup);
	debugParame_.Register("Freeze", p.freezeColor, index++, subGroup);
	debugParame_.Register("Stun", p.stunColor, index++, subGroup);

	debugParame_.Apply();
}
