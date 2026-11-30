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
	debugParame_.Register("MaxDistance", rushMaxDistance_, index++, "Rush");
	debugParame_.Register("KnockbackDistance", knockbackDistance_, index++, "Rush");
	debugParame_.Register("KnockbackTime", knockbackTime_, index++, "Rush");
	debugParame_.Register("SlowHoldTime", slowHoldTime_, index++, "Rush");
	debugParame_.Register("SlowTime", slowTime_, index++, "Rush");
	debugParame_.Register("SlowTimeScale", slowTimeScale_, index++, "Rush");
	debugParame_.Register("RingScale", rushRingScale_, index++, "Rush");
	debugParame_.Register("LineWidth", rushLineWidth_, index++, "Rush");
	debugParame_.Register("MarkerColor", rushMarkerColor_, index++, "Rush");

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
	debugParame_.Apply();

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

	if (IsRushing()) {
		// 突進中は他の操作をしない
		UpdateRush();
	} else if (!canControl_ || GamePause::IsPaused()) {
		// 演出中は動かない（突進のマーカーも出さない）
		rushTarget_ = nullptr;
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

	// 当たり判定を合わせる
	bodyCollider_.SetRadius(bodyRadius_);
	bodyCollider_.SetWorldPosition(GetBodyCenter());

	// 突進のマーカー
	UpdateRushMarker();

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

	// 突進のマーカー
	if (rushRingMarker_) { rushRingMarker_->Draw(renderQueue_); }
	if (rushLineMarker_) { rushLineMarker_->Draw(renderQueue_); }
}

void Player::Move() {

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

void Player::Rotate() {
	// 倒した方向へその瞬間に向く
	modelComponent_.worldTransform_.transform_.rotate.y = targetRotateY_;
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
	gameObjectManager_->AddObject<PlayerBullet>(bulletModel_, shootPos, forward, bulletSpeed_, bulletLifeTime_, bulletScale_);

	// 次に撃てるまでの時間をセット
	shootTimer_ = shootInterval_;
}

void Player::SetRushMarkerModels(GameEngine::Model* circleModel, GameEngine::Model* rectModel) {
	rushRingMarker_ = std::make_unique<AttackRangeIndicator>(circleModel, rectModel);
	rushLineMarker_ = std::make_unique<AttackRangeIndicator>(circleModel, rectModel);
}

void Player::FindRushTarget() {
	rushTarget_ = nullptr;
	if (!boss_) { return; }

	// 候補を集める
	std::vector<IRushTarget*> targets;
	boss_->GetRushTargets(targets);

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

	// 誰に突進したか
	std::string targetName = "Boss";
	if (boss_) {
		HandController* hands = boss_->GetHandController();
		if (rushTarget_ == hands->GetHand(HandSide::kLeft)) { targetName = "LeftHand"; }
		if (rushTarget_ == hands->GetHand(HandSide::kRight)) { targetName = "RightHand"; }
	}
	LogManager::GetInstance().Log("Rush : " + targetName, "Player");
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
			Vector3 targetPos = rushTarget_ ? rushTarget_->GetRushPosition() : pos + rushDir_;
			rushFocusPos_ = targetPos;
			rushDir_ = BossUtility::DirectionXZ(pos, targetPos, rushDir_);
			float distance = BossUtility::DistanceXZ(pos, targetPos);
			float radius = rushTarget_ ? rushTarget_->GetRushRadius() : 0.0f;
			float stopDistance = (std::max)(distance - radius - rushStopOffset_, 0.0f);

			rushStartPos_ = pos;
			rushEndPos_ = pos + rushDir_ * stopDistance;
			// 斜め上から、体の真ん中が相手の真ん中に来る高さへ突っ込む（地面より下には行かない）
			rushEndPos_.y = (std::max)(targetPos.y - bodyOffsetY_, rushGroundY_);

			targetRotateY_ = BossUtility::DirectionToRotateY(rushDir_);
			modelComponent_.worldTransform_.transform_.rotate.y = targetRotateY_;

			// ぴゅーん
			rushState_ = RushState::kRush;
			rushTimer_ = 0.0f;
		}
		break;
	}

	case RushState::kRush:
	{
		// 一瞬で突っ込む
		float t = (rushTime_ > 0.0f) ? rushTimer_ / rushTime_ : 1.0f;
		pos = BossUtility::Lerp(rushStartPos_, rushEndPos_, BossUtility::Clamp01(t));

		if (t >= 1.0f) {
			// 着いた時にまだ凍っていれば割る
			if (rushTarget_ && rushTarget_->CanRush()) {
				rushTarget_->OnRushHit();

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

	// ボスが第2フェーズ演出のスローをしている間は、そっちに任せて終わる
	if (boss_ && boss_->IsControllingTimeScale()) {
		hitStopState_ = HitStopState::kNone;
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

void Player::UpdateRushMarker() {
	if (!rushRingMarker_ || !rushLineMarker_) { return; }

	// 狙える相手がいなければ隠す
	if (!rushTarget_ || IsRushing()) {
		rushRingMarker_->Hide();
		rushLineMarker_->Hide();
		rushRingMarker_->Update();
		rushLineMarker_->Update();
		return;
	}

	rushMarkerTimer_ += FpsCounter::GetDeltaTime();
	Vector3 targetPos = rushTarget_->GetRushPosition();
	float groundY = GetPos().y;

	// 相手の足元のリング（ドクドクさせる）
	float pulse = 1.0f + std::sin(rushMarkerTimer_ * 10.0f) * 0.08f;
	rushRingMarker_->areaColor_ = rushMarkerColor_;
	rushRingMarker_->groundHeight_ = groundY;
	rushRingMarker_->SetCircle(targetPos, rushTarget_->GetRushRadius() * rushRingScale_ * pulse);
	rushRingMarker_->SetProgress(0.0f);
	rushRingMarker_->Show();

	// 自分から相手までの線
	Vector3 dir = BossUtility::DirectionXZ(GetPos(), targetPos, GetForward());
	float distance = BossUtility::DistanceXZ(GetPos(), targetPos);
	rushLineMarker_->areaColor_ = rushMarkerColor_;
	rushLineMarker_->groundHeight_ = groundY;
	rushLineMarker_->SetRect(GetPos(), dir, distance, rushLineWidth_);
	rushLineMarker_->SetProgress(0.0f);
	rushLineMarker_->Show();

	rushRingMarker_->Update();
	rushLineMarker_->Update();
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

void Player::TakeDamage(int32_t damage, const std::string& cause) {
	// 無敵中・やられた後は受けない
	if (IsInvincible() || isDead_) { return; }

	hp_ = (std::max)(hp_ - damage, 0);
	damageInvincibleTimer_ = damageInvincibleTime_;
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
