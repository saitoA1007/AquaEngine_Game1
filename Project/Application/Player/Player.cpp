#include "pch.h"
#include "Player.h"
#include "FPSCounter.h"

#include <cmath>

#include "../Bullet/PlayerBullet.h"
#include "Application/Boss/Boss.h"
#include "Application/Boss/BossUtility.h"

#include "Application/CollisionConfig.h"
#include "LogManager.h"
#include "Application/Common/GamePause.h"
#include "Application/Effect/GameEffect.h"
#include "Application/Effect/GameSound.h"
#include "Application/Boss/Pillar/PillarManager.h"
#include "Application/Camera/CameraShake.h"

#include <vector>
#include <algorithm>
#include <Windows.h>
#include <Xinput.h>
#pragma comment(lib, "xinput.lib")

using namespace GameEngine;

Player::Player(GameEngine::InputCommand* inputCommand, GameEngine::Model* model, GameEngine::GameObjectManager* gameObjectManager, GameEngine::Model* bulletModel) : modelComponent_(model) {

	// 入力機能を取得
	inputCommand_ = inputCommand;

	// アニメーション用にモデルを覚えておく
	model_ = model;

	// 弾の生成に使う
	gameObjectManager_ = gameObjectManager;
	bulletModel_ = bulletModel;

	// パラメータ機能
	debugParame_.Register("MoveSpeed", moveSpeed_);
	debugParame_.Register("StickDeadZone", stickDeadZone_);
	debugParame_.Register("TurnSpeed", turnSpeed_);

	// 回避
	int dashIndex = 0;
	debugParame_.Register("Distance", dashDistance_, dashIndex++, "Dash");
	debugParame_.Register("Time", dashTime_, dashIndex++, "Dash");
	debugParame_.Register("SecondScale", secondDashScale_, dashIndex++, "Dash");
	debugParame_.Register("InvincibleTime", dashInvincibleTime_, dashIndex++, "Dash");
	debugParame_.Register("ChainWindow", dashChainWindow_, dashIndex++, "Dash");
	debugParame_.Register("Cooldown", dashCooldown_, dashIndex++, "Dash");
	debugParame_.RegisterWorld("", modelComponent_.worldTransform_);

	int index = 0;
	debugParame_.Register("Speed", bulletSpeed_, index++, "Bullet");
	debugParame_.Register("LifeTime", bulletLifeTime_, index++, "Bullet");
	debugParame_.Register("Scale", bulletScale_, index++, "Bullet");
	debugParame_.Register("ShootOffset", shootOffset_, index++, "Bullet");
	debugParame_.Register("ShootInterval", shootInterval_, index++, "Bullet");

	index = 0;
	debugParame_.Register("WindupTime", windupTime_, index++, "Rush");
	debugParame_.Register("WindupDistance", windupDistance_, index++, "Rush");
	debugParame_.Register("RushTime", rushTime_, index++, "Rush");
	debugParame_.Register("StopOffset", rushStopOffset_, index++, "Rush");
	debugParame_.Register("RiseHeight", rushRiseHeight_, index++, "Rush");
	index = 0;
	debugParame_.Register("ChainDashTime", chainDashTime_, index++, "Chain");
	debugParame_.Register("ChainSearchDistance", chainSearchDistance_, index++, "Chain");
	debugParame_.Register("ChainDamageRate", chainDamageRate_, index++, "Chain");
	debugParame_.Register("FinalDashTimeScale", finalDashTimeScale_, index++, "Chain");
	debugParame_.Register("DirectDashTimeScale", directDashTimeScale_, index++, "Chain");
	debugParame_.Register("DoubleBreakBonus", doubleBreakBonus_, index++, "Chain");
	debugParame_.Register("MaxDistance", rushMaxDistance_, index++, "Rush");
	debugParame_.Register("KnockbackDistance", knockbackDistance_, index++, "Rush");
	debugParame_.Register("KnockbackTime", knockbackTime_, index++, "Rush");
	debugParame_.Register("SlowHoldTime", slowHoldTime_, index++, "Rush");
	debugParame_.Register("SlowTime", slowTime_, index++, "Rush");
	debugParame_.Register("SlowTimeScale", slowTimeScale_, index++, "Rush");

	index = 0;
	debugParame_.Register("Center", arenaCenter_, index++, "Arena");
	debugParame_.Register("Radius", arenaRadius_, index++, "Arena");
	debugParame_.Register("Margin", arenaMargin_, index++, "Arena");

	index = 0;
	debugParame_.Register("MaxHp", maxHp_, index++, "Health");
	debugParame_.Register("BodyRadius", bodyRadius_, index++, "Health");
	debugParame_.Register("BodyOffsetY", bodyOffsetY_, index++, "Health");
	debugParame_.Register("InvincibleTime", damageInvincibleTime_, index++, "Health");
	debugParame_.Register("BlinkSpeed", blinkSpeed_, index++, "Health");

	// 攻撃を受けた時の手応え
	index = 0;
	debugParame_.Register("Shake", damageShake_, index++, "Damage");
	debugParame_.Register("ShakeTime", damageShakeTime_, index++, "Damage");
	debugParame_.Register("FlashAlpha", damageFlashAlpha_, index++, "Damage");
	debugParame_.Register("FlashTime", damageFlashTime_, index++, "Damage");
	debugParame_.Apply();

	// 最初の位置と向きを覚えておく（ムービーの時に戻す）
	startPos_ = modelComponent_.worldTransform_.transform_.translate;
	startRotateY_ = modelComponent_.worldTransform_.transform_.rotate.y;

	// HPを満タンにする
	hp_ = maxHp_;

	// 当たり判定（敵と敵の攻撃に当たる）
	bodyCollider_.SetRadius(bodyRadius_);
	bodyCollider_.SetWorldPosition(GetBodyCenter());
	bodyCollider_.SetCollisionAttribute(kCollisionAttributePlayer);
	bodyCollider_.SetCollisionMask(kCollisionAttributeEnemy | kCollisionAttributeEnemyAttack);
	UserData userData;
	userData.typeID = static_cast<uint32_t>(CollisionTypeID::kPlayer);
	userData.object = this;
	bodyCollider_.SetUserData(userData);
	bodyCollider_.SetOnCollisionEnterCallback([this](const CollisionResult& result) {
		OnCollision(result);
	});
}
void Player::Initialize() {

}

void Player::Update() {
	debugParame_.ApplyIfDirty();

	// ヒットストップ（実時間で進める）
	UpdateHitStop();

	// 被弾後の無敵時間（スローの影響を受けないように実時間）
	if (damageInvincibleTimer_ > 0.0f && !GamePause::IsPaused()) {
		damageInvincibleTimer_ -= FpsCounter::GetDeltaTime();
	}

	// 画面の端の赤い光（実時間で消えていく）
	if (damageFlashTimer_ > 0.0f && !GamePause::IsPaused()) {
		damageFlashTimer_ -= FpsCounter::GetDeltaTime();
	}

	// 回避の受付・待ちの時間（一時停止中は止める）
	if (!GamePause::IsPaused()) {
		UpdateDashTimers(FpsCounter::GetGameDeltaTime());
	}

	if (IsRushing()) {
		// 突進中は他の操作をしない
		UpdateRush();
	} else if (!canControl_ || GamePause::IsPaused()) {
		// 演出中は動かない（突進のマーカーも出さない）
		rushTarget_ = nullptr;
		// 演出が始まったら回避もやめる
		if (!canControl_) {
			isDashing_ = false;
			isDashQueued_ = false;
		}
	} else if (isDashing_) {
		// 回避中は撃たない・突進しない（次の回避の入力だけ受け付ける）
		if (inputCommand_->IsCommandActive("Dash") && dashCount_ == 1) {
			isDashQueued_ = true;
		}
		UpdateDash();
	} else if (inputCommand_->IsCommandActive("Dash") && CanDash()) {
		// 回避
		StartDash();
	} else {
		// 移動
		Move();
		// 向き更新
		Rotate();

		// 弾を撃つ
		Shoot();

		// 凍った相手がいれば突進できる
		FindRushTarget();
		if (rushTarget_ && inputCommand_->IsCommandActive("Rush")) {
			StartRush();
		}
	}

	// ステージの外に出ない（突進中・跳ね返り中も）
	ClampToArena();

	// エフェクト
	UpdateEffects();

	// 当たり判定を合わせる
	bodyCollider_.SetRadius(bodyRadius_);
	bodyCollider_.SetWorldPosition(GetBodyCenter());

	// アニメーションを進める
	if (animator_ && !GamePause::IsPaused()) {
		animator_->ComputeUpdate();
	}

	// 更新処理
	modelComponent_.Update();
}

void Player::Draw() {
	// 被弾後の無敵中は点滅
	bool isBlinkOff = damageInvincibleTimer_ > 0.0f && std::fmod(damageInvincibleTimer_ * blinkSpeed_, 1.0f) < 0.5f;
	if (!isBlinkOff) {
		modelComponent_.DrawRaytracing(renderQueue_);
	}

}

void Player::Move() {
	isMoveInput_ = false;

	Vector3 dir = { 0.0f,0.0f,0.0f };
	// 速さの割合（スティックの倒し具合）
	float speedRate = 1.0f;

	// スティックが倒れていれば、その角度をそのまま使う
	Vector2 stick = GetLeftStick();
	float stickLength = std::sqrt(stick.x * stick.x + stick.y * stick.y);
	if (stickLength > stickDeadZone_) {
		dir = { stick.x / stickLength, 0.0f, stick.y / stickLength };
		// 反応し始めから最後まで倒すまでを0~1にする
		speedRate = (std::min)((stickLength - stickDeadZone_) / (1.0f - stickDeadZone_), 1.0f);
	} else {
		// 移動の操作
		if (inputCommand_->IsCommandActive("MoveUp")) { dir.z += 1.0f; }
		if (inputCommand_->IsCommandActive("MoveDown")) { dir.z -= 1.0f; }
		if (inputCommand_->IsCommandActive("MoveLeft")) { dir.x -= 1.0f; }
		if (inputCommand_->IsCommandActive("MoveRight")) { dir.x += 1.0f; }

		// 入力がなければ動かない
		if (dir.x == 0.0f && dir.z == 0.0f) {
			return;
		}

		// 斜め移動が速くならないように正規化
		dir.Normalize();
	}

	// 移動方向を向きたい角度にする
	targetRotateY_ = std::atan2(dir.x, dir.z);
	isMoveInput_ = true;

	// 位置を更新
	modelComponent_.worldTransform_.transform_.translate += dir * (moveSpeed_ * speedRate * FpsCounter::GetGameDeltaTime());
}

Vector2 Player::GetLeftStick() const {
	XINPUT_STATE state{};
	if (XInputGetState(0, &state) != ERROR_SUCCESS) {
		return { 0.0f,0.0f };
	}

	// -32768~32767 を -1~1 にする
	Vector2 stick = {
		static_cast<float>(state.Gamepad.sThumbLX) / 32767.0f,
		static_cast<float>(state.Gamepad.sThumbLY) / 32767.0f
	};

	// 斜めで1を超えないようにする
	float length = std::sqrt(stick.x * stick.x + stick.y * stick.y);
	if (length > 1.0f) {
		stick.x /= length;
		stick.y /= length;
	}
	return stick;
}

void Player::UpdateEffects() {
	Vector3 bodyPos = GetBodyCenter();
	// 突進の溜め
	GameEffect::UpdateLoop(chargeEffect_, "RushCharge", IsRushWindup(), bodyPos);
	// 突進中の体
	GameEffect::UpdateLoop(rushAuraEffect_, "RushAura", IsRushDash(), bodyPos);
	// 連鎖の軌跡
	GameEffect::UpdateLoop(chainTrailEffect_, "ChainTrail", IsChainDash(), bodyPos);
	// 回避中の残像
	GameEffect::UpdateLoop(dashTrailEffect_, "ChainTrail", isDashing_, bodyPos);
}

bool Player::GetInputDir(Vector3& dir) const {
	// スティックが倒れていれば、その向き
	Vector2 stick = GetLeftStick();
	float stickLength = std::sqrt(stick.x * stick.x + stick.y * stick.y);
	if (stickLength > stickDeadZone_) {
		dir = { stick.x / stickLength, 0.0f, stick.y / stickLength };
		return true;
	}

	// キーボード
	dir = { 0.0f,0.0f,0.0f };
	if (inputCommand_->IsCommandActive("MoveUp")) { dir.z += 1.0f; }
	if (inputCommand_->IsCommandActive("MoveDown")) { dir.z -= 1.0f; }
	if (inputCommand_->IsCommandActive("MoveLeft")) { dir.x -= 1.0f; }
	if (inputCommand_->IsCommandActive("MoveRight")) { dir.x += 1.0f; }
	if (dir.x == 0.0f && dir.z == 0.0f) { return false; }
	dir.Normalize();
	return true;
}

bool Player::CanDash() const {
	// 使い切った後の待ち中はできない
	if (dashCooldownTimer_ > 0.0f) { return false; }
	// 1回目か、2回目の受付中ならできる
	if (dashCount_ == 0) { return true; }
	return dashCount_ == 1 && dashChainTimer_ > 0.0f;
}

void Player::StartDash() {
	// 入力の向きへ。入力がなければ向いている方へ
	if (!GetInputDir(dashDir_)) {
		dashDir_ = GetForward();
	}

	// 2回目は倍率を掛ける
	bool isSecond = (dashCount_ == 1);
	currentDashDistance_ = dashDistance_ * (isSecond ? secondDashScale_ : 1.0f);
	dashCount_++;
	dashChainTimer_ = 0.0f;
	isDashQueued_ = false;

	dashStartPos_ = GetPos();
	dashTimer_ = 0.0f;
	isDashing_ = true;
	dashInvincibleTimer_ = dashInvincibleTime_;

	// 回避する向きを向く
	targetRotateY_ = std::atan2(dashDir_.x, dashDir_.z);
	modelComponent_.worldTransform_.transform_.rotate.y = targetRotateY_;

	// 足元から砂埃
	GameEffect::Play("RushDust", dashStartPos_);
	GameSound::Play("playerDash");
}

void Player::UpdateDash() {
	dashTimer_ += FpsCounter::GetGameDeltaTime();

	// 最初に一気に進んで、最後はゆっくり止まる
	float t = (dashTime_ > 0.0f) ? BossUtility::Clamp01(dashTimer_ / dashTime_) : 1.0f;
	Vector3& pos = modelComponent_.worldTransform_.transform_.translate;
	Vector3 move = dashDir_ * (currentDashDistance_ * BossUtility::EaseOutCubic(t));
	pos.x = dashStartPos_.x + move.x;
	pos.z = dashStartPos_.z + move.z;

	if (t < 1.0f) { return; }

	// 終わり
	isDashing_ = false;
	if (dashCount_ >= 2) {
		// 2回使い切ったので、しばらく待つ
		dashCount_ = 0;
		dashCooldownTimer_ = dashCooldown_;
	} else {
		// 2回目を受け付ける
		dashChainTimer_ = dashChainWindow_;
		// 途中で押されていたら、すぐ2回目
		if (isDashQueued_) {
			StartDash();
		}
	}
}

void Player::UpdateDashTimers(float deltaTime) {
	// 回避の無敵
	if (dashInvincibleTimer_ > 0.0f) {
		dashInvincibleTimer_ -= deltaTime;
	}
	// 使い切った後の待ち
	if (dashCooldownTimer_ > 0.0f) {
		dashCooldownTimer_ -= deltaTime;
	}
	// 2回目の受付（回避中は減らさない。過ぎたら1回目からやり直せる）
	if (!isDashing_ && dashCount_ == 1) {
		dashChainTimer_ -= deltaTime;
		if (dashChainTimer_ <= 0.0f) {
			dashChainTimer_ = 0.0f;
			dashCount_ = 0;
		}
	}
}

void Player::ResetToStart() {
	modelComponent_.worldTransform_.transform_.translate = startPos_;
	modelComponent_.worldTransform_.transform_.rotate.y = startRotateY_;
	targetRotateY_ = startRotateY_;

	// 突進やヒットストップの途中でも、全部やめる
	rushState_ = RushState::kNone;
	rushTimer_ = 0.0f;
	rushTarget_ = nullptr;
	currentPillar_ = nullptr;
	isFinalDash_ = false;
	isDoubleBreak_ = false;
	chainCount_ = 0;
	hitStopState_ = HitStopState::kNone;
	hitStopTimer_ = 0.0f;

	// 回避もやめる
	isDashing_ = false;
	isDashQueued_ = false;
	dashCount_ = 0;
	dashChainTimer_ = 0.0f;
	dashCooldownTimer_ = 0.0f;
	dashInvincibleTimer_ = 0.0f;

	modelComponent_.Update();
}

void Player::Rotate() {
	// 離したらその角度で止まる
	if (!isMoveInput_) { return; }

	// 押した方向へ、決まった速さで回る（少しずつ向きを合わせられるように）
	float& rotateY = modelComponent_.worldTransform_.transform_.rotate.y;
	float diff = BossUtility::WrapAngle(targetRotateY_ - rotateY);
	float maxTurn = turnSpeed_ * FpsCounter::GetGameDeltaTime();
	if (std::abs(diff) <= maxTurn) {
		rotateY = targetRotateY_;
	} else if (diff > 0.0f) {
		rotateY += maxTurn;
	} else {
		rotateY -= maxTurn;
	}
}

Vector3 Player::GetForward() const {
	float rotateY = modelComponent_.worldTransform_.transform_.rotate.y;
	return { std::sin(rotateY), 0.0f, std::cos(rotateY) };
}

void Player::Shoot() {

	// 連射の待ち時間を減らす
	if (shootTimer_ > 0.0f) {
		shootTimer_ -= FpsCounter::GetGameDeltaTime();
	}

	// 撃つ操作がない、または待ち時間中なら撃たない
	if (!inputCommand_->IsCommandActive("Shoot") || shootTimer_ > 0.0f) {
		return;
	}

	// 向いている方向の少し前から撃つ（高さは体の真ん中）
	Vector3 forward = GetForward();
	Vector3 shootPos = GetBodyCenter() + forward * shootOffset_;

	// 弾を生成
	gameObjectManager_->AddObject<PlayerBullet>(bulletModel_, shootPos, forward, bulletSpeed_, bulletLifeTime_, bulletScale_, arenaCenter_, arenaRadius_);
	GameEffect::Play("MuzzleFlash", shootPos);
	GameSound::Play("playerShot");

	// 次に撃てるまでの時間をセット
	shootTimer_ = shootInterval_;
}

void Player::FindRushTarget() {
	rushTarget_ = nullptr;
	if (!boss_) { return; }

	// 候補を集める
	std::vector<IRushTarget*> targets;
	boss_->GetRushTargets(targets);
	// ボス以外の的も候補に入れる
	if (extraRushTarget_) {
		targets.push_back(extraRushTarget_);
	}

	// 凍っている相手の中で一番近いものを狙う
	float nearest = rushMaxDistance_;
	for (IRushTarget* target : targets) {
		if (!target || !target->CanRush()) { continue; }

		float distance = BossUtility::DistanceXZ(GetPos(), target->GetRushPosition());
		if (distance <= nearest) {
			nearest = distance;
			rushTarget_ = target;
		}
	}
}

void Player::StartRush() {
	Vector3& pos = modelComponent_.worldTransform_.transform_.translate;
	GameSound::Play("rushAttack");
	Vector3 targetPos = rushTarget_->GetRushPosition();

	// 相手の方へ一直線
	rushDir_ = BossUtility::DirectionXZ(pos, targetPos, GetForward());
	rushFocusPos_ = targetPos;

	// まずは少し後ろに下がる
	windupStartPos_ = pos;
	// 突進が終わったらこの高さに戻る
	rushGroundY_ = pos.y;

	// 相手の方を向く
	targetRotateY_ = BossUtility::DirectionToRotateY(rushDir_);
	modelComponent_.worldTransform_.transform_.rotate.y = targetRotateY_;

	rushState_ = RushState::kWindup;
	rushTimer_ = 0.0f;

	// 連鎖をはじめから
	currentPillar_ = nullptr;
	isFinalDash_ = false;
	chainCount_ = 0;
	isDoubleBreak_ = false;
	isChainFinish_ = false;

	// 誰に突進したか
	std::string targetName = "Boss";
	if (boss_) {
		HandController* hands = boss_->GetHandController();
		if (rushTarget_ == hands->GetHand(HandSide::kLeft)) { targetName = "LeftHand"; }
		if (rushTarget_ == hands->GetHand(HandSide::kRight)) { targetName = "RightHand"; }
	}
	LogManager::GetInstance().Log("Rush : " + targetName, "Player");
}

void Player::BeginNextDash(bool canUsePillar) {
	Vector3& pos = modelComponent_.worldTransform_.transform_.translate;
	GameSound::Play("rushAttack");

	// 凍った柱があれば、今いる場所から一番近い柱へ
	IcePillar* pillar = (canUsePillar && pillarManager_) ? pillarManager_->FindNearestFrozen(pos, chainSearchDistance_) : nullptr;
	Vector3 targetPos;
	if (pillar) {
		currentPillar_ = pillar;
		isFinalDash_ = false;
		targetPos = pillar->GetCenter();
		currentDashTime_ = chainDashTime_;

		// 柱の真ん中を通り抜ける（浮いた高さのまま）
		rushDir_ = BossUtility::DirectionXZ(pos, targetPos, rushDir_);
		rushStartPos_ = pos;
		rushEndPos_ = { targetPos.x, rushGroundY_ + rushRiseHeight_, targetPos.z };
	} else {
		// 柱が無ければ最後の相手へ。スローにしてカメラも寄せる
		currentPillar_ = nullptr;
		isFinalDash_ = true;
		targetPos = rushTarget_ ? rushTarget_->GetRushPosition() : pos + rushDir_;
		currentDashTime_ = rushTime_;
		finalDashCount_++;
		isBreakTargetBoss_ = (boss_ && rushTarget_ == static_cast<IRushTarget*>(boss_));
		// 柱を連鎖した時は強いスロー、直行の時は控えめなスロー（2体目へ続ける時は1体目に合わせる）
		if (chainCount_ > 0) {
			isChainFinish_ = true;
		}
		FpsCounter::SetTimeScale(isChainFinish_ ? finalDashTimeScale_ : directDashTimeScale_);

		rushDir_ = BossUtility::DirectionXZ(pos, targetPos, rushDir_);
		float distance = BossUtility::DistanceXZ(pos, targetPos);
		float radius = rushTarget_ ? rushTarget_->GetRushRadius() : 0.0f;
		float stopDistance = (std::max)(distance - radius - rushStopOffset_, 0.0f);
		rushStartPos_ = pos;
		rushEndPos_ = pos + rushDir_ * stopDistance;
		// 斜め上から、体の真ん中が相手の真ん中に来る高さへ突っ込む（地面より下には行かない）
		rushEndPos_.y = (std::max)(targetPos.y - bodyOffsetY_, rushGroundY_);
	}
	rushFocusPos_ = targetPos;

	targetRotateY_ = BossUtility::DirectionToRotateY(rushDir_);
	modelComponent_.worldTransform_.transform_.rotate.y = targetRotateY_;

	rushState_ = RushState::kRush;
	rushTimer_ = 0.0f;
}

float Player::GetFinalDashProgress() const {
	if (!isFinalDash_) { return 1.0f; }
	if (currentDashTime_ <= 0.0f) { return 1.0f; }
	return BossUtility::Clamp01(rushTimer_ / currentDashTime_);
}

Vector3 Player::GetRushTargetPos() const {
	if (rushTarget_) {
		return rushTarget_->GetRushPosition();
	}
	return rushFocusPos_;
}

IRushTarget* Player::FindOtherFrozenTarget() const {
	if (!boss_) { return nullptr; }
	std::vector<IRushTarget*> targets;
	boss_->GetRushTargets(targets);
	for (IRushTarget* target : targets) {
		if (target && target != rushTarget_ && target->CanRush()) {
			return target;
		}
	}
	return nullptr;
}

void Player::UpdateRush() {
	Vector3& pos = modelComponent_.worldTransform_.transform_.translate;
	rushTimer_ += FpsCounter::GetGameDeltaTime();

	switch (rushState_) {
	case RushState::kWindup:
	{
		// 相手と反対へ少し下がる（だんだんゆっくりになって止まる）
		float t = (windupTime_ > 0.0f) ? rushTimer_ / windupTime_ : 1.0f;
		Vector3 backPos = windupStartPos_ + rushDir_ * (-windupDistance_);
		pos = BossUtility::Lerp(windupStartPos_, backPos, BossUtility::EaseOutCubic(t));
		// 下がりながら少し浮く
		pos.y = rushGroundY_ + rushRiseHeight_ * BossUtility::EaseOutCubic(t);

		// 相手が溜め中に動いても追えるように、下がりきってから行き先を決める
		if (t >= 1.0f) {
			// 飛び出す時の砂埃
			GameEffect::Play("RushDust", { pos.x, rushGroundY_, pos.z });
			// ぴゅーん（凍った柱があれば、まずは一番近い柱へ）
			BeginNextDash(true);
		}
		break;
	}

	case RushState::kRush:
	{
		// 一瞬で突っ込む
		float t = (currentDashTime_ > 0.0f) ? rushTimer_ / currentDashTime_ : 1.0f;
		pos = BossUtility::Lerp(rushStartPos_, rushEndPos_, BossUtility::Clamp01(t));

		if (t >= 1.0f) {
			// 柱に着いたら砕いて、次の行き先へ
			if (currentPillar_) {
				// 当たった手応え（プレイヤーの体の位置に、鋭い光を出す）
				GameEffect::Play("PillarRushHit", GetBodyCenter());
				currentPillar_->Break();
				currentPillar_ = nullptr;
				chainCount_++;
				BeginNextDash(true);
				break;
			}

			// 最後の相手に着いた。スローはここで終わり
			isFinalDash_ = false;
			FpsCounter::SetTimeScale(1.0f);

			// 着いた時にまだ凍っていれば割る（連鎖した柱の数だけダメージが上がる）
			if (rushTarget_ && rushTarget_->CanRush()) {
				float bonus = 1.0f + chainDamageRate_ * static_cast<float>(chainCount_);
				if (isDoubleBreak_) {
					bonus *= doubleBreakBonus_;
				}
				rushTarget_->SetRushBonusRate(bonus);
				rushTarget_->OnRushHit();
				LogManager::GetInstance().Log("RushHit : Chain " + std::to_string(chainCount_) + (isDoubleBreak_ ? " (Double)" : ""), "Player");

				// もう1体凍っていれば、続けてそっちも割りに行く（両手を同時に凍らせた時）
				IRushTarget* other = isDoubleBreak_ ? nullptr : FindOtherFrozenTarget();
				if (other) {
					rushTarget_ = other;
					isDoubleBreak_ = true;
					BeginNextDash(false);
					break;
				}

				// 当たった瞬間からスロー
				hitStopState_ = HitStopState::kHold;
				hitStopTimer_ = 0.0f;
				FpsCounter::SetTimeScale(slowTimeScale_);
			}
			rushTarget_ = nullptr;

			// 跳ね返る
			knockbackStartPos_ = pos;
			rushState_ = RushState::kKnockback;
			rushTimer_ = 0.0f;
		}
		break;
	}

	case RushState::kKnockback:
	{
		// 後ろへ跳ね返る（スローの影響を受ける）
		float t = (knockbackTime_ > 0.0f) ? rushTimer_ / knockbackTime_ : 1.0f;
		Vector3 endPos = knockbackStartPos_ + rushDir_ * (-knockbackDistance_);
		// 跳ね返りながら元の高さに戻る
		endPos.y = rushGroundY_;
		pos = BossUtility::Lerp(knockbackStartPos_, endPos, BossUtility::EaseOutCubic(t));

		if (t >= 1.0f) {
			rushState_ = RushState::kNone;
		}
		break;
	}

	default:
		break;
	}
}

void Player::UpdateHitStop() {
	if (hitStopState_ == HitStopState::kNone) { return; }

	// 一時停止中は進めない（時間の速さも触らない）
	if (GamePause::IsPaused()) { return; }

	// ボスがとどめのスローをしている間は、時間の速さはそっちに任せる
	// （ヒットストップは終わらせないので、砕いた時のカメラのまま暗転していく。ムービーに切り替わる時に終わる）
	if (boss_ && boss_->IsControllingTimeScale()) {
		return;
	}

	// 時間が止まっていても進むように実時間を使う
	hitStopTimer_ += FpsCounter::GetDeltaTime();

	switch (hitStopState_) {
	case HitStopState::kHold:
		// スローのまま少し保つ
		FpsCounter::SetTimeScale(slowTimeScale_);
		if (hitStopTimer_ >= slowHoldTime_) {
			hitStopState_ = HitStopState::kRecover;
			hitStopTimer_ = 0.0f;
		}
		break;

	case HitStopState::kRecover:
	{
		// スローからだんだん元の速さへ
		float t = (slowTime_ > 0.0f) ? hitStopTimer_ / slowTime_ : 1.0f;
		FpsCounter::SetTimeScale(BossUtility::Lerp(slowTimeScale_, 1.0f, BossUtility::EaseInCubic(t)));

		if (t >= 1.0f) {
			hitStopState_ = HitStopState::kNone;
			FpsCounter::SetTimeScale(1.0f);
		}
		break;
	}

	default:
		break;
	}
}

void Player::ClampToArena() {
	Vector3& pos = modelComponent_.worldTransform_.transform_.translate;
	float limit = (std::max)(arenaRadius_ - arenaMargin_, 0.0f);

	// 中心からの距離が半径を超えていたら、円の上まで戻す
	Vector3 diff = { pos.x - arenaCenter_.x, 0.0f, pos.z - arenaCenter_.z };
	float distance = BossUtility::LengthXZ(diff);
	if (distance > limit && distance > 0.0f) {
		float scale = limit / distance;
		pos.x = arenaCenter_.x + diff.x * scale;
		pos.z = arenaCenter_.z + diff.z * scale;
	}
}

void Player::OnCollision(const GameEngine::CollisionResult& result) {
	// 敵の弾と敵の攻撃だけダメージを受ける（体に触れただけでは受けない）
	uint32_t typeID = result.userData.typeID;
	if (typeID == static_cast<uint32_t>(CollisionTypeID::kEnemyBullet)) {
		TakeDamage(1, "EnemyBullet");
	} else if (typeID == static_cast<uint32_t>(CollisionTypeID::kBossAttack)) {
		TakeDamage(1, "BossAttack");
	}
}

float Player::GetDamageFlashRate() const {
	if (damageFlashTimer_ <= 0.0f || damageFlashTime_ <= 0.0f) { return 0.0f; }
	// 受けた瞬間が一番濃くて、だんだん消える（最後はゆっくり）
	float t = damageFlashTimer_ / damageFlashTime_;
	return damageFlashAlpha_ * t * t;
}

void Player::TakeDamage(int32_t damage, const std::string& cause) {
	// 無敵中・やられた後は受けない
	if (IsInvincible() || isDead_) { return; }

	hp_ = (std::max)(hp_ - damage, 0);
	damageInvincibleTimer_ = damageInvincibleTime_;
	GameEffect::Play("PlayerHit", GetBodyCenter());
	GameSound::Play("playerHit");
	// カメラを揺らして、画面の端を赤く光らせる
	CameraShake::Add(damageShake_, damageShakeTime_);
	damageFlashTimer_ = damageFlashTime_;
	LogManager::GetInstance().Log("Damage : HP " + std::to_string(hp_) + " / " + std::to_string(maxHp_) + " (by " + cause + ")", "Player");

	// 0になったらやられた（ゲームオーバーはまだ無いのでログだけ）
	if (hp_ <= 0) {
		isDead_ = true;
		LogManager::GetInstance().Log("Dead", "Player");
	}
}

void Player::SetAnimations(const std::map<std::string, AnimationData>* animations) {
	if (!animations || !animations->count("Idle")) { return; }

	animator_ = std::make_unique<Animator>();
	animator_->Initialize(model_, &animations->at("Idle"));
	animator_->SetIsLoop(true);
	// 描画の時にこのAnimatorの変形結果を使う
	modelComponent_.SetAnimator(animator_.get());
}
