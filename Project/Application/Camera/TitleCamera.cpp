#include "pch.h"
#include "TitleCamera.h"
#include "FPSCounter.h"

#include <cmath>

using namespace GameEngine;

TitleCamera::TitleCamera() {
	// パラメータ機能
	int index = 0;
	debugParame_ = std::make_unique<DebugParameter>("TitleCamera");
	debugParame_->Register("Center", center_, index++);
	debugParame_->Register("OrbitSpeed", orbitSpeed_, index++);
	debugParame_->Register("Distance", distance_, index++);
	debugParame_->Register("Height", height_, index++);
	debugParame_->Register("LookAtHeight", lookAtHeight_, index++);
	debugParame_->Apply();
}

void TitleCamera::Update(GameEngine::Camera* camera) {
	debugParame_->ApplyIfDirty();
	if (!camera) { return; }

	// ゲームの時間の速さに関係なく回す
	angle_ += orbitSpeed_ * FpsCounter::GetDeltaTime();

	// 中心の周りを回る位置
	Vector3 pos = {
		center_.x + std::cos(angle_) * distance_,
		center_.y + height_,
		center_.z + std::sin(angle_) * distance_
	};

	// 見る点からカメラまでのずれ
	Vector3 offset = {
		pos.x - center_.x,
		pos.y - (center_.y + lookAtHeight_),
		pos.z - center_.z
	};

	// ずれから、見る点を向く角度を求める（追従カメラと同じ求め方）
	float horizontal = std::sqrt(offset.x * offset.x + offset.z * offset.z);
	camera->transform_.translate = pos;
	camera->transform_.rotate.x = std::atan2(offset.y, horizontal);
	camera->transform_.rotate.y = std::atan2(-offset.x, -offset.z);
	camera->transform_.rotate.z = 0.0f;
}
