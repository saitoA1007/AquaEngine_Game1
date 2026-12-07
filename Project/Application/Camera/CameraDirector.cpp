#include "pch.h"
#include "CameraDirector.h"
#include "FPSCounter.h"

#include "Application/Player/Player.h"
#include "Application/Boss/Boss.h"
#include "Application/Boss/BossUtility.h"
#include "Application/Boss/Pillar/PillarManager.h"
#include "Application/Common/GamePause.h"
#include "Application/Camera/CameraShake.h"

#include <cmath>
#include <algorithm>
#include <vector>

using namespace GameEngine;

CameraDirector::CameraDirector(const Player* player, const Boss* boss, GameEngine::PostEffectManager* postEffectManager) {
	player_ = player;
	boss_ = boss;

	postEffectManager_ = postEffectManager;

	// 調整用の値を登録
	RegisterParam();
}

void CameraDirector::Update(GameEngine::Camera* camera) {
	if (!camera || !player_ || !boss_) { return; }
	debugParame_.ApplyIfDirty();

	// スロー中も止まらないように実時間で動かす
	float deltaTime = FpsCounter::GetDeltaTime();

	// プレイヤーと敵が全員写るように、見る位置と距離を決める
	UpdateFraming(deltaTime, camera->transform_.rotate);

	// 追従カメラに突進のズームを足す
	Pose follow = { camera->transform_.translate, camera->transform_.rotate };
	Pose pose = ApplyRush(follow, deltaTime);

	// 演出カメラを混ぜる
	UpdateMovieWeight(deltaTime);
	if (movieWeight_ > 0.0f) {
		pose = LerpPose(pose, CalcMoviePose(), movieWeight_);
	}

	// 雄たけび（カメラの揺れと画面のぼかし）
	ApplyRoarShake(pose);
	UpdateRoarBlur();

	// 衝撃などの揺れ（一時停止中は止める）
	if (!GamePause::IsPaused()) {
		pose.translate += CameraShake::Update(deltaTime);
	}

	camera->transform_.translate = pose.translate;
	camera->transform_.rotate = pose.rotate;
}

void CameraDirector::UpdateFraming(float deltaTime, const Vector3& rotate) {
	const Vector3& playerPos = player_->GetPos();

	// プレイヤーを囲む箱（xzだけ）
	float minX = playerPos.x - playerBoxSize_;
	float maxX = playerPos.x + playerBoxSize_;
	float minZ = playerPos.z - playerBoxSize_;
	float maxZ = playerPos.z + playerBoxSize_;

	// 敵を集める
	std::vector<Vector3> enemies;
	boss_->GetCameraTargets(enemies);

	// 敵がいれば、敵全員を囲む箱を作って、プレイヤーの箱と合わせた箱にする
	if (!enemies.empty()) {
		float enemyMinX = enemies[0].x - enemyBoxSize_;
		float enemyMaxX = enemies[0].x + enemyBoxSize_;
		float enemyMinZ = enemies[0].z - enemyBoxSize_;
		float enemyMaxZ = enemies[0].z + enemyBoxSize_;
		for (const Vector3& enemy : enemies) {
			enemyMinX = (std::min)(enemyMinX, enemy.x - enemyBoxSize_);
			enemyMaxX = (std::max)(enemyMaxX, enemy.x + enemyBoxSize_);
			enemyMinZ = (std::min)(enemyMinZ, enemy.z - enemyBoxSize_);
			enemyMaxZ = (std::max)(enemyMaxZ, enemy.z + enemyBoxSize_);
		}

		minX = (std::min)(minX, enemyMinX);
		maxX = (std::max)(maxX, enemyMaxX);
		minZ = (std::min)(minZ, enemyMinZ);
		maxZ = (std::max)(maxZ, enemyMaxZ);
	}

	// 凍った柱も写す（凍っていない柱は入れない。突進中は入れない）
	if (isIncludeFrozenPillars_ && pillarManager_ && !player_->IsRushing()) {
		for (const IcePillar* pillar : pillarManager_->GetPillars()) {
			if (!pillar->IsFrozen()) { continue; }
			const Vector3& pillarPos = pillar->GetGroundPos();
			minX = (std::min)(minX, pillarPos.x - pillarBoxSize_);
			maxX = (std::max)(maxX, pillarPos.x + pillarBoxSize_);
			minZ = (std::min)(minZ, pillarPos.z - pillarBoxSize_);
			maxZ = (std::max)(maxZ, pillarPos.z + pillarBoxSize_);
		}
	}

	// 余白を足す
	minX -= frameMargin_;
	maxX += frameMargin_;
	minZ -= frameMargin_;
	maxZ += frameMargin_;

	// 箱の真ん中を注視点にする（高さはプレイヤーに合わせる）
	Vector3 center = { (minX + maxX) * 0.5f, playerPos.y, (minZ + maxZ) * 0.5f };

	// -- 箱の角が全部画面に入る距離を求める --
	float bottom = playerPos.y;
	float top = playerPos.y + frameBoxHeight_;
	float distance = CalcFitDistance(center, minX, maxX, minZ, maxZ, bottom, top, rotate);
	distance = (std::max)(distance, frameMinDistance_);
	distance = (std::min)(distance, frameMaxDistance_);

	// 最初はそのまま、あとはだんだん追いつく
	if (isFirstFrame_) {
		frameCenter_ = center;
		frameDistance_ = distance;
		return;
	}
	frameCenter_.x = Approach(frameCenter_.x, center.x, frameSpeed_, deltaTime);
	frameCenter_.y = Approach(frameCenter_.y, center.y, frameSpeed_, deltaTime);
	frameCenter_.z = Approach(frameCenter_.z, center.z, frameSpeed_, deltaTime);
	frameDistance_ = Approach(frameDistance_, distance, frameSpeed_, deltaTime);
}

float CameraDirector::CalcFitDistance(const Vector3& center, float minX, float maxX, float minZ, float maxZ, float bottom, float top, const Vector3& rotate) const {
	Vector3 forward;
	Vector3 right;
	Vector3 up;
	CalcAxes(rotate, forward, right, up);
	// 画面の端の傾き（中心から1進むと、どれだけ横・縦に広がるか）
	float tanY = std::tan(fovY_ * 0.5f);
	float tanX = tanY * aspectRatio_;

	// 箱の角（下の4つと上の4つ）
	Vector3 corners[8] = {
		{ minX, bottom, minZ }, { maxX, bottom, minZ }, { minX, bottom, maxZ }, { maxX, bottom, maxZ },
		{ minX, top, minZ },    { maxX, top, minZ },    { minX, top, maxZ },    { maxX, top, maxZ },
	};

	float distance = 0.0f;
	for (const Vector3& corner : corners) {
		// 注視点から見た角の位置
		Vector3 diff = { corner.x - center.x, corner.y - center.y, corner.z - center.z };
		// カメラから見て、横・縦・奥にどれだけずれているか
		float x = diff.x * right.x + diff.y * right.y + diff.z * right.z;
		float y = diff.x * up.x + diff.y * up.y + diff.z * up.z;
		float z = diff.x * forward.x + diff.y * forward.y + diff.z * forward.z;

		// カメラが注視点から distance 下がると、角の奥行きは z + distance になる
		// 横： |x| <= tanX * (z + distance) になる distance
		float needX = std::abs(x) / tanX - z;
		// 縦： |y| <= tanY * (z + distance) になる distance
		float needY = std::abs(y) / tanY - z;

		distance = (std::max)(distance, needX);
		distance = (std::max)(distance, needY);
	}
	return distance;
}

void CameraDirector::CalcAxes(const Vector3& rotate, Vector3& forward, Vector3& right, Vector3& up) {
	float pitch = rotate.x;
	float yaw = rotate.y;
	// 前（下を向くとyがマイナス）
	forward = { std::sin(yaw) * std::cos(pitch), -std::sin(pitch), std::cos(yaw) * std::cos(pitch) };
	// 右（水平）
	right = { std::cos(yaw), 0.0f, -std::sin(yaw) };
	// 上
	up = { std::sin(yaw) * std::sin(pitch), std::cos(pitch), std::cos(yaw) * std::sin(pitch) };
}

CameraDirector::Pose CameraDirector::ApplyRush(const Pose& follow, float deltaTime) {
	// スロー中か（ボスの第2フェーズ演出のスローも含める）
	bool isHitStop = player_->IsHitStop() || boss_->IsControllingTimeScale();

	// 今の突進の段階で目標を決める
	float targetScale = 1.0f;
	float targetFocus = 0.0f;
	float speed = rushReturnSpeed_;
	if (player_->IsRushWindup()) {
		// 溜め中は少し引く
		targetScale = rushPullBackScale_;
		speed = rushPullBackSpeed_;
	} else if (player_->IsRushDash() || isHitStop) {
		// 突っ込みに合わせて寄って、スローが終わるまでそのまま
		targetScale = rushZoomScale_;
		targetFocus = 1.0f;
		speed = rushZoomSpeed_;
	}
	rushDistanceScale_ = Approach(rushDistanceScale_, targetScale, speed, deltaTime);
	rushFocusWeight_ = Approach(rushFocusWeight_, targetFocus, speed, deltaTime);

	// 突進の時に見る位置（プレイヤーと相手の間）
	const Vector3& playerPos = player_->GetPos();
	Vector3 rushPoint = BossUtility::Lerp(playerPos, player_->GetRushFocusPos(), rushFocusRatio_);
	rushPoint.y = playerPos.y;

	// 普段は全員を写す位置、突進の時は突進の位置を見る
	Vector3 focus = BossUtility::Lerp(frameCenter_, rushPoint, rushFocusWeight_);

	// 全員を写す距離に、突進の伸び縮みを掛ける
	float distance = frameDistance_ * rushDistanceScale_;

	// -- 柱から柱へ飛んでいる間は、プレイヤーに寄ってなめらかに追いかける --
	bool isChainDash = player_->IsChainDash();
	if (isChainDash && chainShotWeight_ <= 0.001f) {
		// 今見ている位置から追いかけ始める
		chainFocus_ = focus;
	}
	if (isChainDash) {
		chainFocus_.x = Approach(chainFocus_.x, playerPos.x, chainFollowSpeed_, deltaTime);
		chainFocus_.y = Approach(chainFocus_.y, playerPos.y, chainFollowSpeed_, deltaTime);
		chainFocus_.z = Approach(chainFocus_.z, playerPos.z, chainFollowSpeed_, deltaTime);
	}
	chainShotWeight_ = Approach(chainShotWeight_, isChainDash ? 1.0f : 0.0f, chainBlendSpeed_, deltaTime);
	if (chainShotWeight_ > 0.001f) {
		focus = BossUtility::Lerp(focus, chainFocus_, chainShotWeight_);
		distance = BossUtility::Lerp(distance, chainDistance_, chainShotWeight_);
	}

	// -- 最後の相手へ飛ぶ間は、普段のアングルのままプレイヤーと相手が入るまで少し引く --
	bool isFinalDash = player_->IsChainFinalDash();
	if (isFinalDash && player_->GetFinalDashCount() != latchedFinalDashCount_) {
		// 飛び始めた瞬間に引く画角を決める
		latchedFinalDashCount_ = player_->GetFinalDashCount();
		LatchFinalPull(follow.rotate);
	}
	finalPullWeight_ = Approach(finalPullWeight_, isFinalDash ? 1.0f : 0.0f, finalPullSpeed_, deltaTime);
	if (finalPullWeight_ > 0.001f) {
		focus = BossUtility::Lerp(focus, finalPullCenter_, finalPullWeight_);
		distance = BossUtility::Lerp(distance, finalPullDistance_, finalPullWeight_);
	}

	// -- 砕いた瞬間からは、斜め横のアングルに切り替えて相手へ寄る --
	Vector3 rotate = follow.rotate;
	bool isBreakFocus = player_->IsBreakFocus();
	if (isBreakFocus && !wasBreakFocus_) {
		// 砕いた瞬間にカットを決める
		LatchBreakShot(follow.rotate, distance);
		breakTimer_ = 0.0f;
	}
	wasBreakFocus_ = isBreakFocus;
	if (isBreakFocus) {
		// 決めた時間でカットに切り替える（一時停止中は止めて、角度を見比べられるようにする）
		if (!GamePause::IsPaused()) {
			breakTimer_ += deltaTime;
			float blendTime = (std::max)(finalAngleBlendTime_, 0.001f);
			finalFocusWeight_ = (std::min)(finalFocusWeight_ + deltaTime / blendTime, 1.0f);
		}
	} else {
		// 終わったら元のカメラへ戻る
		finalFocusWeight_ = Approach(finalFocusWeight_, 0.0f, finalReturnSpeed_, deltaTime);
	}
	if (finalFocusWeight_ > 0.001f) {
		// 最初に一気に寄って、最後はゆっくり止まる
		float zoomTime = (std::max)(breakZoomTime_, 0.001f);
		float zoom = BossUtility::EaseOutCubic(BossUtility::Clamp01(breakTimer_ / zoomTime));
		const BreakShotParam& breakParam = GetBreakParam();
		float breakDistance = BossUtility::Lerp(breakStartDistance_, breakParam.minDistance, zoom);
		// プレイヤーと相手の間を見る（相手寄りにすると、プレイヤーが左手前・相手が右奥に収まる）
		Vector3 breakFocus = BossUtility::Lerp(player_->GetPos(), finalShotTargetPos_, breakParam.focusRatio);
		breakFocus.y += breakParam.focusOffsetY;

		focus = BossUtility::Lerp(focus, breakFocus, finalFocusWeight_);
		distance = BossUtility::Lerp(distance, breakDistance, finalFocusWeight_);
		// 角度は毎フレーム今の値から求める（エディタで変えるとすぐ反映される）
		Vector3 breakRotate = CalcBreakRotate(follow.rotate);
		// 角度は近い方から回す
		rotate.x = follow.rotate.x + BossUtility::WrapAngle(breakRotate.x - follow.rotate.x) * finalFocusWeight_;
		rotate.y = follow.rotate.y + BossUtility::WrapAngle(breakRotate.y - follow.rotate.y) * finalFocusWeight_;
	}

	// カメラの向き
	Vector3 forward;
	Vector3 right;
	Vector3 up;
	CalcAxes(rotate, forward, right, up);

	// 視線がちょうど注視点を通るように、注視点から視線の逆へ下がった位置に置く
	Pose result = follow;
	result.rotate = rotate;
	result.translate = {
		focus.x - forward.x * distance,
		focus.y - forward.y * distance,
		focus.z - forward.z * distance
	};
	return result;
}

void CameraDirector::LatchFinalPull(const Vector3& rotate) {
	const Vector3& playerPos = player_->GetPos();
	const Vector3& targetPos = player_->GetRushFocusPos();

	// 飛ぶ方向（砕いた時のアングルに使う）
	finalDashDir_ = BossUtility::DirectionXZ(playerPos, targetPos);

	// プレイヤーと相手が入る箱
	float minX = (std::min)(playerPos.x, targetPos.x) - finalFrameMargin_;
	float maxX = (std::max)(playerPos.x, targetPos.x) + finalFrameMargin_;
	float minZ = (std::min)(playerPos.z, targetPos.z) - finalFrameMargin_;
	float maxZ = (std::max)(playerPos.z, targetPos.z) + finalFrameMargin_;
	float bottom = (std::min)(playerPos.y, targetPos.y) - finalFrameMargin_;
	float top = (std::max)(playerPos.y, targetPos.y) + finalFrameMargin_;
	finalPullCenter_ = { (minX + maxX) * 0.5f, (bottom + top) * 0.5f, (minZ + maxZ) * 0.5f };
	float fitDistance = CalcFitDistance(finalPullCenter_, minX, maxX, minZ, maxZ, bottom, top, rotate);
	finalPullDistance_ = fitDistance * finalPullBackScale_;
}

Vector3 CameraDirector::CalcBreakRotate(const Vector3& followRotate) const {
	const BreakShotParam& breakParam = GetBreakParam();
	float degToRad = BossUtility::Pi() / 180.0f;
	float dashYaw = BossUtility::DirectionToRotateY(finalDashDir_);
	// 飛んできた方向から左へ回した向きで見る（相手が画面の右奥、プレイヤーが左手前になる）
	float yaw = followRotate.y + BossUtility::WrapAngle(dashYaw - breakParam.yawAngle * degToRad - followRotate.y);
	return { breakParam.pitch * degToRad, yaw, followRotate.z };
}

const CameraDirector::BreakShotParam& CameraDirector::GetBreakParam() const {
	return player_->IsBreakTargetBoss() ? breakBoss_ : breakHand_;
}

void CameraDirector::LatchBreakShot([[maybe_unused]] const Vector3& rotate, float currentDistance) {
	// 砕いた相手を見て、今の距離から寄っていく
	finalShotTargetPos_ = player_->GetRushFocusPos();
	breakStartDistance_ = currentDistance;
}

void CameraDirector::ResetForMovie() {
	// 突進のズーム・寄り・引きを全部やめる
	rushDistanceScale_ = 1.0f;
	finalPullWeight_ = 0.0f;
	finalFocusWeight_ = 0.0f;
	chainShotWeight_ = 0.0f;
	rushFocusWeight_ = 0.0f;
	wasBreakFocus_ = false;
	// 最初のフレームと同じように、追従の位置と演出カメラをすぐに合わせる
	isFirstFrame_ = true;
}

bool CameraDirector::IsRushCameraActive() const {
	// どれか1つでもまだ混ざっていたら、演出中
	if (finalFocusWeight_ > controlLockThreshold_) { return true; }
	if (finalPullWeight_ > controlLockThreshold_) { return true; }
	if (chainShotWeight_ > controlLockThreshold_) { return true; }
	if (rushFocusWeight_ > controlLockThreshold_) { return true; }
	return false;
}

CameraDirector::Pose CameraDirector::CalcMoviePose() const {
	// 見る相手の足元から見上げる
	Vector3 target = boss_->GetMovieLookTarget();
	Vector3 anchor = { target.x, boss_->GetGroundHeight(), target.z };

	// 手が開くのに合わせて少し引く（最初に一気に動いて、最後はゆっくり止まる）
	float openRate = BossUtility::EaseOutExpo(boss_->GetMovieOpenProgress());
	Vector3 offset = BossUtility::Lerp(movieCameraOffset_, movieCameraOffsetOpen_, openRate);
	// 死亡演出は専用の位置から見る
	if (boss_->IsDeathMovie()) {
		offset = deathCameraOffset_;
	}

	Pose pose;
	pose.translate = {
		anchor.x + offset.x,
		anchor.y + offset.y,
		anchor.z + offset.z
	};
	pose.rotate = LookAtRotate(pose.translate, target);
	return pose;
}

void CameraDirector::UpdateMovieWeight(float deltaTime) {
	Boss::MovieStep step = boss_->GetMovieStep();

	switch (step) {
	case Boss::MovieStep::kDescend:
	case Boss::MovieStep::kAttach:
	case Boss::MovieStep::kOpen:
	case Boss::MovieStep::kAnnounce:
		// 始まりはいきなり演出カメラ、途中からはだんだん切り替える
		if (isFirstFrame_) {
			movieWeight_ = 1.0f;
		} else {
			float add = (movieBlendInTime_ > 0.0f) ? deltaTime / movieBlendInTime_ : 1.0f;
			movieWeight_ = (std::min)(movieWeight_ + add, 1.0f);
		}
		break;

	case Boss::MovieStep::kDeathShake:
	case Boss::MovieStep::kDeathBlast:
	{
		// 暗転して切り替えた時はいきなり演出カメラ、途中からはだんだん切り替える
		if (isFirstFrame_) {
			movieWeight_ = 1.0f;
		} else {
			float add = (deathBlendInTime_ > 0.0f) ? deltaTime / deathBlendInTime_ : 1.0f;
			movieWeight_ = (std::min)(movieWeight_ + add, 1.0f);
		}
		break;
	}

	case Boss::MovieStep::kCameraReturn:
		// 元の視点へだんだん戻す
		movieWeight_ = (std::min)(movieWeight_, 1.0f - EaseInOut(boss_->GetMovieStepProgress()));
		break;

	default:
		// 演出してない・スロー中は追従カメラ
		movieWeight_ = 0.0f;
		break;
	}

	isFirstFrame_ = false;
}

void CameraDirector::ApplyRoarShake(Pose& pose) {
	float roar = boss_->GetRoarRate();
	if (roar <= 0.0f) { return; }

	// 毎フレームばらばらにずらす
	std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
	float amount = roarShakeAmount_ * roar;
	pose.translate.x += dist(randomEngine_) * amount;
	pose.translate.y += dist(randomEngine_) * amount;
	pose.translate.z += dist(randomEngine_) * amount;
}

void CameraDirector::UpdateRoarBlur() {
	if (!postEffectManager_) { return; }

	// 画面のぼかしのノードを探す（無ければぼかさない）
	IPostEffect* blurVertical = postEffectManager_->GetPostEffect<IPostEffect>(screenBlurVerticalName_);
	IPostEffect* blurHorizontal = postEffectManager_->GetPostEffect<IPostEffect>(screenBlurHorizontalName_);
	if (!blurVertical || !blurHorizontal) { return; }

	float roar = boss_->GetRoarRate();
	// 雄たけびのぼかしと、結果の画面のぼかしの強い方を使う
	float strength = (std::max)(roarBlurStrength_ * roar, resultBlurStrength_ * resultBlurRate_);
	bool isActive = strength > 0.0f;
	blurVertical->SetIsActive(isActive);
	blurHorizontal->SetIsActive(isActive);
	if (!isActive) { return; }

	// ぼかしの強さ（標準偏差）を変える。エンジンに専用の関数が無いので、読み込みの関数で渡す
	nlohmann::json params = { { "sd", strength } };
	blurVertical->LoadParams(params);
	blurHorizontal->LoadParams(params);
}

Vector3 CameraDirector::LookAtRotate(const Vector3& from, const Vector3& to) {
	Vector3 diff = { to.x - from.x, to.y - from.y, to.z - from.z };
	float horizontal = std::sqrt(diff.x * diff.x + diff.z * diff.z);
	// 下を向くとプラス
	return { std::atan2(-diff.y, horizontal), std::atan2(diff.x, diff.z), 0.0f };
}

CameraDirector::Pose CameraDirector::LerpPose(const Pose& a, const Pose& b, float t) {
	Pose result;
	result.translate = BossUtility::Lerp(a.translate, b.translate, t);
	// 角度は近い方から回す
	result.rotate.x = a.rotate.x + BossUtility::WrapAngle(b.rotate.x - a.rotate.x) * t;
	result.rotate.y = a.rotate.y + BossUtility::WrapAngle(b.rotate.y - a.rotate.y) * t;
	result.rotate.z = a.rotate.z + BossUtility::WrapAngle(b.rotate.z - a.rotate.z) * t;
	return result;
}

float CameraDirector::EaseInOut(float t) {
	float c = BossUtility::Clamp01(t);
	return c * c * (3.0f - 2.0f * c);
}

float CameraDirector::Approach(float value, float target, float speed, float deltaTime) {
	float t = 1.0f - std::exp(-speed * deltaTime);
	return BossUtility::Lerp(value, target, t);
}

void CameraDirector::RegisterParam() {
	int index = 0;

	// -- 突進 --
	std::string subGroup = "Rush";
	debugParame_.Register("PullBackScale", rushPullBackScale_, index++, subGroup);
	debugParame_.Register("ZoomScale", rushZoomScale_, index++, subGroup);
	debugParame_.Register("FocusRatio", rushFocusRatio_, index++, subGroup);
	debugParame_.Register("PullBackSpeed", rushPullBackSpeed_, index++, subGroup);
	debugParame_.Register("ZoomSpeed", rushZoomSpeed_, index++, subGroup);
	debugParame_.Register("ReturnSpeed", rushReturnSpeed_, index++, subGroup);
	debugParame_.Register("FinalFrameMargin", finalFrameMargin_, index++, subGroup);
	debugParame_.Register("FinalReturnSpeed", finalReturnSpeed_, index++, subGroup);
	debugParame_.Register("FinalPullBackScale", finalPullBackScale_, index++, subGroup);
	debugParame_.Register("FinalAngleBlendTime", finalAngleBlendTime_, index++, subGroup);
	debugParame_.Register("FinalPullSpeed", finalPullSpeed_, index++, subGroup);
	debugParame_.Register("BreakZoomTime", breakZoomTime_, index++, subGroup);
	debugParame_.Register("ChainDistance", chainDistance_, index++, subGroup);
	debugParame_.Register("ChainFollowSpeed", chainFollowSpeed_, index++, subGroup);
	debugParame_.Register("ChainBlendSpeed", chainBlendSpeed_, index++, subGroup);
	debugParame_.Register("ControlLockThreshold", controlLockThreshold_, index++, subGroup);

	// -- 砕いた時のカット（手とボスで分ける） --
	subGroup = "BreakHand";
	index = 0;
	debugParame_.Register("MinDistance", breakHand_.minDistance, index++, subGroup);
	debugParame_.Register("Pitch", breakHand_.pitch, index++, subGroup);
	debugParame_.Register("YawAngle", breakHand_.yawAngle, index++, subGroup);
	debugParame_.Register("FocusOffsetY", breakHand_.focusOffsetY, index++, subGroup);
	debugParame_.Register("FocusRatio", breakHand_.focusRatio, index++, subGroup);

	subGroup = "BreakBoss";
	index = 0;
	debugParame_.Register("MinDistance", breakBoss_.minDistance, index++, subGroup);
	debugParame_.Register("Pitch", breakBoss_.pitch, index++, subGroup);
	debugParame_.Register("YawAngle", breakBoss_.yawAngle, index++, subGroup);
	debugParame_.Register("FocusOffsetY", breakBoss_.focusOffsetY, index++, subGroup);
	debugParame_.Register("FocusRatio", breakBoss_.focusRatio, index++, subGroup);

	// -- 全員を写す --
	subGroup = "Framing";
	index = 0;
	debugParame_.Register("Margin", frameMargin_, index++, subGroup);
	debugParame_.Register("PlayerBoxSize", playerBoxSize_, index++, subGroup);
	debugParame_.Register("EnemyBoxSize", enemyBoxSize_, index++, subGroup);
	debugParame_.Register("PillarBoxSize", pillarBoxSize_, index++, subGroup);
	debugParame_.Register("IncludeFrozenPillars", isIncludeFrozenPillars_, index++, subGroup);
	debugParame_.Register("BoxHeight", frameBoxHeight_, index++, subGroup);
	debugParame_.Register("MinDistance", frameMinDistance_, index++, subGroup);
	debugParame_.Register("MaxDistance", frameMaxDistance_, index++, subGroup);
	debugParame_.Register("FovY", fovY_, index++, subGroup);
	debugParame_.Register("AspectRatio", aspectRatio_, index++, subGroup);
	debugParame_.Register("Speed", frameSpeed_, index++, subGroup);

	// -- 演出 --
	subGroup = "Movie";
	index = 0;
	debugParame_.Register("CameraOffset", movieCameraOffset_, index++, subGroup);
	debugParame_.Register("CameraOffsetOpen", movieCameraOffsetOpen_, index++, subGroup);
	debugParame_.Register("BlendInTime", movieBlendInTime_, index++, subGroup);
	debugParame_.Register("RoarShakeAmount", roarShakeAmount_, index++, subGroup);
	debugParame_.Register("RoarBlurStrength", roarBlurStrength_, index++, subGroup);
	debugParame_.Register("DeathCameraOffset", deathCameraOffset_, index++, subGroup);
	debugParame_.Register("DeathBlendInTime", deathBlendInTime_, index++, subGroup);
	debugParame_.Register("ResultBlurStrength", resultBlurStrength_, index++, subGroup);

	debugParame_.Apply();
}
