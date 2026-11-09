#pragma once
#include "IGameObject.h"
#include "ModelComponent.h"
#include "DebugParameter.h"
#include "InputCommand.h"

class Player : public GameEngine::IGameObject {
public:
	Player(GameEngine::InputCommand* inputCommand, GameEngine::Model* model);
	~Player() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;


	// 位置を取得
	const Vector3& GetPos()const { return modelComponent_.worldTransform_.transform_.translate; }

private:
	// 入力機能
	GameEngine::InputCommand* inputCommand_ = nullptr;

	// パラメータ機能
	GameEngine::DebugParameter debugParame_{ "Player" };

	// モデル
	GameEngine::ModelComponent modelComponent_;

	// 移動速度
	float moveSpeed_ = 5.0f;

private:

	// 移動
	void Move();
};