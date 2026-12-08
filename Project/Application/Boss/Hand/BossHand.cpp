#include "pch.h"
#include "BossHand.h"
#include "FPSCounter.h"
#include "Application/CollisionConfig.h"
#include "Application/Player/Player.h"
#include "Application/Bullet/EnemyBullet.h"
#include "Application/Boss/BossUtility.h"
#include "Application/Boss/Pillar/PillarManager.h"
#include "LogManager.h"
#include "Application/Camera/CameraShake.h"
#include "Application/Effect/GameEffect.h"
#include "Application/Effect/GameSound.h"
#include <cmath>
#include <algorithm>

using namespace GameEngine;

BossHand::BossHand(HandSide side, const BossModels& models, GameEngine::GameObjectManager* gameObjectManager, const Player* player, const HandParam* param) :
	modelComponent_(side == HandSide::kRight ? models.handR : models.handL), indicator_(models.rangeCircle, models.rangeRect) {

	side_ = side;
	sideSign_ = (side_ == HandSide::kLeft) ? 1.0f : -1.0f;
	models_ = models;
	gameObjectManager_ = gameObjectManager;
	player_ = player;
	param_ = param;

	// 凍結ゲージ
	freezeGauge_.SetParam(&param_->freeze);

	// HPを満タンにする
	hp_ = param_->maxHp;

	// 大きさ・回転・位置
	float scale = param_->scale;
	modelComponent_.worldTransform_.Initialize({ {scale,scale,scale},{0.0f,0.0f,0.0f},{0.0f,param_->homeHeight,0.0f} });

	// 弾を受ける当たり判定（プレイヤーの弾にだけ当たる）
	bodyCollider_.SetRadius(param_->bodyRadius);
	bodyCollider_.SetCollisionAttribute(kCollisionAttributeEnemy);
	bodyCollider_.SetCollisionMask(kCollisionAttributePlayer);
	UserData bodyData;
	bodyData.typeID = static_cast<uint32_t>(CollisionTypeID::kBossHand);
	bodyData.object = this;
	bodyCollider_.SetUserData(bodyData);
	bodyCollider_.SetOnCollisionEnterCallback([this](const CollisionResult& result) {
		OnCollision(result);
	});

	// 攻撃の当たり判定（攻撃中だけ出す）
	attackCollider_.SetCollisionAttribute(kCollisionAttributeEnemyAttack);
	attackCollider_.SetCollisionMask(kCollisionAttributePlayer);
	UserData attackData;
	attackData.typeID = static_cast<uint32_t>(CollisionTypeID::kBossAttack);
	attackData.object = this;
	attackCollider_.SetUserData(attackData);
	attackCollider_.SetActive(false);

	indicator_.groundHeight_ = param_->groundHeight;

	// -- アニメーションと凍結の氷 --
	bool isRight = (side_ == HandSide::kRight);
	GameEngine::Model* handModel = isRight ? models.handR : models.handL;
	GameEngine::Model* ice1Model = isRight ? models.handIce1R : models.handIce1L;
	GameEngine::Model* ice2Model = isRight ? models.handIce2R : models.handIce2L;
	GameEngine::Model* frozenModel = isRight ? models.handFrozenIceR : models.handFrozenIceL;
	animations_ = isRight ? models.handAnimationsR : models.handAnimationsL;

	// 待機のアニメーションから始める
	if (animations_ && animations_->count("Idle")) {
		const AnimationData* idle = &animations_->at("Idle");
		animator_ = std::make_unique<Animator>();
		animator_->Initialize(handModel, idle);
		animator_->SetIsLoop(true);
		// 描画の時にこのAnimatorの変形結果を使う
		modelComponent_.SetAnimator(animator_.get());

		// 段階1・2の氷は手と同じ骨なので、同じアニメーションを使い回す
		if (ice1Model) {
			ice1Component_ = std::make_unique<ModelComponent>(ice1Model);
			SetupIceComponent(*ice1Component_, iceMaterial_);
			ice1Animator_ = std::make_unique<Animator>();
			ice1Animator_->Initialize(ice1Model, idle);
			ice1Animator_->SetIsLoop(true);
			ice1Component_->SetAnimator(ice1Animator_.get());
		}
		if (ice2Model) {
			ice2Component_ = std::make_unique<ModelComponent>(ice2Model);
			SetupIceComponent(*ice2Component_, ice2Material_);
			ice2Animator_ = std::make_unique<Animator>();
			ice2Animator_->Initialize(ice2Model, idle);
			ice2Animator_->SetIsLoop(true);
			ice2Component_->SetAnimator(ice2Animator_.get());
		}
		currentAnimation_ = "Idle";
		currentAnimationData_ = idle;
		animationTime_ = 0.0f;
		isAnimationLoop_ = true;
	}

	// 凍結時の砕ける氷（当たり判定は使わないので切っておく）
	if (frozenModel) {
		std::string name = isRight ? "BossHandFrozenIce_R" : "BossHandFrozenIce_L";
		frozenIce_ = std::make_unique<DestructibleObject>(name, frozenModel, static_cast<uint32_t>(CollisionTypeID::kBossHand), kCollisionAttributeEnemy);
		frozenIce_->SetIsColliderActive(false);
		frozenIce_->SetGroundHeight(param_->groundHeight);
	}
}

void BossHand::Initialize() {

}

void BossHand::Update() {
	float deltaTime = FpsCounter::GetGameDeltaTime();
	floatTimer_ += deltaTime;

	switch (state_) {
	case State::kIdle:
		UpdateIdle(deltaTime);
		break;
	case State::kAttack:
		UpdateAttack(deltaTime);
		break;
	case State::kFreeze:
		UpdateFreeze(deltaTime);
		break;
	case State::kStun:
		UpdateStun(deltaTime);
		break;
	case State::kAppearance:
		UpdateAppearance(deltaTime);
		break;
	case State::kRecover:
		UpdateRecover(deltaTime);
		break;
	default:
		break;
	}

	// 凍結ゲージは待機中と攻撃中だけ減る
	if (state_ == State::kIdle || state_ == State::kAttack) {
		freezeGauge_.Update(deltaTime);
	}

	// 当たり判定を手に合わせる
	const Vector3& pos = GetPos();
	bodyCollider_.SetRadius(param_->bodyRadius);
	bodyCollider_.SetWorldPosition(pos);
	attackCollider_.SetWorldPosition(pos);

	// 大きさはエディタで変わるかもしれないので毎回入れる
	float scale = param_->scale;
	modelComponent_.worldTransform_.transform_.scale = { scale,scale,scale };
	indicator_.groundHeight_ = param_->groundHeight;

	// 色を更新
	UpdateColor();

	// 待機中は待機のアニメーション
	if (state_ == State::kIdle || state_ == State::kAppearance) {
		PlayAnimation("Idle", true);
	}

	// アニメーションを進める
	UpdateAnimation();

	// 更新処理
	modelComponent_.Update();
	indicator_.Update();

	// 氷を手に合わせる
	UpdateIce(deltaTime);

	// エフェクト
	UpdateEffects();
}

void BossHand::UpdateEffects() {
	const Vector3& pos = GetPos();
	Vector3 groundPos = { pos.x, param_->groundHeight, pos.z };
	// 凍っている間は冷気
	GameEffect::UpdateLoop(frostEffect_, "FrostMistLarge", state_ == State::kFreeze, pos);
	// 横払い・挟み撃ちで突っ込んでいる間は、真下の地面に砂埃
	bool isAction = (state_ == State::kAttack && step_ == AttackStep::kAction);
	GameEffect::UpdateLoop(sweepDustEffect_, "SweepDust", isAction && actionType_ == HandActionType::kPunch, groundPos);
	GameEffect::UpdateLoop(pincerDustEffect_, "PincerDust", isAction && actionType_ == HandActionType::kPincer, groundPos);
}

void BossHand::Draw() {
	// 見えなくしている時は描画しない
	if (isHidden_) { return; }

	modelComponent_.DrawRaytracing(renderQueue_);
	DrawIce();
	indicator_.Draw(renderQueue_);
}

void BossHand::StartAction(HandActionType type, float startDelay) {
	// 待機中じゃないと攻撃できない
	if (state_ != State::kIdle) { return; }

	// 選択された攻撃に応じて手ごとにグループを分けてログ
	const char* actionNames[] = { "Slam", "Punch", "ShotHoming", "Shot", "Pincer", "PairShot", "PillarDrop", "GroundPunch" };
	std::string handName = (side_ == HandSide::kLeft) ? "LeftHand" : "RightHand";
	LogManager::GetInstance().Log(std::string("Action : ") + actionNames[static_cast<int>(type)], handName);

	state_ = State::kAttack;
	actionType_ = type;
	startDelay_ = startDelay;
	shotIndex_ = 0;
	shotTimer_ = 0.0f;
	actionMoved_ = 0.0f;
	isSlamLanded_ = false;

	// 攻撃に合わせた手の形
	switch (type) {
	case HandActionType::kSlam:
		PlayAnimation("Slam", false, true);
		break;
	case HandActionType::kPunch:
		PlayAnimation("Punch", false, true);
		break;
	case HandActionType::kPincer:
		PlayAnimation("Pincer", false, true);
		break;
	case HandActionType::kPillarDrop:
		// 手を開いたまま掲げる
		PlayAnimation("Idle", true);
		break;
	case HandActionType::kGroundPunch:
		// グーで殴る
		PlayAnimation("Slam", false, true);
		break;
	default:
		// 射撃は全部指鉄砲
		PlayAnimation("Shot", false, true);
		break;
	}

	ChangeStep(AttackStep::kWait);
}

bool BossHand::ConsumePunchLanded() {
	bool isLanded = isPunchLanded_;
	isPunchLanded_ = false;
	return isLanded;
}

void BossHand::RemoveWindupShake() {
	modelComponent_.worldTransform_.transform_.translate -= windupShakeOffset_;
	windupShakeOffset_ = { 0.0f,0.0f,0.0f };
}

void BossHand::AddWindupShake(float rate) {
	// 最初は小さく、最後に一気に大きくなる
	float amount = param_->slamShakeMax * rate * rate;
	float time = stepTimer_ * param_->slamShakeSpeed;
	windupShakeOffset_ = { std::sin(time) * amount, 0.0f, std::cos(time * 1.3f) * amount };
	modelComponent_.worldTransform_.transform_.translate += windupShakeOffset_;
}

void BossHand::UpdateGroundPunch(float deltaTime) {
	Vector3& pos = modelComponent_.worldTransform_.transform_.translate;

	switch (step_) {
	case AttackStep::kWindup:
	{
		// 揺れを外してから動かす
		RemoveWindupShake();

		// 今の位置から振り上げる
		if (isStepFirstFrame_) {
			actionStartPos_ = pos;
			actionTargetPos_ = { pos.x, pos.y + param_->groundPunchRaiseHeight, pos.z };
		}
		float t = BossUtility::Clamp01(stepTimer_ / param_->groundPunchWindupTime);
		pos = BossUtility::Lerp(actionStartPos_, actionTargetPos_, BossUtility::EaseOutCubic(t));

		// 振り下ろす直前に向かって、だんだん大きく揺れる
		AddWindupShake(t);

		if (stepTimer_ >= param_->groundPunchWindupTime) {
			ChangeStep(AttackStep::kAction);
		}
		break;
	}

	case AttackStep::kAction:
	{
		// 真下へ一気に振り下ろす
		float groundY = param_->groundHeight + param_->bodyRadius;
		pos.y -= param_->groundPunchFallSpeed * deltaTime;
		if (pos.y <= groundY) {
			pos.y = groundY;
			// ズドン
			GameEffect::Play("FistImpact", { pos.x, param_->groundHeight, pos.z });
			GameSound::Play("fistAttack");
			CameraShake::Add(param_->groundPunchShake, param_->groundPunchShakeTime);
			SetAttackHit(true, param_->slamRadius);
			isPunchLanded_ = true;
			ChangeStep(AttackStep::kRecovery);
		}
		break;
	}

	case AttackStep::kRecovery:
		// 当たり判定は少しの間だけ
		if (stepTimer_ >= param_->slamHitTime) {
			SetAttackHit(false);
		}
		if (stepTimer_ >= param_->groundPunchRecoveryTime) {
			BeginReturn();
		}
		break;

	default:
		break;
	}
}

bool BossHand::ConsumeBroken() {
	bool isBroken = isBrokenNotice_;
	isBrokenNotice_ = false;
	return isBroken;
}

bool BossHand::BreakFreeze() {
	// 凍結中じゃなければ砕けない
	if (state_ != State::kFreeze) { return false; }

	// 氷を砕く（プレイヤー側から当たったことにする）
	ShatterIce();
	GameSound::Play("bossIceBreak");
	GameSound::Play("bossIceBreak_Ring");

	// 氷が砕けたら、残っている柱も全部砕ける
	if (pillarManager_) {
		pillarManager_->BreakAll();
	}
	// 次の攻撃で柱を落とすように、HandControllerに知らせる
	isBrokenNotice_ = true;

	// 大ダメージ（気絶のログより先に出す）
	float damage = param_->breakDamage * rushBonusRate_;
	rushBonusRate_ = 1.0f;
	LogManager::GetInstance().Log("BreakFreeze : HP " + std::to_string(static_cast<int>((std::max)(hp_ - damage, 0.0f))) + " / " + std::to_string(static_cast<int>(param_->maxHp)), (side_ == HandSide::kLeft) ? "LeftHand" : "RightHand");
	TakeDamage(damage);

	// HPが残っていれば、やられのアニメーションが終わってからまた動き出す
	if (state_ != State::kStun) {
		freezeGauge_.Reset();
		PlayAnimation("Hit", false, true);
		state_ = State::kRecover;
		recoverTimer_ = (currentAnimation_ == "Hit" && currentAnimationData_) ? currentAnimationData_->duration : 0.8f;
	}
	return true;
}

void BossHand::ForceFreeze() {
	if (state_ == State::kStun || state_ == State::kFreeze) { return; }
	freezeGauge_.Add(param_->freeze.max);
	EnterFreeze();
}

void BossHand::StartAppearance(float height, float time) {
	state_ = State::kAppearance;
	appearanceTimer_ = 0.0f;
	appearanceTime_ = time;
	appearanceHeight_ = height;

	// 最初から上に置いておく
	Vector3 target = homePos_;
	ClampToArena(target);
	modelComponent_.worldTransform_.transform_.translate = { target.x, target.y + height, target.z };
	PlayAnimation("Idle", true);
}

void BossHand::UpdateIdle(float deltaTime) {
	Vector3& pos = modelComponent_.worldTransform_.transform_.translate;

	// 待機位置でふわふわ（待機位置がステージの外なら内側に寄せる）
	Vector3 target = homePos_;
	// 待機位置の周りをゆっくり8の字に揺れる（左右で逆向き）
	float swayTime = floatTimer_ * param_->swaySpeed;
	target.x += std::sin(swayTime) * param_->swayWidth * sideSign_;
	target.z += std::sin(swayTime * 2.0f) * param_->swayDepth;
	ClampToArena(target);
	target.y += std::sin(floatTimer_ * param_->floatSpeed) * param_->floatAmplitude;

	// 待機位置へ寄っていく
	float t = (std::min)(param_->followSpeed * deltaTime, 1.0f);
	pos = BossUtility::Lerp(pos, target, t);

	// プレイヤーの方を向く
	if (player_) {
		Vector3 dir = BossUtility::DirectionXZ(pos, player_->GetPos());
		modelComponent_.worldTransform_.transform_.rotate.y = BossUtility::DirectionToRotateY(dir);
	}
}

void BossHand::UpdateAttack(float deltaTime) {
	stepTimer_ += deltaTime;

	// 指鉄砲の間はプレイヤーを見続ける（戻り始めたらやめる）
	if (IsShotAction() && step_ != AttackStep::kReturn) {
		TurnToPlayer(deltaTime);
	}

	// 始まるまで待つ
	if (step_ == AttackStep::kWait) {
		if (stepTimer_ >= startDelay_) {
			ChangeStep(AttackStep::kWindup);
		}
		return;
	}

	// 待機位置へ戻るのはどの攻撃も同じ
	if (step_ == AttackStep::kReturn) {
		UpdateReturn(deltaTime);
		return;
	}

	// 段階が変わったかを見るために覚えておく
	AttackStep prevStep = step_;

	switch (actionType_) {
	case HandActionType::kSlam:
		UpdateSlam(deltaTime);
		break;
	case HandActionType::kPunch:
		UpdatePunch(deltaTime);
		break;
	case HandActionType::kShotHoming:
		UpdateShotHoming(deltaTime);
		break;
	case HandActionType::kShot:
		UpdateShot(deltaTime);
		break;
	case HandActionType::kPincer:
		UpdatePincer(deltaTime);
		break;
	case HandActionType::kPairShot:
		UpdatePairShot(deltaTime);
		break;
	case HandActionType::kPillarDrop:
		UpdatePillarDrop(deltaTime);
		break;
	case HandActionType::kGroundPunch:
		UpdateGroundPunch(deltaTime);
		break;
	default:
		break;
	}

	// 段階が変わってなければ、もう最初のフレームではない
	if (step_ == prevStep) {
		isStepFirstFrame_ = false;
	}
}

void BossHand::UpdateFreeze(float deltaTime) {
	// その場で固まる。時間が経ったら自然に解ける
	freezeTimer_ -= deltaTime;
	if (freezeTimer_ <= 0.0f) {
		LogManager::GetInstance().Log("Thaw (timeout)", (side_ == HandSide::kLeft) ? "LeftHand" : "RightHand");
		Thaw();
	}
}

void BossHand::UpdateStun(float deltaTime) {
	Vector3& pos = modelComponent_.worldTransform_.transform_.translate;

	// 地面に落ちて倒れたまま
	float groundY = param_->groundHeight + param_->bodyRadius * 0.5f;
	pos.y = BossUtility::Lerp(pos.y, groundY, (std::min)(8.0f * deltaTime, 1.0f));
}

void BossHand::UpdateAppearance(float deltaTime) {
	appearanceTimer_ += deltaTime;
	Vector3& pos = modelComponent_.worldTransform_.transform_.translate;

	// 待機位置の上からだんだんゆっくり降りてくる
	float t = (appearanceTime_ > 0.0f) ? appearanceTimer_ / appearanceTime_ : 1.0f;
	Vector3 target = homePos_;
	ClampToArena(target);
	pos = { target.x, target.y + appearanceHeight_ * (1.0f - BossUtility::EaseOutCubic(t)), target.z };

	// プレイヤーの方を向く
	if (player_) {
		Vector3 dir = BossUtility::DirectionXZ(pos, player_->GetPos());
		modelComponent_.worldTransform_.transform_.rotate.y = BossUtility::DirectionToRotateY(dir);
	}

	// 降りきっても、ボスの演出が終わるまでは待機位置で止まったまま（揺れない）
}

bool BossHand::IsShotAction() const {
	return actionType_ == HandActionType::kShotHoming || actionType_ == HandActionType::kShot || actionType_ == HandActionType::kPairShot;
}

void BossHand::TurnToPlayer(float deltaTime) {
	if (!player_) { return; }

	// プレイヤーの方の角度（指先のずれを補正する）
	Vector3 dir = BossUtility::DirectionXZ(GetPos(), player_->GetPos());
	float targetRotateY = BossUtility::DirectionToRotateY(dir) + param_->shotYawOffset;

	// 近い方から回る
	float& rotateY = modelComponent_.worldTransform_.transform_.rotate.y;
	float diff = BossUtility::WrapAngle(targetRotateY - rotateY);
	float t = (std::min)(param_->shotTurnSpeed * deltaTime, 1.0f);
	rotateY += diff * t;
}

void BossHand::StartAttach(float height, float time) {
	isAttached_ = true;

	// 倒れていても起き上がる（体力と凍結ゲージも元に戻す）
	hp_ = param_->maxHp;
	freezeGauge_.Reset();
	isBrokenNotice_ = false;
	SetAttackHit(false);
	indicator_.Hide();
	// 第2フェーズの手は高く浮かせて、弾も当たらないようにする（当てる相手はボス本体だけ）
	bodyCollider_.SetActive(false);

	// 横に付く位置の上から降りてくる
	StartAppearance(height, time);
}

void BossHand::FinishAppearance() {
	if (state_ != State::kAppearance) { return; }
	// 降りきった位置に置いてから待機にする
	appearanceTimer_ = appearanceTime_;
	UpdateAppearance(0.0f);
	state_ = State::kIdle;
}

void BossHand::EndAppearance() {
	if (state_ == State::kAppearance) {
		state_ = State::kIdle;
	}
}

void BossHand::UpdateSlam(float deltaTime) {
	Vector3& pos = modelComponent_.worldTransform_.transform_.translate;

	switch (step_) {
	case AttackStep::kWindup:
	{
		float t = stepTimer_ / param_->slamWindupTime;

		// 揺れを外してから動かす
		RemoveWindupShake();

		// 途中まではプレイヤーを追いかける
		if (isStepFirstFrame_ || t < param_->slamTrackRatio) {
			actionTargetPos_ = GetPlayerGroundPos();
		}

		// プレイヤーの上で構える
		Vector3 holdPos = { actionTargetPos_.x, param_->slamHeight, actionTargetPos_.z };
		pos = BossUtility::Lerp(pos, holdPos, (std::min)(param_->slamTrackSpeed * deltaTime, 1.0f));

		// 落ちる場所を出す
		indicator_.SetCircle(actionTargetPos_, param_->slamRadius);
		indicator_.SetProgress(t);
		indicator_.Show();

		// 落ちる直前に向かって、だんだん大きく揺れる
		AddWindupShake(BossUtility::Clamp01(t));

		if (stepTimer_ >= param_->slamWindupTime) {
			ChangeStep(AttackStep::kAction);
		}
		break;
	}

	case AttackStep::kAction:
	{
		float groundY = param_->groundHeight + param_->bodyRadius;

		// 真下に落ちる
		if (!isSlamLanded_) {
			pos.x = actionTargetPos_.x;
			pos.z = actionTargetPos_.z;
			pos.y -= param_->slamFallSpeed * deltaTime;

			// 地面に着いたら当たり判定を出す
			if (pos.y <= groundY) {
				pos.y = groundY;
				isSlamLanded_ = true;
				GameEffect::Play("FistImpact", { pos.x, param_->groundHeight, pos.z });
				GameSound::Play("groundSlam");
				CameraShake::Add(param_->slamLandShake, param_->slamLandShakeTime);
				stepTimer_ = 0.0f;
				indicator_.Hide();
				SetAttackHit(true, param_->slamRadius);
			}
			break;
		}

		// 少しの間だけ当たる
		if (stepTimer_ >= param_->slamHitTime) {
			SetAttackHit(false);
			ChangeStep(AttackStep::kRecovery);
		}
		break;
	}

	case AttackStep::kRecovery:
		if (stepTimer_ >= param_->slamRecoveryTime) {
			BeginReturn();
		}
		break;

	default:
		break;
	}
}

void BossHand::UpdatePunch(float deltaTime) {
	Vector3& pos = modelComponent_.worldTransform_.transform_.translate;

	switch (step_) {
	case AttackStep::kWindup:
	{
		// 構える位置と向きを最初に決める（手の側から真横に構える）
		if (isStepFirstFrame_) {
			Vector3 playerPos = GetPlayerGroundPos();
			actionStartPos_ = { playerPos.x + sideSign_ * param_->punchStartDistance, param_->groundHeight + param_->punchHeight, playerPos.z };
			// ステージの外なら内側に押し戻す
			ClampToArena(actionStartPos_);
			actionDir_ = BossUtility::DirectionXZ(actionStartPos_, playerPos, { -sideSign_, 0.0f, 0.0f });
			actionLength_ = param_->punchLength;
		}

		float t = stepTimer_ / param_->punchWindupTime;

		// 構える位置へ移動
		pos = BossUtility::Lerp(pos, actionStartPos_, BossUtility::EaseOutCubic(t));
		modelComponent_.worldTransform_.transform_.rotate.y = BossUtility::DirectionToRotateY(actionDir_);

		// 突っ込む範囲を出す
		Vector3 groundStart = { actionStartPos_.x, param_->groundHeight, actionStartPos_.z };
		indicator_.SetRect(groundStart, actionDir_, actionLength_, param_->attackRadius * 2.0f);
		indicator_.SetProgress(t);
		indicator_.Show();

		if (stepTimer_ >= param_->punchWindupTime) {
			pos = actionStartPos_;
			indicator_.Hide();
			SetAttackHit(true, param_->attackRadius);
			ChangeStep(AttackStep::kAction);
			GameSound::Play("rushAttack");
		}
		break;
	}

	case AttackStep::kAction:
	{
		// 一直線に突っ込む
		float move = param_->punchSpeed * deltaTime;
		pos += actionDir_ * move;
		actionMoved_ += move;

		// ステージの端に着いたらそこで止まる
		bool isHitWall = !IsInArena(pos);
		ClampToArena(pos);

		if (actionMoved_ >= actionLength_ || isHitWall) {
			SetAttackHit(false);
			ChangeStep(AttackStep::kRecovery);
		}
		break;
	}

	case AttackStep::kRecovery:
		if (stepTimer_ >= param_->punchRecoveryTime) {
			BeginReturn();
		}
		break;

	default:
		break;
	}
}

void BossHand::UpdateShotHoming(float deltaTime) {
	switch (step_) {
	case AttackStep::kWindup:
		// 少し溜める
		if (stepTimer_ >= param_->homingShotWindupTime) {
			ChangeStep(AttackStep::kAction);
		}
		break;

	case AttackStep::kAction:
		// 時間差で撃つ
		shotTimer_ -= deltaTime;
		if (shotTimer_ <= 0.0f) {
			Vector3 muzzle = GetMuzzlePos();
			Vector3 dir = BossUtility::DirectionXZ(muzzle, GetPlayerGroundPos());
			FireBullet(muzzle, dir, param_->homingShotSpeed, 0.0f, false, param_->homingShotTurnSpeed, param_->homingShotTime);

			shotIndex_++;
			shotTimer_ = param_->homingShotInterval;
		}

		// 全部撃ったら硬直
		if (shotIndex_ >= param_->homingShotCount) {
			ChangeStep(AttackStep::kRecovery);
		}
		break;

	case AttackStep::kRecovery:
		if (stepTimer_ >= param_->homingShotRecoveryTime) {
			BeginReturn();
		}
		break;

	default:
		break;
	}
}

void BossHand::UpdateShot(float deltaTime) {
	switch (step_) {
	case AttackStep::kWindup:
		if (stepTimer_ >= param_->shotWindupTime) {
			ChangeStep(AttackStep::kAction);
		}
		break;

	case AttackStep::kAction:
	{
		int32_t count = (std::max)(param_->shotCount, 1);

		// ポポポポポンと時間差で並べる
		shotTimer_ -= deltaTime;
		if (shotIndex_ < count && shotTimer_ <= 0.0f) {
			// プレイヤーの方を中心に扇状に並べる（中心は指先）
			Vector3 muzzle = GetMuzzlePos();
			Vector3 toPlayer = BossUtility::DirectionXZ(muzzle, GetPlayerGroundPos());
			float baseAngle = std::atan2(toPlayer.x, toPlayer.z);
			float ratio = (count == 1) ? 0.5f : static_cast<float>(shotIndex_) / static_cast<float>(count - 1);
			float angle = baseAngle + (ratio - 0.5f) * param_->shotSpreadAngle;
			Vector3 offset = { std::sin(angle) * param_->shotSpawnDistance, 0.0f, std::cos(angle) * param_->shotSpawnDistance };

			// 最後の弾が出てから同時に発射されるように待ち時間をずらす
			float waitTime = static_cast<float>(count - 1 - shotIndex_) * param_->shotSpawnInterval + param_->shotReleaseDelay;
			FireBullet(muzzle + offset, toPlayer, param_->shotSpeed, waitTime, true, 0.0f, 0.0f);

			shotIndex_++;
			shotTimer_ = param_->shotSpawnInterval;
		}

		// 全部出して発射されたら硬直
		if (shotIndex_ >= count && shotTimer_ <= -param_->shotReleaseDelay) {
			ChangeStep(AttackStep::kRecovery);
		}
		break;
	}

	case AttackStep::kRecovery:
		if (stepTimer_ >= param_->shotRecoveryTime) {
			BeginReturn();
		}
		break;

	default:
		break;
	}
}

void BossHand::UpdatePincer(float deltaTime) {
	Vector3& pos = modelComponent_.worldTransform_.transform_.translate;

	switch (step_) {
	case AttackStep::kWindup:
	{
		// プレイヤーの横で構える
		if (isStepFirstFrame_) {
			// 挟む真ん中（両手とも同じ計算なので、同じ位置になる）
			actionTargetPos_ = GetPlayerGroundPos();
			ClampPincerCenter(actionTargetPos_);
			actionStartPos_ = { actionTargetPos_.x + sideSign_ * param_->pincerDistance, param_->groundHeight + param_->pincerHeight, actionTargetPos_.z };
			actionDir_ = { -sideSign_, 0.0f, 0.0f };
			actionLength_ = param_->pincerDistance;
		}

		float t = stepTimer_ / param_->pincerWindupTime;

		// 構える位置へ移動
		pos = BossUtility::Lerp(pos, actionStartPos_, BossUtility::EaseOutCubic(t));
		modelComponent_.worldTransform_.transform_.rotate.y = BossUtility::DirectionToRotateY(actionDir_);

		// 挟む範囲を出す（真ん中まで）
		Vector3 groundStart = { actionStartPos_.x, param_->groundHeight, actionStartPos_.z };
		indicator_.SetRect(groundStart, actionDir_, actionLength_, param_->attackRadius * 2.0f);
		indicator_.SetProgress(t);
		indicator_.Show();

		if (stepTimer_ >= param_->pincerWindupTime) {
			pos = actionStartPos_;
			indicator_.Hide();
			SetAttackHit(true, param_->attackRadius);
			ChangeStep(AttackStep::kAction);
		}
		break;
	}

	case AttackStep::kAction:
	{
		// 真ん中へ突っ込む（時間で動かすので、両手が同時にぶつかる）
		Vector3 contactPos = { actionTargetPos_.x + sideSign_ * param_->pincerContactGap, actionStartPos_.y, actionTargetPos_.z };
		float t = BossUtility::Clamp01(stepTimer_ / param_->pincerActionTime);
		pos = BossUtility::Lerp(actionStartPos_, contactPos, t);

		if (stepTimer_ >= param_->pincerActionTime) {
			pos = contactPos;
			SetAttackHit(false);
			// 両手が同時にぶつかるので、音は左手の時だけ鳴らす
			if (side_ == HandSide::kLeft) {
				GameSound::Play("pincerClap");
			}
			ChangeStep(AttackStep::kRecovery);
		}
		break;
	}

	case AttackStep::kRecovery:
		if (stepTimer_ >= param_->pincerRecoveryTime) {
			BeginReturn();
		}
		break;

	default:
		break;
	}
}

void BossHand::UpdatePillarDrop([[maybe_unused]] float deltaTime) {
	Vector3& pos = modelComponent_.worldTransform_.transform_.translate;

	switch (step_) {
	case AttackStep::kWindup:
	{
		// 今の位置から上に掲げる
		if (isStepFirstFrame_) {
			actionStartPos_ = pos;
			actionTargetPos_ = { pos.x, pos.y + param_->pillarRaiseHeight, pos.z };
		}

		float t = BossUtility::Clamp01(stepTimer_ / param_->pillarWindupTime);
		pos = BossUtility::Lerp(actionStartPos_, actionTargetPos_, BossUtility::EaseOutCubic(t));

		// 柱を落とすのはHandControllerがまとめて行う
		if (stepTimer_ >= param_->pillarWindupTime) {
			ChangeStep(AttackStep::kAction);
		}
		break;
	}

	case AttackStep::kAction:
	{
		// 勢いよく振り下ろす
		float t = BossUtility::Clamp01(stepTimer_ / param_->pillarSwingTime);
		pos = BossUtility::Lerp(actionTargetPos_, actionStartPos_, BossUtility::EaseInCubic(t));

		if (stepTimer_ >= param_->pillarSwingTime) {
			ChangeStep(AttackStep::kRecovery);
		}
		break;
	}

	case AttackStep::kRecovery:
		if (stepTimer_ >= param_->pillarRecoveryTime) {
			BeginReturn();
		}
		break;

	default:
		break;
	}
}

void BossHand::UpdatePairShot(float deltaTime) {
	switch (step_) {
	case AttackStep::kWindup:
		if (stepTimer_ >= param_->pairShotWindupTime) {
			ChangeStep(AttackStep::kAction);
		}
		break;

	case AttackStep::kAction:
		// 撃つ瞬間のプレイヤーを狙う（追尾しない）
		shotTimer_ -= deltaTime;
		if (shotTimer_ <= 0.0f) {
			Vector3 muzzle = GetMuzzlePos();
			Vector3 dir = BossUtility::DirectionXZ(muzzle, GetPlayerGroundPos());
			FireBullet(muzzle, dir, param_->pairShotSpeed, 0.0f, false, 0.0f, 0.0f);

			shotIndex_++;
			shotTimer_ = param_->pairShotInterval;
		}

		if (shotIndex_ >= param_->pairShotCount) {
			ChangeStep(AttackStep::kRecovery);
		}
		break;

	case AttackStep::kRecovery:
		if (stepTimer_ >= param_->pairShotRecoveryTime) {
			BeginReturn();
		}
		break;

	default:
		break;
	}
}

void BossHand::UpdateReturn(float deltaTime) {
	(void)deltaTime;
	Vector3& pos = modelComponent_.worldTransform_.transform_.translate;

	// 待機位置へ戻る
	float t = (param_->returnTime > 0.0f) ? stepTimer_ / param_->returnTime : 1.0f;
	pos = BossUtility::Lerp(returnStartPos_, homePos_, BossUtility::EaseOutCubic(t));

	// 戻ったら待機
	if (t >= 1.0f) {
		state_ = State::kIdle;
	}
}

void BossHand::ChangeStep(AttackStep step) {
	// 構えている間の揺れは、段階が変わったら外す
	RemoveWindupShake();
	step_ = step;
	stepTimer_ = 0.0f;
	isStepFirstFrame_ = true;
}

void BossHand::BeginReturn() {
	// 戻る間は待機の形に戻す
	PlayAnimation("Idle", true);
	returnStartPos_ = GetPos();
	indicator_.Hide();
	SetAttackHit(false);
	ChangeStep(AttackStep::kReturn);
}

void BossHand::EnterFreeze() {
	// 攻撃中でもその場で止める
	state_ = State::kFreeze;
	freezeTimer_ = param_->freezeDuration;
	LogManager::GetInstance().Log("Freeze", (side_ == HandSide::kLeft) ? "LeftHand" : "RightHand");
	GameSound::Play("bossFreeze");
	SetAttackHit(false);
	indicator_.Hide();

	// 固まるアニメーション
	PlayAnimation("Freeze", false, true);

	// 砕ける氷を元の形に戻して手に重ねる
	if (frozenIce_) {
		frozenIce_->ResetToIntact();
		frozenIce_->worldTransform_.transform_ = modelComponent_.worldTransform_.transform_;
		isFrozenIceVisible_ = true;
		isFrozenIceBroken_ = false;
		isFrozenIceLeaving_ = false;
		// 前に沈めた分を戻す
		frozenIce_->SetGroundHeight(param_->groundHeight);
	}
}

void BossHand::Thaw() {
	// 砕かれずに解けた時は、氷をその場で溶かして消す（砕けた時は破片が消えるまで残す）
	if (frozenIce_ && isFrozenIceVisible_ && !isFrozenIceBroken_) {
		isFrozenIceLeaving_ = true;
		frozenIceTimer_ = param_->thawFadeTime;
		frozenIceFadeTime_ = param_->thawFadeTime;
		frozenIceLeaveTransform_ = frozenIce_->worldTransform_.transform_;
	}

	// 自然に解けたらゲージは空に戻る
	freezeGauge_.Reset();
	// 氷が溶けきるまではその場で止まる
	state_ = State::kRecover;
	recoverTimer_ = param_->thawFadeTime;
}

void BossHand::UpdateRecover(float deltaTime) {
	// 時間が来たら待機位置へ戻ってまた動き出す
	recoverTimer_ -= deltaTime;
	if (recoverTimer_ > 0.0f) { return; }

	state_ = State::kAttack;
	BeginReturn();
}

void BossHand::TakeDamage(float damage) {
	// 気絶したらもう減らない
	if (state_ == State::kStun) { return; }

	hp_ = (std::max)(hp_ - damage, 0.0f);

	// 0になったら気絶
	if (hp_ <= 0.0f) {
		EnterStun();
	}
}

void BossHand::ShatterIce() {
	// 氷を砕く（プレイヤー側から当たったことにする）
	if (frozenIce_ && isFrozenIceVisible_ && !isFrozenIceBroken_) {
		Vector3 dir = player_ ? BossUtility::DirectionXZ(player_->GetPos(), GetPos()) : Vector3{ 0.0f,0.0f,1.0f };
		Vector3 hitPos = GetPos() - dir * param_->bodyRadius;
		frozenIce_->ApplyDamage(hitPos, dir, param_->shatterDamage, param_->shatterRadius);
		GameEffect::Play("IceBreak", GetPos());
		isFrozenIceBroken_ = true;
		// しばらく散らばってから溶けて消える
		isFrozenIceLeaving_ = true;
		frozenIceTimer_ = param_->shatterShowTime;
		frozenIceFadeTime_ = param_->shatterFadeTime;
		frozenIceLeaveTransform_ = frozenIce_->worldTransform_.transform_;
	}
}

void BossHand::ClearForMovie() {
	// 凍結の氷と段階の氷を消す
	isFrozenIceVisible_ = false;
	isFrozenIceLeaving_ = false;
	ice1Visibility_ = 0.0f;
	ice2Visibility_ = 0.0f;
	// 予告と攻撃の当たり判定も消す
	indicator_.Hide();
	SetAttackHit(false);
}

void BossHand::EnterStun() {
	// 凍ったまま倒された時は、その場に氷が残らないように砕く
	if (state_ == State::kFreeze) {
		ShatterIce();
	}

	// その場で気絶（もう起きない）
	state_ = State::kStun;
	LogManager::GetInstance().Log("Stun", (side_ == HandSide::kLeft) ? "LeftHand" : "RightHand");
	PlayAnimation("Stun", false, true);
	freezeGauge_.Reset();
	bodyCollider_.SetActive(false);
	SetAttackHit(false);
	indicator_.Hide();
}

bool BossHand::IsInArena(const Vector3& pos) const {
	float limit = (std::max)(arenaRadius_ - param_->arenaMargin, 0.0f);
	return BossUtility::DistanceXZ(pos, arenaCenter_) <= limit;
}

void BossHand::ClampPincerCenter(Vector3& center) const {
	// 真ん中から構える位置までの分だけ、動ける範囲を狭くする
	float limit = (std::max)(arenaRadius_ - param_->arenaMargin - param_->pincerDistance, 0.0f);

	Vector3 diff = { center.x - arenaCenter_.x, 0.0f, center.z - arenaCenter_.z };
	float distance = BossUtility::LengthXZ(diff);
	if (distance > limit && distance > 0.0f) {
		float scale = limit / distance;
		center.x = arenaCenter_.x + diff.x * scale;
		center.z = arenaCenter_.z + diff.z * scale;
	}
}

void BossHand::ClampToArena(Vector3& pos) const {
	float limit = (std::max)(arenaRadius_ - param_->arenaMargin, 0.0f);

	// 中心からの距離が半径を超えていたら、円の上まで戻す
	Vector3 diff = { pos.x - arenaCenter_.x, 0.0f, pos.z - arenaCenter_.z };
	float distance = BossUtility::LengthXZ(diff);
	if (distance > limit && distance > 0.0f) {
		float scale = limit / distance;
		pos.x = arenaCenter_.x + diff.x * scale;
		pos.z = arenaCenter_.z + diff.z * scale;
	}
}

void BossHand::SetAttackHit(bool isActive, float radius) {
	attackCollider_.SetActive(isActive);
	if (isActive) {
		attackCollider_.SetRadius(radius);
	}
}

Vector3 BossHand::GetMuzzlePos() const {
	// 手の大きさを掛ける（左右の手で横は反対にする）
	float scale = param_->scale;
	float localX = param_->muzzleOffset.x * sideSign_ * scale;
	float localY = param_->muzzleOffset.y * scale;
	float localZ = param_->muzzleOffset.z * scale;

	// 手の向き（y軸回転）に合わせて回す
	float rotateY = modelComponent_.worldTransform_.transform_.rotate.y;
	float sinY = std::sin(rotateY);
	float cosY = std::cos(rotateY);
	const Vector3& pos = GetPos();
	return {
		pos.x + localX * cosY + localZ * sinY,
		pos.y + localY,
		pos.z - localX * sinY + localZ * cosY
	};
}

void BossHand::FireBullet(const Vector3& position, const Vector3& direction, float speed, float waitTime, bool isAimOnRelease, float homingTurnSpeed, float homingTime) {
	EnemyBullet::Desc desc;
	desc.position = position;
	desc.direction = direction;
	desc.speed = speed;
	desc.lifeTime = param_->bulletLifeTime;
	desc.scale = param_->bulletScale;
	desc.waitTime = waitTime;
	desc.isAimOnRelease = isAimOnRelease;
	desc.homingTurnSpeed = homingTurnSpeed;
	desc.homingTime = homingTime;
	desc.groundHeight = param_->groundHeight;
	desc.wallCenter = arenaCenter_;
	desc.wallRadius = arenaRadius_;

	gameObjectManager_->AddObject<EnemyBullet>(models_.bullet, player_, desc);
	GameSound::Play("handShot");

	// 撃った反動
	PlayAnimation("ShotRecoil", false, true);
}

Vector3 BossHand::GetPlayerGroundPos() const {
	if (!player_) { return { 0.0f, param_->groundHeight, 0.0f }; }

	Vector3 pos = player_->GetPos();
	pos.y = param_->groundHeight;
	return pos;
}

void BossHand::OnCollision(const GameEngine::CollisionResult& result) {
	// プレイヤーの弾以外は無視
	if (result.userData.typeID != static_cast<uint32_t>(CollisionTypeID::kPlayerBullet)) {
		return;
	}

	// 第2フェーズでボスの横に付いている時は、弾を受け止めるだけ（ダメージも凍結もしない）
	if (isAttached_) {
		return;
	}

	// 弾のダメージ（凍結中も入る）
	TakeDamage(param_->bulletDamage);

	// 凍結中と気絶中はゲージが溜まらない
	if (state_ != State::kIdle && state_ != State::kAttack) {
		return;
	}

	// ゲージを溜めて、満タンなら凍る
	freezeGauge_.AddHit();
	if (freezeGauge_.IsFull()) {
		EnterFreeze();
	}
}

void BossHand::UpdateColor() {
	// 本番のモデルでは色を変えない（氷で状態を表す）
	if (!param_->isTintColor) { return; }

	Vector4 color = param_->normalColor;

	if (state_ == State::kStun) {
		color = param_->stunColor;
	} else if (state_ == State::kFreeze) {
		color = param_->freezeColor;
	} else {
		// 凍結の段階でだんだん凍った色に近づける（3段階、後で氷モデルに置き換える）
		float t = static_cast<float>(freezeGauge_.GetStage()) / 3.0f;
		color = BossUtility::Lerp(param_->normalColor, param_->freezeColor, t);
	}

	modelComponent_.materialData_->color = color;
}

void BossHand::PlayAnimation(const std::string& name, bool isLoop, bool isRestart) {
	if (!animations_ || !animator_) { return; }

	// 同じアニメーションを再生中なら何もしない
	if (!isRestart && currentAnimation_ == name) { return; }

	auto it = animations_->find(name);
	if (it == animations_->end()) { return; }
	currentAnimation_ = name;
	currentAnimationData_ = &it->second;
	isAnimationLoop_ = isLoop;

	// 切り替えたら最初から（Animatorは時間を戻さないので自分で管理する）
	animationTime_ = 0.0f;

	// 手と氷を同じアニメーションにそろえる
	for (Animator* animator : { animator_.get(), ice1Animator_.get(), ice2Animator_.get() }) {
		if (!animator) { continue; }
		animator->SetAnimationData(&it->second);
		animator->SetIsLoop(isLoop);
	}
}

void BossHand::UpdateAnimation() {
	if (!currentAnimationData_) { return; }

	// 再生時間を進める（ゲームの時間なので、スローの時はアニメーションも遅くなる）
	float duration = currentAnimationData_->duration;
	animationTime_ += FpsCounter::GetGameDeltaTime();
	if (duration > 0.0f) {
		if (isAnimationLoop_) {
			animationTime_ = std::fmod(animationTime_, duration);
		} else {
			animationTime_ = (std::min)(animationTime_, duration);
		}
	}

	// 見えていない氷も、手とずれないように同じ時間を渡す
	for (Animator* animator : { animator_.get(), ice1Animator_.get(), ice2Animator_.get() }) {
		if (animator) {
			animator->ComputeUpdate(animationTime_);
		}
	}
}

void BossHand::UpdateIce(float deltaTime) {
	const Transform& handTransform = modelComponent_.worldTransform_.transform_;

	// -- 段階1・2の氷：段階に合わせてじわっと出たり消えたりする --
	bool canShowStageIce = (state_ == State::kIdle || state_ == State::kAttack);
	int stage = freezeGauge_.GetStage();
	float ice1Target = (canShowStageIce && stage == 1) ? 1.0f : 0.0f;
	float ice2Target = (canShowStageIce && stage >= 2) ? 1.0f : 0.0f;
	float step = (param_->stageIceFadeTime > 0.0f) ? deltaTime / param_->stageIceFadeTime : 1.0f;
	auto approach = [step](float value, float target) {
		return (value < target) ? (std::min)(value + step, target) : (std::max)(value - step, target);
	};
	ice1Visibility_ = approach(ice1Visibility_, ice1Target);
	ice2Visibility_ = approach(ice2Visibility_, ice2Target);

	// 手と同じ位置・回転で、見え具合に合わせて大きさを変える（0から出てきて、0へ縮んで消える）
	if (ice1Component_) {
		ice1Component_->worldTransform_.transform_ = handTransform;
		ice1Component_->worldTransform_.transform_.scale = handTransform.scale * BossUtility::EaseOutCubic(ice1Visibility_);
		ice1Component_->Update();
	}
	if (ice2Component_) {
		ice2Component_->worldTransform_.transform_ = handTransform;
		ice2Component_->worldTransform_.transform_.scale = handTransform.scale * BossUtility::EaseOutCubic(ice2Visibility_);
		ice2Component_->Update();
	}

	// -- 凍結時の氷 --
	if (frozenIce_ && isFrozenIceVisible_) {
		// 凍っている間だけ手にくっつける（砕けた後・解けた後はその場に残る）
		if (state_ == State::kFreeze && !isFrozenIceBroken_) {
			frozenIce_->worldTransform_.transform_ = handTransform;
		}

		// 消える途中なら、最後の少しの時間で消していく
		if (isFrozenIceLeaving_) {
			frozenIceTimer_ -= deltaTime;
			float visibility = (frozenIceFadeTime_ > 0.0f) ? (std::clamp)(frozenIceTimer_ / frozenIceFadeTime_, 0.0f, 1.0f) : 0.0f;
			// ゆっくり始めて最後に速く消える
			float t = BossUtility::EaseInCubic(1.0f - visibility);
			Transform& iceTransform = frozenIce_->worldTransform_.transform_;
			if (isFrozenIceBroken_) {
				// 砕けた破片は地面に沈んでいく（破片が地面で止まらないように、地面も一緒に下げる）
				float sink = param_->shatterSinkDepth * t;
				iceTransform.translate.y = frozenIceLeaveTransform_.translate.y - sink;
				frozenIce_->SetGroundHeight(param_->groundHeight - sink);
			} else {
				// 砕かれずに解けた氷はその場で縮む
				iceTransform.scale = frozenIceLeaveTransform_.scale * (1.0f - t);
			}
			if (frozenIceTimer_ <= 0.0f) {
				isFrozenIceVisible_ = false;
				isFrozenIceLeaving_ = false;
			}
		}
		frozenIce_->Update();
	}
}

void BossHand::DrawIce() {
	// 段階1・2の氷は、少しでも見えている間だけ描画
	if (ice1Visibility_ > 0.0f && ice1Component_) {
		ice1Component_->DrawRaytracing(renderQueue_);
	}
	if (ice2Visibility_ > 0.0f && ice2Component_) {
		ice2Component_->DrawRaytracing(renderQueue_);
	}

	// 凍結時の氷
	if (frozenIce_ && isFrozenIceVisible_) {
		frozenIce_->Draw();
	}
}

void BossHand::SetupIceComponent(GameEngine::ModelComponent& component, GameEngine::IceMaterial& material) {
	// 氷のマテリアルでレイトレ描画する
	component.SetBufferMaterial(0, material.GetMaterialSrvIndex());
	component.SetHitGroup(1);
	component.SetInstanceMask(static_cast<uint32_t>(RayInstanceMask::kRayMaskIce));
}

