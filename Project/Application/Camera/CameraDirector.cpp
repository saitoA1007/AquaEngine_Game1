#include "pch.h"
#include "CameraDirector.h"
#include "FPSCounter.h"

#include "Application/Player/Player.h"
#include "Application/Boss/Boss.h"
#include "Application/Boss/BossUtility.h"

#include <cmath>
#include <algorithm>

using namespace GameEngine;

CameraDirector::CameraDirector(const Player* player, const Boss* boss) {
	player_ = player;
	boss_ = boss;

	// 調整用の値を登録
	RegisterParam();
}

void CameraDirector::Update(GameEngine::Camera* camera) {
	if (!camera || !player_ || !boss_) { return; }
	debugParame_.ApplyIfDirty();

	// スロー中も止まらないように実時間で動かす
	float deltaTime = FpsCounter::GetDeltaTime();

	// 追従カメラに突進のズームを足す
	Pose follow = { camera->transform_.translate, camera->transform_.rotate };
	Pose pose = ApplyRush(follow, deltaTime);

	// 演出カメラを混ぜる
	UpdateMovieWeight(deltaTime);
	if (movieWeight_ > 0.0f) {
		pose = LerpPose(pose, CalcMoviePose(), movieWeight_);
	}

	camera->transform_.translate = pose.translate;
	camera->transform_.rotate = pose.rotate;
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
		targetFocus = rushFocusRatio_;
		speed = rushZoomSpeed_;
	}
	rushDistanceScale_ = Approach(rushDistanceScale_, targetScale, speed, deltaTime);
	rushFocusWeight_ = Approach(rushFocusWeight_, targetFocus, speed, deltaTime);

	// 見る位置をプレイヤーから相手の方へずらして、距離を伸び縮みさせる（向きはそのまま）
	const Vector3& playerPos = player_->GetPos();
	Vector3 focus = BossUtility::Lerp(playerPos, player_->GetRushFocusPos(), rushFocusWeight_);
	focus.y = playerPos.y;
	Vector3 offset = follow.translate - playerPos;

	Pose result = follow;
	result.translate = {
		focus.x + offset.x * rushDistanceScale_,
		focus.y + offset.y * rushDistanceScale_,
		focus.z + offset.z * rushDistanceScale_
	};
	return result;
}

CameraDirector::Pose CameraDirector::CalcMoviePose() const {
	// 見る相手の足元から見上げる
	Vector3 target = boss_->GetMovieLookTarget();
	Vector3 anchor = { target.x, boss_->GetGroundHeight(), target.z };

	Pose pose;
	pose.translate = {
		anchor.x + movieCameraOffset_.x,
		anchor.y + movieCameraOffset_.y,
		anchor.z + movieCameraOffset_.z
	};
	pose.rotate = LookAtRotate(pose.translate, target);
	return pose;
}

void CameraDirector::UpdateMovieWeight(float deltaTime) {
	Boss::MovieStep step = boss_->GetMovieStep();

	switch (step) {
	case Boss::MovieStep::kDescend:
	case Boss::MovieStep::kAnnounce:
		// 始まりはいきなり演出カメラ、途中からはだんだん切り替える
		if (isFirstFrame_) {
			movieWeight_ = 1.0f;
		} else {
			float add = (movieBlendInTime_ > 0.0f) ? deltaTime / movieBlendInTime_ : 1.0f;
			movieWeight_ = (std::min)(movieWeight_ + add, 1.0f);
		}
		break;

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

	// -- 演出 --
	subGroup = "Movie";
	index = 0;
	debugParame_.Register("CameraOffset", movieCameraOffset_, index++, subGroup);
	debugParame_.Register("BlendInTime", movieBlendInTime_, index++, subGroup);

	debugParame_.Apply();
}
