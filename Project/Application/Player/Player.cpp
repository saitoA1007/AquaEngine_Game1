#include "pch.h"
#include "Player.h"
#include "FPSCounter.h"
using namespace GameEngine;

Player::Player(GameEngine::InputCommand* inputCommand, GameEngine::Model* model) : modelComponent_(model) {

	// 入力機能を取得
	inputCommand_ = inputCommand;

	// パラメータ機能
	debugParame_.Register("MoveSpeed", moveSpeed_);
	debugParame_.RegisterWorld("", modelComponent_.worldTransform_);
	debugParame_.Apply();
}

void Player::Initialize() {

}

void Player::Update() {
	debugParame_.ApplyIfDirty();

	// 移動
	Move();

	// 更新処理
	modelComponent_.Update();
}

void Player::Draw() {
	modelComponent_.DrawRaytracing(renderQueue_);
}

void Player::Move() {

	Vector3 dir = { 0.0f,0.0f,0.0f };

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

	// 位置を更新
	modelComponent_.worldTransform_.transform_.translate += dir * (moveSpeed_ * FpsCounter::GetGameDeltaTime());
}