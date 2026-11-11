#include "pch.h"
#include "Player.h"
#include "FPSCounter.h"

#include <cmath>

#include "../Bullet/Bullet.h"

using namespace GameEngine;

Player::Player(GameEngine::InputCommand* inputCommand, GameEngine::Model* model, GameEngine::GameObjectManager* gameObjectManager, GameEngine::Model* bulletModel) : modelComponent_(model) {

	// 入力機能を取得
	inputCommand_ = inputCommand;

	// 弾の生成に使う
	gameObjectManager_ = gameObjectManager;
	bulletModel_ = bulletModel;

	// パラメータ機能
	debugParame_.Register("MoveSpeed", moveSpeed_);
	debugParame_.Register("TurnSpeed", turnSpeed_);
	debugParame_.RegisterWorld("", modelComponent_.worldTransform_);

	int index = 0;
	debugParame_.Register("Speed", bulletSpeed_, index++, "Bullet");
	debugParame_.Register("LifeTime", bulletLifeTime_, index++, "Bullet");
	debugParame_.Register("Scale", bulletScale_, index++, "Bullet");
	debugParame_.Register("ShootOffset", shootOffset_, index++, "Bullet");
	debugParame_.Register("ShootInterval", shootInterval_, index++, "Bullet");
	debugParame_.Apply();
}
void Player::Initialize() {

}

void Player::Update() {
	debugParame_.ApplyIfDirty();

	// 移動
	Move();
	// 向き更新
	Rotate();

	// 弾を撃つ
	Shoot();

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
	// 移動方向を向きたい角度にする
	targetRotateY_ = std::atan2(dir.x, dir.z);

	// 位置を更新
	modelComponent_.worldTransform_.transform_.translate += dir * (moveSpeed_ * FpsCounter::GetGameDeltaTime());
}

void Player::Rotate() {
	const float kPi = 3.14159265f;
	float& rotateY = modelComponent_.worldTransform_.transform_.rotate.y;

	// 今の角度との差を -π ~ π に収める(遠回りしないように)
	float diff = targetRotateY_ - rotateY;
	diff = std::fmod(diff + kPi, kPi * 2.0f);
	if (diff < 0.0f) { diff += kPi * 2.0f; }
	diff -= kPi;

	// 差の一部ずつ近づける
	float t = (std::min)(turnSpeed_ * FpsCounter::GetGameDeltaTime(), 1.0f);
	rotateY += diff * t;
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

	// 向いている方向の少し前から撃つ
	Vector3 forward = GetForward();
	Vector3 shootPos = GetPos() + forward * shootOffset_;

	// 弾を生成
	gameObjectManager_->AddObject<Bullet>(bulletModel_, shootPos, forward, bulletSpeed_, bulletLifeTime_, bulletScale_);

	// 次に撃てるまでの時間をセット
	shootTimer_ = shootInterval_;
}