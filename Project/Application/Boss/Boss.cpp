#include "pch.h"
#include "Boss.h"
#include "FPSCounter.h"
#include "ImguiManager.h"
#include "Application/CollisionConfig.h"
#include "Application/Player/Player.h"
#include "LogManager.h"
#include "Application/Bullet/EnemyBullet.h"
#include "Application/Boss/Attack/Explosion.h"
#include "Application/Boss/Attack/ShockWave.h"
#include "Application/Boss/BossUtility.h"
#include "Application/Common/GamePause.h"
#include "Application/Effect/GameEffect.h"
#include "Application/Effect/GameSound.h"
#include "Application/Boss/Pillar/PillarManager.h"
#include "Application/Camera/CameraShake.h"
#include "ParticleBehavior.h"
#include "Application/Common/MovieCleanup.h"

#include <cmath>
#include <algorithm>

using namespace GameEngine;

Boss::Boss(const BossModels& models, GameEngine::GameObjectManager* gameObjectManager, const Player* player) :
	modelComponent_(models.body), indicator_(models.rangeCircle, models.rangeRect), randomEngine_(std::random_device{}()) {

	gameObjectManager_ = gameObjectManager;
	player_ = player;
	models_ = models;

	// 初期値（エディタに保存された値があればそっちが使われる）
	appearanceTime_ = 2.0f;
	moveTime_ = 0.8f;
	freezeDuration_ = 4.0f;
	breakFreezeTime_ = 1.5f;
	// 登場はかなり上から降りてくる
	transform_ = { {scale_,scale_,scale_},{0.0f,0.0f,0.0f},{basePos_.x, 30.0f, basePos_.z} };

	// 調整用の値を登録
	RegisterParam();

	// HPを満タンにする
	hp_ = maxHp_;

	// 凍結ゲージ
	freezeGauge_.SetParam(&freezeParam_);

	// 大きさ・回転・位置
	modelComponent_.worldTransform_.Initialize(transform_);

	// 待機のアニメーション（輪が回り続ける）
	if (models.bossAnimations && models.bossAnimations->count("Idle")) {
		animator_ = std::make_unique<Animator>();
		animator_->Initialize(models.body, &models.bossAnimations->at("Idle"));
		animator_->SetIsLoop(true);
		// 描画の時にこのAnimatorの変形結果を使う
		modelComponent_.SetAnimator(animator_.get());
	}

	// 体の当たり判定（第1フェーズは攻撃が当たらないので切っておく）
	bodyCollider_.SetRadius(bodyRadius_);
	bodyCollider_.SetCollisionAttribute(kCollisionAttributeEnemy);
	bodyCollider_.SetCollisionMask(kCollisionAttributePlayer);
	UserData bodyData;
	bodyData.typeID = static_cast<uint32_t>(CollisionTypeID::kBoss);
	bodyData.object = this;
	bodyCollider_.SetUserData(bodyData);
	bodyCollider_.SetOnCollisionEnterCallback([this](const CollisionResult& result) {
		OnCollision(result);
	});
	bodyCollider_.SetActive(false);

	// 攻撃の当たり判定
	attackCollider_.SetCollisionAttribute(kCollisionAttributeEnemyAttack);
	attackCollider_.SetCollisionMask(kCollisionAttributePlayer);
	UserData attackData;
	attackData.typeID = static_cast<uint32_t>(CollisionTypeID::kBossAttack);
	attackData.object = this;
	attackCollider_.SetUserData(attackData);
	attackCollider_.SetActive(false);

	// 手を生成
	handController_ = std::make_unique<HandController>(models, gameObjectManager, player);

	// -- 凍結の氷 --
	// 段階1・2はボスのコアに張り付く氷（コアは骨で動かないのでアニメーションなし）
	if (models.bossIce1) {
		ice1Component_ = std::make_unique<ModelComponent>(models.bossIce1);
		ice1Component_->SetBufferMaterial(0, ice1Material_.GetMaterialSrvIndex());
		ice1Component_->SetHitGroup(1);
		ice1Component_->SetInstanceMask(static_cast<uint32_t>(RayInstanceMask::kRayMaskIce));
	}
	if (models.bossIce2) {
		ice2Component_ = std::make_unique<ModelComponent>(models.bossIce2);
		ice2Component_->SetBufferMaterial(0, ice2Material_.GetMaterialSrvIndex());
		ice2Component_->SetHitGroup(1);
		ice2Component_->SetInstanceMask(static_cast<uint32_t>(RayInstanceMask::kRayMaskIce));
	}
	// 凍結時の砕ける氷（当たり判定は使わないので切っておく）
	if (models.bossFrozenIce) {
		frozenIce_ = std::make_unique<DestructibleObject>("BossFrozenIce", models.bossFrozenIce, static_cast<uint32_t>(CollisionTypeID::kBoss), kCollisionAttributeEnemy);
		frozenIce_->SetIsColliderActive(false);
		frozenIce_->SetGroundHeight(groundHeight_);
	}

	// 登場から始める
	ChangeState(State::kAppearance);
}

void Boss::Initialize() {

}

void Boss::Update() {
	debugParame_.ApplyIfDirty();

	// 暗転から明るくするのと、ムービーのスキップ（どの状態でも進める。一時停止中は止める）
	if (!GamePause::IsPaused()) {
		UpdateFadeIn(FpsCounter::GetDeltaTime());
		UpdateSkip(FpsCounter::GetDeltaTime());
	}

	switch (state_) {
	case State::kAppearance:
		Appearance();
		break;
	case State::kIdle:
		Idle();
		break;
	case State::kAttack:
		Attack();
		break;
	case State::kMove:
		Move();
		break;
	case State::kFreeze:
		Freeze();
		break;
	case State::kSecondPhaseMovie:
		SecondPhaseMovie();
		break;
	case State::kDestroy:
		DestroyUpdate();
		break;
	default:
		break;
	}

	// 手にもステージの範囲を教える
	handController_->SetArena(arenaCenter_, arenaRadius_);

	// 第1フェーズは手に任せる
	if (phase_ == Phase::kFirst) {
		bool canAttack = (state_ == State::kIdle);
		handController_->Update(GetPos(), canAttack);

		// 両手とも気絶したら第2フェーズへ
		// 突進で砕いて倒した時も、そのままスローにして暗転させる
		if (state_ == State::kIdle && handController_->IsAllStun()) {
			ChangeState(State::kSecondPhaseMovie);
		}
	} else {
		// 第2フェーズは手がボスの横に付く（向きに合わせる）
		handController_->Update(GetPos(), false, modelComponent_.worldTransform_.transform_.rotate.y);

		// 凍結ゲージは凍結中以外で減る
		if (state_ != State::kFreeze && state_ != State::kDestroy) {
			freezeGauge_.Update(FpsCounter::GetGameDeltaTime());
		}
	}

	// どの状態でもステージの外には出ない
	if (state_ != State::kAppearance) {
		ClampToArena(modelComponent_.worldTransform_.transform_.translate);
	}

	// 第2フェーズはずっと同じ高さにいる（エディタで変えてもすぐ反映される）
	if (phase_ == Phase::kSecond && state_ != State::kDestroy) {
		// 凍っている間は止める（時間を進めないので、解けたら続きから揺れる）
		if (state_ != State::kFreeze) {
			bobTimer_ += FpsCounter::GetGameDeltaTime();
		}
		float bob = std::sin(bobTimer_ * bobSpeed_) * bobAmplitude_;
		modelComponent_.worldTransform_.transform_.translate.y = groundHeight_ + landHeight_ + bob + attackOffsetY_;
	}

	// 当たり判定を体に合わせる
	bodyCollider_.SetRadius(bodyRadius_);
	bodyCollider_.SetWorldPosition(GetPos());

	// 大きさ（死亡演出中は縮むので触らない）
	if (state_ != State::kDestroy) {
		modelComponent_.worldTransform_.transform_.scale = { scale_,scale_,scale_ };
	}
	indicator_.groundHeight_ = groundHeight_;

	// 色を更新
	UpdateColor();

	// アニメーションを進める（凍っている間は止めて、輪も止める）
	if (animator_ && !GamePause::IsPaused()) {
		if (isHitAnimation_) {
			// やられは最後まで再生して、最後の形で止める
			hitAnimationTime_ = (std::min)(hitAnimationTime_ + FpsCounter::GetGameDeltaTime(), animator_->GetMaxTime());
			animator_->ComputeUpdate(hitAnimationTime_);
		} else if (state_ != State::kFreeze) {
			animator_->ComputeUpdate();
		}
	}

	// デバッグ表示
	DrawDebugGui();

	// 更新処理
	modelComponent_.Update();
	indicator_.Update();

	// 凍結の氷
	UpdateIce(FpsCounter::GetGameDeltaTime());

	// 凍っている間は冷気
	GameEffect::UpdateLoop(frostEffect_, "FrostMistLarge", state_ == State::kFreeze, GetPos());
}

void Boss::Draw() {
	// 死んだら描画しない
	if (isDead_) { return; }

	// 第1フェーズの本体は見せない
	if (IsBodyVisible()) {
		modelComponent_.DrawRaytracing(renderQueue_);
	}
	DrawIce();
	indicator_.Draw(renderQueue_);
}

void Boss::BreakFreeze() {
	// 凍結中じゃないと砕けない。2回は砕けない
	if (state_ != State::kFreeze || isBreakFreeze_) { return; }

	isBreakFreeze_ = true;

	// 氷を砕く（プレイヤー側から当たったことにする）
	ShatterIce();

	// やられのアニメーション
	if (animator_ && models_.bossAnimations && models_.bossAnimations->count("Hit")) {
		animator_->SetAnimationData(&models_.bossAnimations->at("Hit"));
		animator_->SetIsLoop(false);
		isHitAnimation_ = true;
		hitAnimationTime_ = 0.0f;
	}

	// 氷が砕けたら、残っている柱も全部砕ける
	if (pillarManager_) {
		pillarManager_->BreakAll();
	}

	// 大ダメージ
	hp_ -= breakFreezeDamage_ * rushBonusRate_;
	rushBonusRate_ = 1.0f;
	LogManager::GetInstance().Log("BreakFreeze : HP " + std::to_string(static_cast<int>((std::max)(hp_, 0.0f))) + " / " + std::to_string(static_cast<int>(maxHp_)), "Boss");

	// 演出時間の間はスタン
	freezeTimer_ = breakFreezeTime_;

	// 倒しきったら死亡
	if (hp_ <= 0.0f) {
		hp_ = 0.0f;
		ChangeState(State::kDestroy);
	}
}

void Boss::ShatterIce() {
	// 氷を砕く（プレイヤー側から当たったことにする）
	if (frozenIce_ && isFrozenIceVisible_ && !isFrozenIceBroken_) {
		Vector3 dir = player_ ? BossUtility::DirectionXZ(player_->GetPos(), GetPos()) : Vector3{ 0.0f,0.0f,1.0f };
		Vector3 hitPos = GetPos() - dir * bodyRadius_;
		frozenIce_->ApplyDamage(hitPos, dir, shatterDamage_, shatterRadius_);
		GameEffect::Play("BossIceBreak", GetPos());
		GameSound::Play("bossIceBreak");
		GameSound::Play("bossIceBreak_Ring");
		isFrozenIceBroken_ = true;
		// しばらく散らばってから溶けて消える
		isFrozenIceLeaving_ = true;
		frozenIceTimer_ = shatterShowTime_;
		frozenIceFadeTime_ = shatterFadeTime_;
		frozenIceLeaveTransform_ = frozenIce_->worldTransform_.transform_;
	}
}

void Boss::GetRushTargets(std::vector<IRushTarget*>& targets) {
	// 両手
	targets.push_back(handController_->GetHand(HandSide::kLeft));
	targets.push_back(handController_->GetHand(HandSide::kRight));
	// 本体
	targets.push_back(this);
}

void Boss::Attack() {
	float deltaTime = FpsCounter::GetGameDeltaTime();
	attackStepTimer_ += deltaTime;

	// 段階が変わったかを見るために覚えておく
	AttackStep prevStep = attackStep_;

	switch (attackType_) {
	case BossAttackType::kSlash:
		UpdateSlash();
		break;
	case BossAttackType::kMultipleStrikes:
		UpdateMultipleStrikes();
		break;
	case BossAttackType::kShot:
		UpdateShot();
		break;
	case BossAttackType::kShockWave:
		UpdateShockWave();
		break;
	case BossAttackType::kThreeExplosion:
		UpdateThreeExplosion();
		break;
	case BossAttackType::kMine:
		UpdateMine();
		break;
	case BossAttackType::kPillarRain:
		UpdatePillarRain();
		break;
	case BossAttackType::kPillarThrow:
		UpdatePillarThrow();
		break;
	default:
		EndAttack(1.0f);
		break;
	}

	// 段階が変わってなければ、もう最初のフレームではない
	if (attackStep_ == prevStep) {
		isAttackStepFirstFrame_ = false;
	}
}

void Boss::Move() {
	stateTimer_ += FpsCounter::GetGameDeltaTime();
	Vector3& pos = modelComponent_.worldTransform_.transform_.translate;

	// 目標へ移動
	float t = (moveTime_ > 0.0f) ? stateTimer_ / moveTime_ : 1.0f;
	pos = BossUtility::Lerp(moveStartPos_, moveTargetPos_, BossUtility::EaseOutCubic(t));
	LookAtPlayer();

	// 着いたら待機
	if (t >= 1.0f) {
		attackInterval_ = afterMoveInterval_;
		ChangeState(State::kIdle);
	}
}

void Boss::Freeze() {
	// 溶けきるのを待っている間は動かない
	if (isThawWaiting_) {
		thawWaitTimer_ -= FpsCounter::GetGameDeltaTime();
		if (thawWaitTimer_ > 0.0f) { return; }
		isThawWaiting_ = false;
		EndFreeze();
		return;
	}

	freezeTimer_ -= FpsCounter::GetGameDeltaTime();
	if (freezeTimer_ > 0.0f) { return; }

	// 自然に解けた or 砕かれた後の演出が終わった
	LogManager::GetInstance().Log(isBreakFreeze_ ? "Stun end" : "Thaw (timeout)", "Boss");

	// 砕かれずに解けた時は、氷をその場で溶かして消す
	if (frozenIce_ && isFrozenIceVisible_ && !isFrozenIceBroken_) {
		isFrozenIceLeaving_ = true;
		frozenIceTimer_ = thawFadeTime_;
		frozenIceFadeTime_ = thawFadeTime_;
		frozenIceLeaveTransform_ = frozenIce_->worldTransform_.transform_;
		// 溶けきるまでその場で待つ
		isThawWaiting_ = true;
		thawWaitTimer_ = thawFadeTime_;
		return;
	}
	EndFreeze();
}

void Boss::SetPillarManager(PillarManager* pillarManager) {
	pillarManager_ = pillarManager;
	handController_->SetPillarManager(pillarManager);
}

void Boss::EndFreeze() {
	// 砕かれて立ち直った時は、次の攻撃で柱を落とす
	if (isBreakFreeze_) {
		isPillarAttackPending_ = true;
	}

	// やられのアニメーションから待機に戻す
	if (isHitAnimation_ && animator_ && models_.bossAnimations && models_.bossAnimations->count("Idle")) {
		animator_->SetAnimationData(&models_.bossAnimations->at("Idle"));
		animator_->SetIsLoop(true);
	}
	isHitAnimation_ = false;

	isBreakFreeze_ = false;
	freezeGauge_.Reset();
	attackInterval_ = afterFreezeInterval_;
	ChangeState(State::kIdle);
}

void Boss::Appearance() {
	// 本体は見せないので、浮いている高さに置いておく（手の待機位置の基準になる）
	modelComponent_.worldTransform_.transform_.translate = { basePos_.x, groundHeight_ + floatHeight_, basePos_.z };

	// 手の開き具合（開く時は最初に一気に開いて、最後はゆっくり止まる）
	handController_->SetAppearanceWidth(handClosedWidth_, BossUtility::EaseOutExpo(GetMovieOpenProgress()));

	// 一時停止中は演出を進めない
	if (GamePause::IsPaused()) { return; }

	stateTimer_ += FpsCounter::GetGameDeltaTime();
	// 演出は実時間で進める
	movieTimer_ += FpsCounter::GetDeltaTime();
	UpdateRoar(FpsCounter::GetDeltaTime());

	switch (movieStep_) {
	case MovieStep::kDescend:
		// 手が上から降りてくる（動かすのは手の方）
		if (movieTimer_ >= appearanceTime_) {
			ChangeMovieStep(MovieStep::kOpen);
		}
		break;

	case MovieStep::kOpen:
		// 手が開いて、カメラが少し引く
		if (movieTimer_ >= openDelay_ + openTime_) {
			ChangeMovieStep(MovieStep::kAnnounce);
		}
		break;

	case MovieStep::kAnnounce:
		// 文字を出している間待つ
		if (movieTimer_ >= announceTime_) {
			ChangeMovieStep(MovieStep::kCameraReturn);
		}
		break;

	case MovieStep::kCameraReturn:
		// カメラが戻りきったら戦闘開始
		if (movieTimer_ >= cameraReturnTime_) {
			ChangeMovieStep(MovieStep::kNone);
			// 手を待機にして、普段の幅に戻す
			handController_->EndAppearance();
			handController_->ClearAppearanceWidth();
			ChangeState(State::kIdle);
		}
		break;

	default:
		break;
	}
}

void Boss::Idle() {
	float deltaTime = FpsCounter::GetGameDeltaTime();
	stateTimer_ += deltaTime;
	Vector3& pos = modelComponent_.worldTransform_.transform_.translate;

	LookAtPlayer();

	// 第1フェーズは宙に浮いてふわふわするだけ（攻撃は手がする）
	if (phase_ == Phase::kFirst) {
		// 手の基準になるので、ゆっくりうろうろさせる
		Wander(deltaTime);
		pos.y = groundHeight_ + floatHeight_ + std::sin(stateTimer_ * floatSpeed_) * floatAmplitude_;
		return;
	}

	// 攻撃の間隔を待つ
	attackInterval_ -= deltaTime;
	if (attackInterval_ > 0.0f) { return; }

	// 第2フェーズの最初と砕かれた後は、柱を落とす
	if (isPillarAttackPending_) {
		StartAttack(BossAttackType::kPillarRain);
		return;
	}

	// たまに攻撃せずに移動だけする
	if (RandomRange(0.0f, 1.0f) < moveRate_) {
		// プレイヤーの周りのどこかへ
		float angle = RandomRange(0.0f, BossUtility::Pi() * 2.0f);
		Vector3 playerPos = GetPlayerGroundPos();
		moveStartPos_ = pos;
		moveTargetPos_ = {
			playerPos.x + std::sin(angle) * moveKeepDistance_,
			pos.y,
			playerPos.z + std::cos(angle) * moveKeepDistance_
		};
		// ステージの外には行かない
		ClampToArena(moveTargetPos_);
		ChangeState(State::kMove);
		return;
	}

	// 槍投げはたまに選ぶ（続けては出さない。引き抜ける槍が足りない時は出さない）
	bool canThrow = pillarManager_ && attackType_ != BossAttackType::kPillarThrow && pillarManager_->CountPullable() >= pillarThrowCount_;
	if (canThrow && RandomRange(0.0f, 1.0f) < pillarThrowRate_) {
		StartAttack(BossAttackType::kPillarThrow);
		return;
	}

	// 同じ攻撃が続かないように選ぶ（柱落としと槍投げは別で選ぶので抽選に入れない）
	// 3か所爆発は今は使わないので抽選に入れない（戻す時はここに足す）
	const BossAttackType candidates[] = {
		BossAttackType::kSlash,
		BossAttackType::kMultipleStrikes,
		BossAttackType::kShot,
		BossAttackType::kShockWave,
		BossAttackType::kMine,
	};
	int count = static_cast<int>(std::size(candidates));
	std::uniform_int_distribution<int> dist(0, count - 1);
	int index = dist(randomEngine_);
	if (index == prevAttackIndex_ && count > 1) {
		index = (index + 1) % count;
	}
	prevAttackIndex_ = index;

	StartAttack(candidates[index]);
}

void Boss::SecondPhaseMovie() {
	// 一時停止中は演出を進めない（スローで時間の速さも触らない）
	if (GamePause::IsPaused()) { return; }

	stateTimer_ += FpsCounter::GetGameDeltaTime();
	// 演出は実時間で進める（スロー中も止まらない）
	movieTimer_ += FpsCounter::GetDeltaTime();
	UpdateRoar(FpsCounter::GetDeltaTime());

	switch (movieStep_) {
	case MovieStep::kSlow:
		// 最後の手を倒した瞬間をスローで見せる（暗転しきるまでスローのまま）
		FpsCounter::SetTimeScale(phaseSlowTimeScale_);

		// しばらく見せたら暗転して、真っ暗になったらムービーへ切り替える
		if (movieTimer_ >= phaseSlowHoldTime_ + fadeOutTime_) {
			FpsCounter::SetTimeScale(1.0f);
			CutToMovie();
			StartMovieDescend();
		}
		break;

	case MovieStep::kDescend:
	{
		// 地面に降りてくる
		float t = (secondPhaseMovieTime_ > 0.0f) ? movieTimer_ / secondPhaseMovieTime_ : 1.0f;
		Vector3 groundPos = { movieStartPos_.x, groundHeight_ + landHeight_, movieStartPos_.z };
		modelComponent_.worldTransform_.transform_.translate = BossUtility::Lerp(movieStartPos_, groundPos, BossUtility::EaseInCubic(t));

		if (t >= 1.0f) {
			// 着地したら、両手を上から降ろして横に付ける
			handController_->StartAttach(attachDropHeight_, attachTime_);
			ChangeMovieStep(MovieStep::kAttach);
		}
		break;
	}

	case MovieStep::kAttach:
		// 両手が付くのを待ってから、雄たけび（画面のぼかし）へ
		if (movieTimer_ >= attachTime_ + attachWaitTime_) {
			ChangeMovieStep(MovieStep::kOpen);
		}
		break;

	case MovieStep::kOpen:
		// カメラが少し引く（手が開く時と同じ時間）
		if (movieTimer_ >= openDelay_ + openTime_) {
			ChangeMovieStep(MovieStep::kAnnounce);
		}
		break;

	case MovieStep::kAnnounce:
		// 文字を出している間待つ
		if (movieTimer_ >= announceTime_) {
			ChangeMovieStep(MovieStep::kCameraReturn);
		}
		break;

	case MovieStep::kCameraReturn:
		// カメラが戻りきったら第2フェーズ開始
		if (movieTimer_ >= cameraReturnTime_) {
			ChangeMovieStep(MovieStep::kNone);
			StartSecondPhase();
		}
		break;

	default:
		break;
	}
}

void Boss::StartFromSecondPhase() {
	// スローは飛ばして、ボスが降りてくるところから
	isPhaseByBreak_ = true;
	ChangeState(State::kSecondPhaseMovie);
}

int32_t Boss::ConsumeRestartRequest() {
	int32_t request = restartRequest_;
	restartRequest_ = 0;
	return request;
}

void Boss::StartMovieDescend() {
	// 本体をステージの中央の上に置いてから降ろし始める
	movieStartPos_ = { arenaCenter_.x, groundHeight_ + secondPhaseStartHeight_, arenaCenter_.z };
	modelComponent_.worldTransform_.transform_.translate = movieStartPos_;
	// 演出の間はカメラの方を向く
	modelComponent_.worldTransform_.transform_.rotate = { 0.0f,movieRotateY_,0.0f };
	ChangeMovieStep(MovieStep::kDescend);
}

void Boss::Wander(float deltaTime) {
	Vector3& pos = modelComponent_.worldTransform_.transform_.translate;

	// 一定時間ごとに、プレイヤーから少し離れたどこかを目的地にする
	wanderTimer_ -= deltaTime;
	if (wanderTimer_ <= 0.0f) {
		wanderTimer_ = wanderInterval_;
		// プレイヤーの奥側（+z側）の扇の中だけ（手前に回り込むと左右が逆に見えるため）
		float angle = RandomRange(-wanderAngle_, wanderAngle_);
		Vector3 playerPos = GetPlayerGroundPos();
		wanderTarget_ = {
			playerPos.x + std::sin(angle) * wanderDistance_,
			pos.y,
			playerPos.z + std::cos(angle) * wanderDistance_
		};
		// ステージの外には行かない
		ClampToArena(wanderTarget_);
	}

	// 目的地へ一定の速さで近づく（xzだけ）
	Vector3 toTarget = { wanderTarget_.x - pos.x, 0.0f, wanderTarget_.z - pos.z };
	float distance = BossUtility::LengthXZ(toTarget);
	float move = wanderSpeed_ * deltaTime;
	if (distance <= move) {
		pos.x = wanderTarget_.x;
		pos.z = wanderTarget_.z;
	} else {
		pos.x += toTarget.x / distance * move;
		pos.z += toTarget.z / distance * move;
	}
}

void Boss::GetCameraTargets(std::vector<Vector3>& targets) const {
	// 第1フェーズは、気絶していない手
	if (phase_ == Phase::kFirst) {
		for (HandSide side : { HandSide::kLeft, HandSide::kRight }) {
			const BossHand* hand = handController_->GetHand(side);
			if (!hand->IsStun()) {
				targets.push_back(hand->GetPos());
			}
		}
		return;
	}

	// 第2フェーズは本体
	if (!isDead_) {
		targets.push_back(GetPos());
	}
}

void Boss::DestroyUpdate() {
	// 一時停止中は演出を進めない
	if (GamePause::IsPaused()) { return; }

	stateTimer_ += FpsCounter::GetGameDeltaTime();

	// 演出は実時間で進める（スロー中も止まらない）
	float deltaTime = FpsCounter::GetDeltaTime();
	movieTimer_ += deltaTime;
	Vector3& pos = modelComponent_.worldTransform_.transform_.translate;

	switch (movieStep_) {
	case MovieStep::kDeathSlow:
		// とどめの瞬間をスローで見せる（暗転しきるまでスローのまま）
		FpsCounter::SetTimeScale(deathSlowTimeScale_);

		// しばらく見せたら暗転して、真っ暗になったらムービーへ切り替える
		if (movieTimer_ >= deathSlowHoldTime_ + fadeOutTime_) {
			FpsCounter::SetTimeScale(1.0f);
			CutToMovie();
			// ボスはステージの中央で、カメラの方を向く
			pos = { arenaCenter_.x, groundHeight_ + landHeight_, arenaCenter_.z };
			modelComponent_.worldTransform_.transform_.rotate = { 0.0f,movieRotateY_,0.0f };
			deathBasePos_ = pos;
			deathBlastTimer_ = 0.0f;
			ChangeMovieStep(MovieStep::kDeathShake);
		}
		break;

	case MovieStep::kDeathShake:
	{
		float t = (deathShakeTime_ > 0.0f) ? BossUtility::Clamp01(movieTimer_ / deathShakeTime_) : 1.0f;

		// 震える（最後に向けて強くなる）
		float amount = deathShakeAmount_ * (0.3f + 0.7f * t);
		pos.x = deathBasePos_.x + RandomRange(-amount, amount);
		pos.y = deathBasePos_.y + RandomRange(-amount, amount);
		pos.z = deathBasePos_.z + RandomRange(-amount, amount);

		// 体のあちこちで小さく爆発する（だんだん間隔が短くなる）
		deathBlastTimer_ -= deltaTime;
		if (deathBlastTimer_ <= 0.0f) {
			GameEffect::Play("MineBlast", RandomBodyPos());
			GameSound::Play("mineExplosion");
			CameraShake::Add(deathSmallShake_, 0.15f);
			deathBlastTimer_ = BossUtility::Lerp(deathBlastIntervalStart_, deathBlastIntervalEnd_, t);
		}

		if (t >= 1.0f) {
			// 大きな爆発で消える
			pos = deathBasePos_;
			isDead_ = true;
			GameEffect::Play("ShockWaveRing", { pos.x, groundHeight_, pos.z });
			GameEffect::Play("MineBlast", pos);
			GameSound::Play("bossBigExplosion");
			// 横に付いている手も一緒に消える
			for (HandSide side : { HandSide::kLeft, HandSide::kRight }) {
				BossHand* hand = handController_->GetHand(side);
				GameEffect::Play("MineBlast", hand->GetPos());
				hand->SetHidden(true);
			}
			if (shockWaveFire_) {
				shockWaveFire_->SetEmitterPos({ pos.x, groundHeight_, pos.z });
				shockWaveFire_->SetShapeEmit(deathBlastRadius_);
				shockWaveFire_->SetEmitting(true);
			}
			CameraShake::Add(deathBigShake_, deathBigShakeTime_);
			ChangeMovieStep(MovieStep::kDeathBlast);
		}
		break;
	}

	case MovieStep::kDeathBlast:
		// 炎は少しだけ出す
		if (shockWaveFire_ && movieTimer_ >= deathFireTime_) {
			shockWaveFire_->SetEmitting(false);
		}
		// 結果の画面を出す時は、ここで止めておく
		if (movieTimer_ >= deathBlastTime_ && !isDeathMovieHold_) {
			ChangeMovieStep(MovieStep::kCameraReturn);
		}
		break;

	case MovieStep::kCameraReturn:
		// カメラが戻りきったら演出おしまい（この後にクリアの表示などを出す）
		if (movieTimer_ >= cameraReturnTime_) {
			ChangeMovieStep(MovieStep::kNone);
			LogManager::GetInstance().Log("DeathMovie End", "Boss");
		}
		break;

	default:
		break;
	}
}

void Boss::StartDeathMovie() {
	// 前の演出の雄たけびが残らないようにする
	roarTimer_ = 0.0f;
	deathBasePos_ = GetPos();

	// 凍ったまま倒された時は、その場に氷が残らないように砕く
	ShatterIce();

	// 突進でも弾でも、まずはスロー
	ChangeMovieStep(MovieStep::kDeathSlow);
}

void Boss::CutToMovie() {
	// -- 真っ暗な間に、ムービーに要らない物を全部消す --
	// 弾・爆発・地雷・衝撃波（それぞれが自分で消える）
	MovieCleanup::Request();
	if (shockWaveFire_) {
		shockWaveFire_->SetEmitting(false);
	}

	// ボスの氷と予告
	isFrozenIceVisible_ = false;
	isFrozenIceLeaving_ = false;
	indicator_.Hide();
	SetAttackHit(false);
	throwPillars_.clear();

	// 両手の氷と予告
	for (HandSide side : { HandSide::kLeft, HandSide::kRight }) {
		handController_->GetHand(side)->ClearForMovie();
	}

	// 柱・プレイヤー・カメラはシーンが片付ける
	isMovieCut_ = true;

	// ここから明るくしていく
	isFadingIn_ = true;
	fadeInTimer_ = 0.0f;
}

void Boss::RestartAppearance() {
	// 登場を最初から
	ChangeState(State::kAppearance);

	// 真っ暗のまま少し待ってから、だんだん明るくする
	isFadingIn_ = true;
	fadeInTimer_ = 0.0f;
}

bool Boss::CanSkipMovie() const {
	// スキップの途中は、もう受け付けない
	if (isSkipping_) { return false; }
	// とどめのスローの間はスキップできない（暗転してムービーに入ってから）
	if (!IsMovie() || IsMovieSlow()) { return false; }
	return true;
}

void Boss::SkipMovie() {
	if (!CanSkipMovie()) { return; }
	// 今の濃さから暗くし始める
	skipStartFadeRate_ = GetScreenFadeRate();
	isSkipping_ = true;
	skipTimer_ = 0.0f;
	LogManager::GetInstance().Log("SkipMovie", "Boss");
}

void Boss::UpdateSkip(float deltaTime) {
	if (!isSkipping_) { return; }
	skipTimer_ += deltaTime;
	if (skipTimer_ < skipFadeTime_) { return; }

	// 真っ暗になったら、ムービーの終わりへ飛ぶ
	isSkipping_ = false;
	FinishMovie();

	// 真っ暗で待たずに、すぐに明るくし始める
	isFadingIn_ = true;
	fadeInTimer_ = blackHoldTime_;
}

void Boss::FinishMovie() {
	// 途中で終わっていたら何もしない
	if (!IsMovie()) { return; }

	// 雄たけび（カメラの揺れ・画面のぼかし）を止める
	roarTimer_ = 0.0f;
	Vector3& pos = modelComponent_.worldTransform_.transform_.translate;

	switch (state_) {
	case State::kAppearance:
		// 手を待機位置まで降ろしきって、戦闘開始
		ChangeMovieStep(MovieStep::kNone);
		handController_->FinishAppearance();
		handController_->ClearAppearanceWidth();
		ChangeState(State::kIdle);
		break;

	case State::kSecondPhaseMovie:
		// まだ手が付いていなければ付けてから、ボスを着地した位置に置く
		if (!handController_->IsAttachMode()) {
			handController_->StartAttach(attachDropHeight_, attachTime_);
		}
		pos = { movieStartPos_.x, groundHeight_ + landHeight_, movieStartPos_.z };
		handController_->FinishAppearance();
		ChangeMovieStep(MovieStep::kNone);
		StartSecondPhase();
		break;

	case State::kDestroy:
		// 大きな爆発の前なら、ここで消す
		if (!isDead_) {
			pos = deathBasePos_;
			isDead_ = true;
			for (HandSide side : { HandSide::kLeft, HandSide::kRight }) {
				handController_->GetHand(side)->SetHidden(true);
			}
		}
		if (shockWaveFire_) {
			shockWaveFire_->SetEmitting(false);
		}
		ChangeMovieStep(MovieStep::kNone);
		LogManager::GetInstance().Log("DeathMovie End (Skip)", "Boss");
		break;

	default:
		ChangeMovieStep(MovieStep::kNone);
		break;
	}
}

bool Boss::ConsumeMovieCut() {
	bool isCut = isMovieCut_;
	isMovieCut_ = false;
	return isCut;
}

void Boss::UpdateFadeIn(float deltaTime) {
	if (!isFadingIn_) { return; }
	fadeInTimer_ += deltaTime;
	if (fadeInTimer_ >= blackHoldTime_ + fadeInTime_) {
		isFadingIn_ = false;
	}
}

float Boss::GetScreenFadeRate() const {
	// スキップした時は、今の濃さからさらに暗くする
	if (isSkipping_) {
		float t = (skipFadeTime_ > 0.0f) ? skipTimer_ / skipFadeTime_ : 1.0f;
		return (std::max)(BossUtility::Clamp01(t), skipStartFadeRate_);
	}

	// スローの後、だんだん暗くなる
	if (state_ == State::kSecondPhaseMovie && movieStep_ == MovieStep::kSlow) {
		float t = (fadeOutTime_ > 0.0f) ? (movieTimer_ - phaseSlowHoldTime_) / fadeOutTime_ : 1.0f;
		return BossUtility::Clamp01(t);
	}
	if (state_ == State::kDestroy && movieStep_ == MovieStep::kDeathSlow) {
		float t = (fadeOutTime_ > 0.0f) ? (movieTimer_ - deathSlowHoldTime_) / fadeOutTime_ : 1.0f;
		return BossUtility::Clamp01(t);
	}

	// 切り替えた後は、真っ暗のまま少し待ってから、だんだん明るくなる
	if (isFadingIn_) {
		if (fadeInTimer_ < blackHoldTime_) { return 1.0f; }
		float t = (fadeInTime_ > 0.0f) ? (fadeInTimer_ - blackHoldTime_) / fadeInTime_ : 1.0f;
		return 1.0f - BossUtility::Clamp01(t);
	}
	return 0.0f;
}

Vector3 Boss::RandomBodyPos() {
	// 体の周りの球のどこか
	float spread = bodyRadius_ * deathBlastSpread_;
	Vector3 offset = { RandomRange(-1.0f, 1.0f), RandomRange(-1.0f, 1.0f), RandomRange(-1.0f, 1.0f) };
	float length = std::sqrt(offset.x * offset.x + offset.y * offset.y + offset.z * offset.z);
	if (length > 0.0001f) {
		offset = { offset.x / length, offset.y / length, offset.z / length };
	}
	return GetPos() + offset * spread;
}

float Boss::GetDeathFlashRate() const {
	// 大きな爆発の瞬間に真っ白になって、だんだん消える
	if (state_ != State::kDestroy || movieStep_ != MovieStep::kDeathBlast) { return 0.0f; }
	if (deathFlashTime_ <= 0.0f) { return 0.0f; }
	float t = BossUtility::Clamp01(movieTimer_ / deathFlashTime_);
	return 1.0f - BossUtility::EaseOutCubic(t);
}

void Boss::ChangeState(State state) {
	state_ = state;
	stateTimer_ = 0.0f;

	// 攻撃が途中で止まった時のために片付ける
	if (state_ != State::kAttack) {
		SetAttackHit(false);
		indicator_.Hide();
	}

	switch (state_) {
	case State::kAppearance:
	{
		// 本体を浮いている高さに置いて、手の待機位置を決めてから両手を降ろす
		modelComponent_.worldTransform_.transform_.translate = { basePos_.x, groundHeight_ + floatHeight_, basePos_.z };
		modelComponent_.worldTransform_.transform_.rotate = { 0.0f,0.0f,0.0f };
		// 手は閉じた状態で降りてくる
		handController_->SetAppearanceWidth(handClosedWidth_, 0.0f);
		handController_->Update(GetPos(), false);
		handController_->StartAppearance(handAppearanceHeight_, appearanceTime_);
		roarTimer_ = 0.0f;
		ChangeMovieStep(MovieStep::kDescend);
		break;
	}

	case State::kSecondPhaseMovie:
		// 登場の途中で飛ばされた時のために、手を待機に戻す
		handController_->EndAppearance();
		handController_->ClearAppearanceWidth();
		movieStartPos_ = GetPos();
		roarTimer_ = 0.0f;
		if (isPhaseByBreak_) {
			// デバッグで第2フェーズから始める時は、スローも暗転も飛ばしてすぐに降りてくる
			isPhaseByBreak_ = false;
			CutToMovie();
			isFadingIn_ = false;
			StartMovieDescend();
			LogManager::GetInstance().Log("PhaseChange (Debug)", "Boss");
		} else {
			// まずはスロー
			ChangeMovieStep(MovieStep::kSlow);
			LogManager::GetInstance().Log("PhaseChange Slow", "Boss");
		}
		break;

	case State::kDestroy:
		bodyCollider_.SetActive(false);
		LogManager::GetInstance().Log("Dead", "Boss");
		// 死亡演出を始める
		StartDeathMovie();
		break;

	default:
		break;
	}
}

void Boss::ChangeMovieStep(MovieStep step) {
	movieStep_ = step;
	movieTimer_ = 0.0f;

	// 文字はまだ無いので、出すタイミングだけログに出す
	if (step == MovieStep::kAnnounce) {
		LogManager::GetInstance().Log((state_ == State::kAppearance) ? "Announce : First Phase" : "Announce : Second Phase", "Boss");
	}
}

bool Boss::IsBodyVisible() const {
	// 第2フェーズは見せる
	if (phase_ == Phase::kSecond) { return true; }
	// 第2フェーズ演出で降り始めたら見せる
	return state_ == State::kSecondPhaseMovie && movieStep_ != MovieStep::kSlow;
}

float Boss::GetMovieStepProgress() const {
	float time = 0.0f;
	switch (movieStep_) {
	case MovieStep::kSlow:
		time = phaseSlowHoldTime_ + fadeOutTime_;
		break;
	case MovieStep::kDescend:
		time = (state_ == State::kAppearance) ? appearanceTime_ : secondPhaseMovieTime_;
		break;
	case MovieStep::kOpen:
		time = openDelay_ + openTime_;
		break;
	case MovieStep::kAnnounce:
		time = announceTime_;
		break;
	case MovieStep::kCameraReturn:
		time = cameraReturnTime_;
		break;
	case MovieStep::kDeathSlow:
		time = deathSlowHoldTime_ + fadeOutTime_;
		break;
	case MovieStep::kDeathShake:
		time = deathShakeTime_;
		break;
	case MovieStep::kDeathBlast:
		time = deathBlastTime_;
		break;
	default:
		return 0.0f;
	}
	return (time > 0.0f) ? BossUtility::Clamp01(movieTimer_ / time) : 1.0f;
}

void Boss::UpdateRoar(float deltaTime) {
	// 手が開き始めてから（待ち時間が終わってから）進める
	bool isOpenStarted = (movieStep_ == MovieStep::kOpen && movieTimer_ >= openDelay_);
	if (isOpenStarted || movieStep_ == MovieStep::kAnnounce || movieStep_ == MovieStep::kCameraReturn) {
		// 雄たけびの始まりに、低い音を鳴らす
		if (roarTimer_ <= 0.0f) {
			GameSound::Play("bossRoar");
		}
		roarTimer_ += deltaTime;
	}
}

float Boss::GetRoarRate() const {
	// 演出中で、始まっている時だけ
	if (!IsMovie() || roarTimer_ <= 0.0f) { return 0.0f; }

	// 一気に強くなる
	if (roarTimer_ < roarAttackTime_) {
		return roarTimer_ / roarAttackTime_;
	}

	// ピークからすぐに弱くなり始める（最初は速く、最後はゆっくり消える）
	float fadeTime = roarTime_ - roarAttackTime_;
	if (fadeTime <= 0.0f) { return 0.0f; }
	float t = BossUtility::Clamp01((roarTimer_ - roarAttackTime_) / fadeTime);
	// 残りの割合を何乗かする（1なら一定の速さ、大きいほどピークの直後にぐっと落ちる）
	return std::pow(1.0f - t, (std::max)(roarDecayPower_, 0.01f));
}

float Boss::GetMovieOpenProgress() const {
	switch (movieStep_) {
	case MovieStep::kOpen:
		// 待ってから開き始める
		if (movieTimer_ < openDelay_) { return 0.0f; }
		if (openTime_ <= 0.0f) { return 1.0f; }
		return BossUtility::Clamp01((movieTimer_ - openDelay_) / openTime_);
	case MovieStep::kAnnounce:
	case MovieStep::kCameraReturn:
		// 開いた後
		return 1.0f;
	default:
		// 開く前
		return 0.0f;
	}
}

Vector3 Boss::GetMovieLookTarget() const {
	// 登場は両手を見る
	if (state_ == State::kAppearance) {
		return handController_->GetHandsCenter();
	}
	return GetPos();
}

void Boss::StartAttack(BossAttackType type) {
	// 選択された攻撃の種類に応じた文字列をログとして吐き出す
	const char* attackNames[] = { "Slash", "MultipleStrikes", "Shot", "ShockWave", "ThreeExplosion", "Mine", "PillarRain", "PillarThrow" };
	LogManager::GetInstance().Log(std::string("Attack : ") + attackNames[static_cast<int>(type)], "Boss");

	attackType_ = type;
	attackMoved_ = 0.0f;
	attackCount_ = 0;
	attackSubTimer_ = 0.0f;
	attackDir_ = BossUtility::DirectionXZ(GetPos(), GetPlayerGroundPos());

	ChangeState(State::kAttack);
	ChangeAttackStep(AttackStep::kWindup);
}

void Boss::ChangeAttackStep(AttackStep step) {
	attackStep_ = step;
	attackStepTimer_ = 0.0f;
	isAttackStepFirstFrame_ = true;
}

void Boss::UpdateSlash() {
	Vector3& pos = modelComponent_.worldTransform_.transform_.translate;

	switch (attackStep_) {
	case AttackStep::kWindup:
	{
		float t = attackStepTimer_ / slashWindupTime_;

		// 途中まではプレイヤーを狙い続ける
		if (t < slashTrackRatio_) {
			attackDir_ = BossUtility::DirectionXZ(pos, GetPlayerGroundPos(), attackDir_);
		}
		modelComponent_.worldTransform_.transform_.rotate.y = BossUtility::DirectionToRotateY(attackDir_);

		// 突進する範囲を出す
		Vector3 groundStart = { pos.x, groundHeight_, pos.z };
		indicator_.SetRect(groundStart, attackDir_, slashDistance_, slashWidth_);
		indicator_.SetProgress(t);
		indicator_.Show();

		if (attackStepTimer_ >= slashWindupTime_) {
			indicator_.Hide();
			SetAttackHit(true, slashWidth_ * 0.5f);
			ChangeAttackStep(AttackStep::kAction);
			GameSound::Play("rushAttack");
		}
		break;
	}

	case AttackStep::kAction:
	{
		// まっすぐ突進
		float move = slashSpeed_ * FpsCounter::GetGameDeltaTime();
		pos += attackDir_ * move;
		attackMoved_ += move;

		// ステージから出ないように
		ClampToArena(pos);
		attackCollider_.SetWorldPosition(pos);

		if (attackMoved_ >= slashDistance_) {
			SetAttackHit(false);
			ChangeAttackStep(AttackStep::kRecovery);
		}
		break;
	}

	case AttackStep::kRecovery:
		if (attackStepTimer_ >= slashRecoveryTime_) {
			EndAttack(slashCooldown_);
		}
		break;
	}
}

void Boss::UpdateMultipleStrikes() {
	float deltaTime = FpsCounter::GetGameDeltaTime();
	BossHand* leftHand = handController_->GetHand(HandSide::kLeft);
	BossHand* rightHand = handController_->GetHand(HandSide::kRight);

	switch (attackStep_) {
	case AttackStep::kWindup:
		// すぐに1発目へ
		attackCount_ = 0;
		attackSubTimer_ = 0.0f;
		ChangeAttackStep(AttackStep::kAction);
		break;

	case AttackStep::kAction:
	{
		LookAtPlayer();

		// 左右の手で交互に、プレイヤーへげんこつを落とす（手が戻ってくるまでは待つ）
		attackSubTimer_ -= deltaTime;
		if (attackCount_ < strikeCount_ && attackSubTimer_ <= 0.0f) {
			BossHand* hand = (attackCount_ % 2 == 0) ? leftHand : rightHand;
			if (hand->IsIdle()) {
				hand->StartAction(HandActionType::kSlam);
				attackCount_++;
				attackSubTimer_ = strikeInterval_;
			}
		}

		// 全部落として、両手とも戻ってきたら硬直へ
		if (attackCount_ >= strikeCount_ && leftHand->IsIdle() && rightHand->IsIdle()) {
			ChangeAttackStep(AttackStep::kRecovery);
		}
		break;
	}

	case AttackStep::kRecovery:
		if (attackStepTimer_ >= strikeRecoveryTime_) {
			EndAttack(strikeCooldown_);
		}
		break;

	default:
		ChangeAttackStep(AttackStep::kRecovery);
		break;
	}
}

void Boss::UpdateShot() {
	float deltaTime = FpsCounter::GetGameDeltaTime();
	
	switch (attackStep_) {
	case AttackStep::kWindup:
		LookAtPlayer();
		if (attackStepTimer_ >= shotWindupTime_) {
			attackSubTimer_ = 0.0f;
			ChangeAttackStep(AttackStep::kAction);
		}
		break;

	case AttackStep::kAction:
		LookAtPlayer();

		// 短い時間差でプレイヤーに向けて撃つ（追尾しない）
		attackSubTimer_ -= deltaTime;
		if (attackSubTimer_ <= 0.0f) {
			// 目の位置から撃つ（上下は弾がプレイヤーの体の高さに合わせる）
			Vector3 muzzle = GetMuzzlePos();
			Vector3 dir = BossUtility::DirectionXZ(muzzle, GetPlayerGroundPos());
			FireBullet(muzzle, dir);

			attackCount_++;
			attackSubTimer_ = shotInterval_;
		}

		if (attackCount_ >= shotCount_) {
			ChangeAttackStep(AttackStep::kRecovery);
		}
		break;

	case AttackStep::kRecovery:
		if (attackStepTimer_ >= shotRecoveryTime_) {
			EndAttack(shotCooldown_);
		}
		break;
	}
}

void Boss::UpdateShockWave() {
	Vector3& pos = modelComponent_.worldTransform_.transform_.translate;

	switch (attackStep_) {
	case AttackStep::kWindup:
	{
		// 最初に移動の始点を覚える
		if (isAttackStepFirstFrame_) {
			moveStartPos_ = pos;
		}

		Vector3 target = { shockWavePos_.x, pos.y, shockWavePos_.z };

		if (attackStepTimer_ < shockWaveMoveTime_) {
			// 中央の奥へ移動
			float t = attackStepTimer_ / shockWaveMoveTime_;
			pos = BossUtility::Lerp(moveStartPos_, target, BossUtility::EaseOutCubic(t));
		} else {
			// 溜める（広がる範囲を出す）
			pos = target;
			float t = (attackStepTimer_ - shockWaveMoveTime_) / shockWaveWindupTime_;
			indicator_.SetCircle({ pos.x, groundHeight_, pos.z }, shockWaveMaxRadius_);
			indicator_.SetProgress(t);
			indicator_.Show();

			if (t >= 1.0f) {
				indicator_.Hide();
				gameObjectManager_->AddObject<ShockWave>(models_, Vector3{ pos.x, groundHeight_, pos.z }, shockWaveMaxRadius_, shockWaveSpeed_, shockWaveHeight_, shockWaveShake_, shockWaveFire_);
				GameSound::Play("bossBigExplosion");
				ChangeAttackStep(AttackStep::kRecovery);
			}
		}
		LookAtPlayer();
		break;
	}

	case AttackStep::kRecovery:
		if (attackStepTimer_ >= shockWaveRecoveryTime_) {
			EndAttack(shockWaveCooldown_);
		}
		break;

	default:
		ChangeAttackStep(AttackStep::kRecovery);
		break;
	}
}

void Boss::UpdateThreeExplosion() {
	switch (attackStep_) {
	case AttackStep::kWindup:
		LookAtPlayer();
		if (attackStepTimer_ >= explosionWindupTime_) {
			ChangeAttackStep(AttackStep::kAction);
		}
		break;

	case AttackStep::kAction:
		// ステージのランダムな場所に同時に爆発を置く
		for (int32_t i = 0; i < explosionCount_; ++i) {
			gameObjectManager_->AddObject<Explosion>(models_, RandomStagePos(), explosionRadius_, explosionDelay_, explosionActiveTime_);
		}
		ChangeAttackStep(AttackStep::kRecovery);
		break;

	case AttackStep::kRecovery:
		if (attackStepTimer_ >= explosionRecoveryTime_) {
			EndAttack(explosionCooldown_);
		}
		break;
	}
}

void Boss::UpdateMine() {
	switch (attackStep_) {
	case AttackStep::kWindup:
		LookAtPlayer();
		if (attackStepTimer_ >= mineWindupTime_) {
			ChangeAttackStep(AttackStep::kAction);
		}
		break;

	case AttackStep::kAction:
		LookAtPlayer();

		// 少しずつ間をあけて、ボスの位置からランダムな場所へ投げる
		attackSubTimer_ -= FpsCounter::GetGameDeltaTime();
		if (attackSubTimer_ <= 0.0f) {
			Vector3 throwPos = GetPos();
			throwPos.y += mineThrowHeight_;
			gameObjectManager_->AddObject<Mine>(models_, throwPos, RandomStagePos(), mineParam_);
			GameSound::Play("mineThrow");

			attackCount_++;
			attackSubTimer_ = mineThrowInterval_;
		}

		// 全部投げたら硬直
		if (attackCount_ >= mineCount_) {
			ChangeAttackStep(AttackStep::kRecovery);
		}
		break;

	case AttackStep::kRecovery:
		if (attackStepTimer_ >= mineRecoveryTime_) {
			EndAttack(mineCooldown_);
		}
		break;
	}
}

void Boss::UpdatePillarRain() {
	BossHand* leftHand = handController_->GetHand(HandSide::kLeft);
	BossHand* rightHand = handController_->GetHand(HandSide::kRight);

	switch (attackStep_) {
	case AttackStep::kWindup:
	{
		// 横に付いた両手で地面を殴る（殴った瞬間に柱を降らせる）
		if (isAttackStepFirstFrame_) {
			// 前に殴った時の知らせが残っていたら消しておく
			leftHand->ConsumePunchLanded();
			rightHand->ConsumePunchLanded();
			leftHand->StartAction(HandActionType::kGroundPunch);
			rightHand->StartAction(HandActionType::kGroundPunch);
		}
		LookAtPlayer();

		// どちらかの手が殴ったら降らせる（両方とも聞いて、知らせを残さない）
		bool isLeftLanded = leftHand->ConsumePunchLanded();
		bool isRightLanded = rightHand->ConsumePunchLanded();
		// 手が殴れなかった時のために、待ちすぎたら降らせる
		if (isLeftLanded || isRightLanded || attackStepTimer_ >= pillarRainWaitTime_) {
			if (pillarManager_) {
				pillarManager_->StartRain();
			}
			isPillarAttackPending_ = false;
			ChangeAttackStep(AttackStep::kRecovery);
		}
		break;
	}

	case AttackStep::kRecovery:
		// もう片方の手が後から殴った知らせは使わない
		leftHand->ConsumePunchLanded();
		rightHand->ConsumePunchLanded();
		if (attackStepTimer_ >= pillarRecoveryTime_) {
			EndAttack(pillarCooldown_);
		}
		break;

	default:
		ChangeAttackStep(AttackStep::kRecovery);
		break;
	}
}

void Boss::UpdatePillarThrow() {
	float deltaTime = FpsCounter::GetGameDeltaTime();
	LookAtPlayer();

	switch (attackStep_) {
	case AttackStep::kWindup:
		// 近くの槍を引き抜いて、頭の上に並べる
		if (isAttackStepFirstFrame_) {
			throwPillars_.clear();
			throwIndex_ = 0;
			if (pillarManager_) {
				pillarManager_->SelectPullPillars(pillarThrowCount_, GetPos(), throwPillars_);
			}
			// 引き抜ける槍が無ければやめる
			if (throwPillars_.empty()) {
				EndAttack(pillarThrowCooldown_);
				break;
			}
			for (int32_t i = 0; i < static_cast<int32_t>(throwPillars_.size()); i++) {
				throwPillars_[i]->StartPull(GetThrowHoldPos(i), pillarPullTime_);
			}
		}

		// 持つ位置をボスに合わせる
		for (int32_t i = 0; i < static_cast<int32_t>(throwPillars_.size()); i++) {
			throwPillars_[i]->SetHoldPos(GetThrowHoldPos(i));
		}

		if (attackStepTimer_ >= pillarPullTime_) {
			attackSubTimer_ = 0.0f;
			ChangeAttackStep(AttackStep::kAction);
		}
		break;

	case AttackStep::kAction:
	{
		// 途中で砕かれた槍は飛ばす
		int32_t count = static_cast<int32_t>(throwPillars_.size());
		while (throwIndex_ < count && !throwPillars_[throwIndex_]->IsHeld()) {
			throwIndex_++;
			attackSubTimer_ = 0.0f;
		}
		// 全部投げたら硬直へ
		if (throwIndex_ >= count) {
			indicator_.Hide();
			ChangeAttackStep(AttackStep::kRecovery);
			break;
		}

		// 持つ位置をボスに合わせる（今から投げる槍以外）
		for (int32_t i = 0; i < count; i++) {
			if (i != throwIndex_) {
				throwPillars_[i]->SetHoldPos(GetThrowHoldPos(i));
			}
		}

		// 1本ずつ、体の高さまで下ろして横に倒し、少し後ろへ引いてからまっすぐ投げる
		IcePillar* pillar = throwPillars_[throwIndex_];
		bool isStart = (attackSubTimer_ <= 0.0f);
		attackSubTimer_ += deltaTime;

		// 後ろへ引き始めるまでは、プレイヤーの方を狙い続ける（引き始めで狙いが決まる）
		float pullBackStart = (std::max)(pillarAimTime_ - pillarPullBackTime_, 0.0f);
		if (isStart || attackSubTimer_ < pullBackStart) {
			pillarThrowDir_ = BossUtility::DirectionXZ(GetPos(), GetPlayerGroundPos(), pillarThrowDir_);
		}

		// 後ろへ引く量
		float pullBackRate = 1.0f;
		if (pillarPullBackTime_ > 0.0f) {
			pullBackRate = BossUtility::Clamp01((attackSubTimer_ - pullBackStart) / pillarPullBackTime_);
		}
		Vector3 launchPos = GetThrowLaunchPos(pillarThrowDir_, pillarPullBackDistance_ * BossUtility::EaseOutCubic(pullBackRate));

		// 頭の上から投げる位置へ下ろす
		if (isStart) {
			pillar->MoveHoldPos(launchPos, pillarLaunchMoveTime_);
		} else {
			pillar->SetHoldPos(launchPos);
		}

		// 下ろしながら横に倒して、先をプレイヤーの方へ向ける
		float tiltRate = 1.0f;
		if (pillarLaunchMoveTime_ > 0.0f) {
			tiltRate = BossUtility::Clamp01(attackSubTimer_ / pillarLaunchMoveTime_);
		}
		pillar->SetAim(pillarThrowDir_, BossUtility::EaseOutCubic(tiltRate));

		// 飛んでくる線の予告
		indicator_.SetRect({ launchPos.x, groundHeight_, launchPos.z }, pillarThrowDir_, pillarThrowLineLength_, pillarThrowLineWidth_);
		indicator_.SetProgress(BossUtility::Clamp01(attackSubTimer_ / pillarAimTime_));
		indicator_.Show();

		if (attackSubTimer_ >= pillarAimTime_) {
			// 横にまっすぐ飛ばす（壁に当たったら砕ける）
			pillar->Throw(pillarThrowDir_, pillarThrowSpeed_, arenaCenter_, arenaRadius_);
			throwIndex_++;
			attackSubTimer_ = 0.0f;
			indicator_.Hide();
		}
		break;
	}

	case AttackStep::kRecovery:
		if (attackStepTimer_ >= pillarThrowRecoveryTime_) {
			throwPillars_.clear();
			EndAttack(pillarThrowCooldown_);
		}
		break;

	default:
		ChangeAttackStep(AttackStep::kRecovery);
		break;
	}
}

Vector3 Boss::GetThrowHoldPos(int32_t index) const {
	// ボスの右の向き
	float rotateY = modelComponent_.worldTransform_.transform_.rotate.y;
	Vector3 right = { std::cos(rotateY), 0.0f, -std::sin(rotateY) };

	// 真ん中を0にして、左右に並べる
	float center = (static_cast<float>(throwPillars_.size()) - 1.0f) * 0.5f;
	float offset = (static_cast<float>(index) - center) * pillarHoldSpacing_;
	Vector3 pos = GetPos();
	return { pos.x + right.x * offset, pos.y + pillarHoldHeight_, pos.z + right.z * offset };
}

Vector3 Boss::GetThrowLaunchPos(const Vector3& dir, float backDistance) const {
	// ボスの前の、プレイヤーの体の高さ。引いた分だけボスの方へ下げる
	Vector3 pos = GetPos();
	float forward = pillarLaunchForward_ - backDistance;
	return { pos.x + dir.x * forward, groundHeight_ + pillarLaunchHeight_, pos.z + dir.z * forward };
}

void Boss::ReleaseThrowPillars() {
	for (IcePillar* pillar : throwPillars_) {
		if (pillar->IsHeld()) {
			pillar->Break();
		}
	}
	throwPillars_.clear();
	indicator_.Hide();
}

void Boss::EndAttack(float cooldown) {
	attackOffsetY_ = 0.0f;
	SetAttackHit(false);
	indicator_.Hide();
	attackInterval_ = cooldown;
	ChangeState(State::kIdle);
}

void Boss::StartSecondPhase() {
	phase_ = Phase::kSecond;
	LogManager::GetInstance().Log("Phase : Second", "Boss");

	// ここから攻撃が当たるようになる
	bodyCollider_.SetActive(true);
	freezeGauge_.Reset();

	// 横に付いた手を待機にする
	handController_->EndAppearance();

	attackInterval_ = firstAttackDelay_;
	// 演出の後の最初の攻撃は柱落とし
	isPillarAttackPending_ = true;
	ChangeState(State::kIdle);
}

void Boss::EnterFreeze() {
	// 柱落としの途中で凍ったら、高さは元に戻す
	attackOffsetY_ = 0.0f;
	// 槍投げの途中で凍ったら、持っている槍は砕ける
	ReleaseThrowPillars();
	// 攻撃中でもその場で止まる
	isBreakFreeze_ = false;
	isThawWaiting_ = false;
	freezeTimer_ = freezeDuration_;
	ChangeState(State::kFreeze);
	LogManager::GetInstance().Log("Freeze", "Boss");
	GameSound::Play("bossFreeze");

	// 砕ける氷を元の形に戻してボスに重ねる
	if (frozenIce_) {
		frozenIce_->ResetToIntact();
		frozenIce_->worldTransform_.transform_ = modelComponent_.worldTransform_.transform_;
		// 前に沈めた分を戻す
		frozenIce_->SetGroundHeight(groundHeight_);
		isFrozenIceVisible_ = true;
		isFrozenIceBroken_ = false;
		isFrozenIceLeaving_ = false;
	}
}

void Boss::OnCollision(const GameEngine::CollisionResult& result) {
	// プレイヤーの弾以外は無視
	if (result.userData.typeID != static_cast<uint32_t>(CollisionTypeID::kPlayerBullet)) {
		return;
	}

	// 第2フェーズ以外、演出中、死亡中は無視
	if (phase_ != Phase::kSecond || state_ == State::kSecondPhaseMovie || state_ == State::kDestroy) {
		return;
	}

	// 弾のダメージ
	hp_ -= bulletDamage_;
	if (hp_ <= 0.0f) {
		hp_ = 0.0f;
		ChangeState(State::kDestroy);
		return;
	}

	// 凍結中はゲージが溜まらない
	if (state_ == State::kFreeze) {
		return;
	}

	// ゲージを溜めて、満タンなら凍る
	freezeGauge_.AddHit();
	if (freezeGauge_.IsFull()) {
		EnterFreeze();
	}
}

void Boss::SetAttackHit(bool isActive, float radius) {
	attackCollider_.SetActive(isActive);
	if (isActive) {
		attackCollider_.SetRadius(radius);
		attackCollider_.SetWorldPosition(GetPos());
	}
}

void Boss::LookAtPlayer() {
	if (!player_) { return; }

	// 遠回りしないように少しずつ振り向く
	float& rotateY = modelComponent_.worldTransform_.transform_.rotate.y;
	Vector3 dir = BossUtility::DirectionXZ(GetPos(), player_->GetPos());
	float diff = BossUtility::WrapAngle(BossUtility::DirectionToRotateY(dir) - rotateY);
	float t = (std::min)(turnSpeed_ * FpsCounter::GetGameDeltaTime(), 1.0f);
	rotateY += diff * t;
}

void Boss::UpdateColor() {
	// 本番のモデルでは色を変えない
	if (!isTintColor_) { return; }

	Vector4 color = normalColor_;

	if (state_ == State::kFreeze) {
		// 砕かれた後は白っぽく
		color = isBreakFreeze_ ? breakColor_ : freezeColor_;
	} else if (phase_ == Phase::kSecond) {
		// 凍結の段階でだんだん凍った色に近づける（3段階、後で氷モデルに置き換える）
		float t = static_cast<float>(freezeGauge_.GetStage()) / 3.0f;
		color = BossUtility::Lerp(normalColor_, freezeColor_, t);
	}

	modelComponent_.materialData_->color = color;
}

Vector3 Boss::GetPlayerGroundPos() const {
	if (!player_) { return { 0.0f, groundHeight_, 0.0f }; }

	Vector3 pos = player_->GetPos();
	pos.y = groundHeight_;
	return pos;
}

Vector3 Boss::RandomStagePos() {
	// 円の中で偏らないように、半径は平方根を取る
	float radius = (std::max)(arenaRadius_ - arenaMargin_, 0.0f);
	float r = radius * std::sqrt(RandomRange(0.0f, 1.0f));
	float angle = RandomRange(0.0f, BossUtility::Pi() * 2.0f);
	return { arenaCenter_.x + std::sin(angle) * r, groundHeight_, arenaCenter_.z + std::cos(angle) * r };
}

void Boss::ClampToArena(Vector3& pos) const {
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

float Boss::RandomRange(float min, float max) {
	if (min > max) { std::swap(min, max); }
	std::uniform_real_distribution<float> dist(min, max);
	return dist(randomEngine_);
}

void Boss::FireBullet(const Vector3& position, const Vector3& direction) {
	EnemyBullet::Desc desc;
	desc.position = position;
	desc.direction = direction;
	desc.speed = shotSpeed_;
	desc.lifeTime = shotLifeTime_;
	desc.scale = shotScale_;
	desc.groundHeight = groundHeight_;
	desc.wallCenter = arenaCenter_;
	desc.wallRadius = arenaRadius_;

	gameObjectManager_->AddObject<EnemyBullet>(models_.bullet, player_, desc);
	GameSound::Play("handShot");
}

Vector3 Boss::GetMuzzlePos() const {
	// ボスの向きの前・右（右は前を時計回りに90度）
	float rotateY = modelComponent_.worldTransform_.transform_.rotate.y;
	Vector3 forward = { std::sin(rotateY), 0.0f, std::cos(rotateY) };
	Vector3 right = { std::cos(rotateY), 0.0f, -std::sin(rotateY) };
	const Vector3& pos = GetPos();
	return {
		pos.x + right.x * shotMuzzleOffset_.x + forward.x * shotMuzzleOffset_.z,
		pos.y + shotMuzzleOffset_.y,
		pos.z + right.z * shotMuzzleOffset_.x + forward.z * shotMuzzleOffset_.z,
	};
}

void Boss::RegisterParam() {
	int index = 0;

	// -- 体 --
	std::string subGroup = "Body";
	debugParame_.Register("MaxHP", maxHp_, index++, subGroup);
	debugParame_.Register("Scale", scale_, index++, subGroup);
	debugParame_.Register("BodyRadius", bodyRadius_, index++, subGroup);
	debugParame_.Register("GroundHeight", groundHeight_, index++, subGroup);
	debugParame_.Register("BasePos", basePos_, index++, subGroup);
	debugParame_.Register("ArenaCenter", arenaCenter_, index++, subGroup);
	debugParame_.Register("ArenaRadius", arenaRadius_, index++, subGroup);
	debugParame_.Register("ArenaMargin", arenaMargin_, index++, subGroup);
	debugParame_.Register("TurnSpeed", turnSpeed_, index++, subGroup);
	debugParame_.Register("BobAmplitude", bobAmplitude_, index++, subGroup);
	debugParame_.Register("BobSpeed", bobSpeed_, index++, subGroup);

	// -- 第1フェーズ・演出 --
	subGroup = "Phase";
	index = 0;
	debugParame_.Register("AppearanceTime", appearanceTime_, index++, subGroup);
	debugParame_.Register("FloatHeight", floatHeight_, index++, subGroup);
	debugParame_.Register("FloatAmplitude", floatAmplitude_, index++, subGroup);
	debugParame_.Register("FloatSpeed", floatSpeed_, index++, subGroup);
	debugParame_.Register("WanderDistance", wanderDistance_, index++, subGroup);
	debugParame_.Register("WanderSpeed", wanderSpeed_, index++, subGroup);
	debugParame_.Register("WanderAngle", wanderAngle_, index++, subGroup);
	debugParame_.Register("WanderInterval", wanderInterval_, index++, subGroup);
	debugParame_.Register("SecondPhaseMovieTime", secondPhaseMovieTime_, index++, subGroup);
	debugParame_.Register("DestroyTime", destroyTime_, index++, subGroup);

	// -- 暗転（第2フェーズ演出と死亡演出で同じ） --
	subGroup = "Fade";
	index = 0;
	debugParame_.Register("FadeOutTime", fadeOutTime_, index++, subGroup);
	debugParame_.Register("BlackHoldTime", blackHoldTime_, index++, subGroup);
	debugParame_.Register("FadeInTime", fadeInTime_, index++, subGroup);
	debugParame_.Register("SkipFadeTime", skipFadeTime_, index++, subGroup);

	// -- 死亡演出 --
	subGroup = "Death";
	index = 0;
	debugParame_.Register("SlowTimeScale", deathSlowTimeScale_, index++, subGroup);
	debugParame_.Register("SlowHoldTime", deathSlowHoldTime_, index++, subGroup);
	debugParame_.Register("ShakeTime", deathShakeTime_, index++, subGroup);
	debugParame_.Register("ShakeAmount", deathShakeAmount_, index++, subGroup);
	debugParame_.Register("BlastIntervalStart", deathBlastIntervalStart_, index++, subGroup);
	debugParame_.Register("BlastIntervalEnd", deathBlastIntervalEnd_, index++, subGroup);
	debugParame_.Register("BlastSpread", deathBlastSpread_, index++, subGroup);
	debugParame_.Register("SmallShake", deathSmallShake_, index++, subGroup);
	debugParame_.Register("BlastTime", deathBlastTime_, index++, subGroup);
	debugParame_.Register("BlastRadius", deathBlastRadius_, index++, subGroup);
	debugParame_.Register("FireTime", deathFireTime_, index++, subGroup);
	debugParame_.Register("BigShake", deathBigShake_, index++, subGroup);
	debugParame_.Register("BigShakeTime", deathBigShakeTime_, index++, subGroup);
	debugParame_.Register("FlashTime", deathFlashTime_, index++, subGroup);

	// -- 演出 --
	subGroup = "Movie";
	index = 0;
	debugParame_.Register("HandAppearanceHeight", handAppearanceHeight_, index++, subGroup);
	debugParame_.Register("SecondPhaseStartHeight", secondPhaseStartHeight_, index++, subGroup);
	debugParame_.Register("AttachDropHeight", attachDropHeight_, index++, subGroup);
	debugParame_.Register("AttachTime", attachTime_, index++, subGroup);
	debugParame_.Register("AttachWaitTime", attachWaitTime_, index++, subGroup);
	debugParame_.Register("LandHeight", landHeight_, index++, subGroup);
	debugParame_.Register("HandClosedWidth", handClosedWidth_, index++, subGroup);
	debugParame_.Register("OpenDelay", openDelay_, index++, subGroup);
	debugParame_.Register("OpenTime", openTime_, index++, subGroup);
	debugParame_.Register("RoarTime", roarTime_, index++, subGroup);
	debugParame_.Register("RoarAttackTime", roarAttackTime_, index++, subGroup);
	debugParame_.Register("RoarDecayPower", roarDecayPower_, index++, subGroup);
	debugParame_.Register("MovieRotateY", movieRotateY_, index++, subGroup);
	debugParame_.Register("AnnounceTime", announceTime_, index++, subGroup);
	debugParame_.Register("CameraReturnTime", cameraReturnTime_, index++, subGroup);
	debugParame_.Register("PhaseSlowTimeScale", phaseSlowTimeScale_, index++, subGroup);
	debugParame_.Register("PhaseSlowHoldTime", phaseSlowHoldTime_, index++, subGroup);

	// -- 待機・移動 --
	subGroup = "Move";
	index = 0;
	debugParame_.Register("FirstAttackDelay", firstAttackDelay_, index++, subGroup);
	debugParame_.Register("MoveRate", moveRate_, index++, subGroup);
	debugParame_.Register("MoveTime", moveTime_, index++, subGroup);
	debugParame_.Register("MoveKeepDistance", moveKeepDistance_, index++, subGroup);
	debugParame_.Register("AfterMoveInterval", afterMoveInterval_, index++, subGroup);

	// -- 突進斬り --
	subGroup = "Slash";
	index = 0;
	debugParame_.Register("WindupTime", slashWindupTime_, index++, subGroup);
	debugParame_.Register("TrackRatio", slashTrackRatio_, index++, subGroup);
	debugParame_.Register("Speed", slashSpeed_, index++, subGroup);
	debugParame_.Register("Distance", slashDistance_, index++, subGroup);
	debugParame_.Register("Width", slashWidth_, index++, subGroup);
	debugParame_.Register("RecoveryTime", slashRecoveryTime_, index++, subGroup);
	debugParame_.Register("Cooldown", slashCooldown_, index++, subGroup);

	// -- 連撃 --
	subGroup = "MultipleStrikes";
	index = 0;
	debugParame_.Register("StrikeCount", strikeCount_, index++, subGroup);
	debugParame_.Register("Interval", strikeInterval_, index++, subGroup);
	debugParame_.Register("RecoveryTime", strikeRecoveryTime_, index++, subGroup);
	debugParame_.Register("Cooldown", strikeCooldown_, index++, subGroup);

	// -- 射撃 --
	subGroup = "Shot";
	index = 0;
	debugParame_.Register("Count", shotCount_, index++, subGroup);
	debugParame_.Register("WindupTime", shotWindupTime_, index++, subGroup);
	debugParame_.Register("Interval", shotInterval_, index++, subGroup);
	debugParame_.Register("Speed", shotSpeed_, index++, subGroup);
	debugParame_.Register("MuzzleOffset", shotMuzzleOffset_, index++, subGroup);
	debugParame_.Register("Scale", shotScale_, index++, subGroup);
	debugParame_.Register("LifeTime", shotLifeTime_, index++, subGroup);
	debugParame_.Register("RecoveryTime", shotRecoveryTime_, index++, subGroup);
	debugParame_.Register("Cooldown", shotCooldown_, index++, subGroup);

	// -- 衝撃波 --
	subGroup = "ShockWave";
	index = 0;
	debugParame_.Register("Pos", shockWavePos_, index++, subGroup);
	debugParame_.Register("MoveTime", shockWaveMoveTime_, index++, subGroup);
	debugParame_.Register("WindupTime", shockWaveWindupTime_, index++, subGroup);
	debugParame_.Register("MaxRadius", shockWaveMaxRadius_, index++, subGroup);
	debugParame_.Register("Speed", shockWaveSpeed_, index++, subGroup);
	debugParame_.Register("Height", shockWaveHeight_, index++, subGroup);
	debugParame_.Register("RecoveryTime", shockWaveRecoveryTime_, index++, subGroup);
	debugParame_.Register("Cooldown", shockWaveCooldown_, index++, subGroup);
	debugParame_.Register("Shake", shockWaveShake_, index++, subGroup);

	// -- 3か所爆発 --
	subGroup = "ThreeExplosion";
	index = 0;
	debugParame_.Register("Count", explosionCount_, index++, subGroup);
	debugParame_.Register("WindupTime", explosionWindupTime_, index++, subGroup);
	debugParame_.Register("Radius", explosionRadius_, index++, subGroup);
	debugParame_.Register("Delay", explosionDelay_, index++, subGroup);
	debugParame_.Register("ActiveTime", explosionActiveTime_, index++, subGroup);
	debugParame_.Register("RecoveryTime", explosionRecoveryTime_, index++, subGroup);
	debugParame_.Register("Cooldown", explosionCooldown_, index++, subGroup);

	// -- 地雷 --
	subGroup = "Mine";
	index = 0;
	debugParame_.Register("Count", mineCount_, index++, subGroup);
	debugParame_.Register("WindupTime", mineWindupTime_, index++, subGroup);
	debugParame_.Register("RecoveryTime", mineRecoveryTime_, index++, subGroup);
	debugParame_.Register("Cooldown", mineCooldown_, index++, subGroup);
	debugParame_.Register("ThrowInterval", mineThrowInterval_, index++, subGroup);
	debugParame_.Register("ThrowHeight", mineThrowHeight_, index++, subGroup);

	debugParame_.Register("FlightTime", mineParam_.flightTime, index++, subGroup);
	debugParame_.Register("ArcHeight", mineParam_.arcHeight, index++, subGroup);
	debugParame_.Register("SpinSpeed", mineParam_.spinSpeed, index++, subGroup);
	debugParame_.Register("LandingMarkerRatio", mineParam_.landingMarkerRatio, index++, subGroup);
	debugParame_.Register("ArmTime", mineParam_.armTime, index++, subGroup);
	debugParame_.Register("TriggerRadius", mineParam_.triggerRadius, index++, subGroup);
	debugParame_.Register("FuseTime", mineParam_.fuseTime, index++, subGroup);
	debugParame_.Register("ExplosionRadius", mineParam_.explosionRadius, index++, subGroup);
	debugParame_.Register("ExplosionActiveTime", mineParam_.explosionActiveTime, index++, subGroup);
	debugParame_.Register("LifeTime", mineParam_.lifeTime, index++, subGroup);
	debugParame_.Register("Scale", mineParam_.scale, index++, subGroup);

	// -- 柱落とし --
	subGroup = "PillarRain";
	index = 0;
	debugParame_.Register("WaitTime", pillarRainWaitTime_, index++, subGroup);
	debugParame_.Register("RecoveryTime", pillarRecoveryTime_, index++, subGroup);
	debugParame_.Register("Cooldown", pillarCooldown_, index++, subGroup);

	// -- 槍投げ --
	subGroup = "PillarThrow";
	index = 0;
	debugParame_.Register("Rate", pillarThrowRate_, index++, subGroup);
	debugParame_.Register("Count", pillarThrowCount_, index++, subGroup);
	debugParame_.Register("PullTime", pillarPullTime_, index++, subGroup);
	debugParame_.Register("HoldHeight", pillarHoldHeight_, index++, subGroup);
	debugParame_.Register("HoldSpacing", pillarHoldSpacing_, index++, subGroup);
	debugParame_.Register("AimTime", pillarAimTime_, index++, subGroup);
	debugParame_.Register("Speed", pillarThrowSpeed_, index++, subGroup);
	debugParame_.Register("LaunchHeight", pillarLaunchHeight_, index++, subGroup);
	debugParame_.Register("LaunchForward", pillarLaunchForward_, index++, subGroup);
	debugParame_.Register("LaunchMoveTime", pillarLaunchMoveTime_, index++, subGroup);
	debugParame_.Register("PullBackTime", pillarPullBackTime_, index++, subGroup);
	debugParame_.Register("PullBackDistance", pillarPullBackDistance_, index++, subGroup);
	debugParame_.Register("LineWidth", pillarThrowLineWidth_, index++, subGroup);
	debugParame_.Register("LineLength", pillarThrowLineLength_, index++, subGroup);
	debugParame_.Register("RecoveryTime", pillarThrowRecoveryTime_, index++, subGroup);
	debugParame_.Register("Cooldown", pillarThrowCooldown_, index++, subGroup);

	// -- 凍結 --
	subGroup = "Freeze";
	index = 0;
	debugParame_.Register("FreezeDuration", freezeDuration_, index++, subGroup);
	debugParame_.Register("BreakFreezeTime", breakFreezeTime_, index++, subGroup);
	debugParame_.Register("BreakFreezeDamage", breakFreezeDamage_, index++, subGroup);
	debugParame_.Register("AfterFreezeInterval", afterFreezeInterval_, index++, subGroup);
	debugParame_.Register("BulletDamage", bulletDamage_, index++, subGroup);
	FreezeGauge::RegisterParam(debugParame_, freezeParam_, "Freeze/Gauge");

	// -- 凍結の氷 --
	subGroup = "Shatter";
	index = 0;
	debugParame_.Register("Damage", shatterDamage_, index++, subGroup);
	debugParame_.Register("Radius", shatterRadius_, index++, subGroup);
	debugParame_.Register("ShowTime", shatterShowTime_, index++, subGroup);
	debugParame_.Register("FadeTime", shatterFadeTime_, index++, subGroup);
	debugParame_.Register("ThawFadeTime", thawFadeTime_, index++, subGroup);
	debugParame_.Register("StageIceFadeTime", stageIceFadeTime_, index++, subGroup);
	debugParame_.Register("SinkDepth", shatterSinkDepth_, index++, subGroup);

	// -- 見た目 --
	subGroup = "Color";
	index = 0;
	debugParame_.Register("TintColor", isTintColor_, index++, subGroup);
	debugParame_.Register("Normal", normalColor_, index++, subGroup);
	debugParame_.Register("Freeze", freezeColor_, index++, subGroup);
	debugParame_.Register("Break", breakColor_, index++, subGroup);

	debugParame_.Apply();
}

void Boss::UpdateIce(float deltaTime) {
	const Transform& bossTransform = modelComponent_.worldTransform_.transform_;

	// -- 段階1・2の氷：第2フェーズの凍結ゲージに合わせてじわっと出たり消えたりする --
	bool canShowStageIce = (phase_ == Phase::kSecond) && (state_ == State::kIdle || state_ == State::kAttack || state_ == State::kMove);
	int stage = freezeGauge_.GetStage();
	float ice1Target = (canShowStageIce && stage == 1) ? 1.0f : 0.0f;
	float ice2Target = (canShowStageIce && stage >= 2) ? 1.0f : 0.0f;
	float step = (stageIceFadeTime_ > 0.0f) ? deltaTime / stageIceFadeTime_ : 1.0f;
	auto approach = [step](float value, float target) {
		return (value < target) ? (std::min)(value + step, target) : (std::max)(value - step, target);
	};
	ice1Visibility_ = approach(ice1Visibility_, ice1Target);
	ice2Visibility_ = approach(ice2Visibility_, ice2Target);

	// ボスと同じ位置・回転で、見え具合に合わせて大きさを変える（0から出てきて、0へ縮んで消える）
	if (ice1Component_) {
		ice1Component_->worldTransform_.transform_ = bossTransform;
		ice1Component_->worldTransform_.transform_.scale = bossTransform.scale * BossUtility::EaseOutCubic(ice1Visibility_);
		ice1Component_->Update();
	}
	if (ice2Component_) {
		ice2Component_->worldTransform_.transform_ = bossTransform;
		ice2Component_->worldTransform_.transform_.scale = bossTransform.scale * BossUtility::EaseOutCubic(ice2Visibility_);
		ice2Component_->Update();
	}

	// -- 凍結時の氷 --
	if (frozenIce_ && isFrozenIceVisible_) {
		// 凍っている間だけボスにくっつける（砕けた後・解けた後はその場に残る）
		if (state_ == State::kFreeze && !isFrozenIceBroken_) {
			frozenIce_->worldTransform_.transform_ = bossTransform;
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
				float sink = shatterSinkDepth_ * t;
				iceTransform.translate.y = frozenIceLeaveTransform_.translate.y - sink;
				frozenIce_->SetGroundHeight(groundHeight_ - sink);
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

void Boss::DrawIce() {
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

void Boss::DrawDebugGui() {
#ifdef USE_IMGUI
	const char* stateNames[] = { "Appearance", "Idle", "Attack", "Move", "Freeze", "SecondPhaseMovie", "Destroy" };
	const char* attackNames[] = { "Slash", "MultipleStrikes", "Shot", "ShockWave", "ThreeExplosion", "Mine", "PillarRain", "PillarThrow" };

	ImGui::Begin("Boss");
	ImGui::Text("Phase : %s", (phase_ == Phase::kFirst) ? "First" : "Second");
	ImGui::Text("State : %s", stateNames[static_cast<int>(state_)]);
	ImGui::Text("HP : %.1f", hp_);
	ImGui::Text("Freeze : %.1f (Stage %d)", freezeGauge_.GetValue(), freezeGauge_.GetStage());

	// ムービーの総時間（それぞれの段階の時間を足したもの。変える時は Movie と Fade の値をいじる）
	if (ImGui::TreeNode("MovieTime")) {
		float openTotal = openDelay_ + openTime_ + announceTime_ + cameraReturnTime_;
		float appearanceTotal = appearanceTime_ + openTotal;
		float secondTotal = secondPhaseMovieTime_ + attachTime_ + attachWaitTime_ + openTotal;
		float slowTotal = phaseSlowHoldTime_ + fadeOutTime_;
		ImGui::Text("Appearance : %.2f s", appearanceTotal);
		ImGui::Text("SecondPhase : %.2f s (+ Slow & FadeOut %.2f s)", secondTotal, slowTotal);
		ImGui::Text("  Descend %.2f / Attach %.2f / Wait %.2f", secondPhaseMovieTime_, attachTime_, attachWaitTime_);
		ImGui::Text("  OpenDelay %.2f / Open %.2f / Announce %.2f / Return %.2f", openDelay_, openTime_, announceTime_, cameraReturnTime_);
		ImGui::Text("Roar (Name) : %.2f s", roarTime_);
		ImGui::TreePop();
	}

	// 最初からやり直す（第1フェーズから・第2フェーズから）
	if (ImGui::Button("StartFromFirstPhase")) {
		restartRequest_ = 1;
	}
	ImGui::SameLine();
	if (ImGui::Button("StartFromSecondPhase")) {
		restartRequest_ = 2;
	}

	// 突進ができるまでの確認用
	if (phase_ == Phase::kSecond) {
		if (ImGui::Button("Freeze")) { EnterFreeze(); }
		ImGui::SameLine();
		if (ImGui::Button("BreakFreeze")) { BreakFreeze(); }

		// 攻撃を指定して出す
		static int attackType = 0;
		ImGui::Combo("Attack", &attackType, attackNames, IM_ARRAYSIZE(attackNames));
		if (state_ == State::kIdle && ImGui::Button("StartAttack")) {
			StartAttack(static_cast<BossAttackType>(attackType));
		}
	}

	// 手
	handController_->DrawDebugGui();

	ImGui::End();
#endif
}
