#include "pch.h"
#include "SkyDome.h"
#include "FPSCounter.h"

using namespace GameEngine;

SkyDome::SkyDome(GameEngine::Model* model, uint32_t textureHandle) : modelComponent_(model) {

	// 位置・回転・大きさ
	modelComponent_.worldTransform_.Initialize({ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,0.0f} });

	// 夜空の画像をそのままの色で出す（ライトの影響を受けない）
	modelComponent_.materialData_->textureHandle = textureHandle;
	modelComponent_.materialData_->enableLighting = false;

	// 影のレイには当たらないようにする（大きな球が光を遮って、全部が影になるのを防ぐ）
	modelComponent_.SetInstanceMask(instanceMask_);

	// パラメータ機能
	int index = 0;
	debugParame_ = std::make_unique<DebugParameter>("SkyDome");
	debugParame_->Register("RotateSpeed", rotateSpeed_, index++);
	debugParame_->Register("Color", color_, index++);
	debugParame_->Apply();
}

void SkyDome::Initialize() {

}

void SkyDome::Update() {
	debugParame_->ApplyIfDirty();

	// ゲームの時間の速さに関係なく、ゆっくり回し続ける
	modelComponent_.worldTransform_.transform_.rotate.y += rotateSpeed_ * FpsCounter::GetDeltaTime();

	// 色を反映
	modelComponent_.materialData_->color = color_;

	// 更新処理
	modelComponent_.Update();
}

void SkyDome::DebugUpdate() {
	Update();
}

void SkyDome::Draw() {
	modelComponent_.DrawRaytracing(renderQueue_);
}
