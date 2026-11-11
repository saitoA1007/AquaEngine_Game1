#pragma once
#include "IGameObject.h"
#include "ModelComponent.h"
#include "DebugParameter.h"
#include "InputCommand.h"

#include "GameObjectManager.h"

class Player : public GameEngine::IGameObject {
public:
	Player(GameEngine::InputCommand* inputCommand, GameEngine::Model* model, GameEngine::GameObjectManager* gameObjectManager, GameEngine::Model* bulletModel);
	~Player() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;


	// 位置を取得
	const Vector3& GetPos()const { return modelComponent_.worldTransform_.transform_.translate; }
	// 前方向を取得
	Vector3 GetForward() const;

private:
	// 入力機能
	GameEngine::InputCommand* inputCommand_ = nullptr;

	// パラメータ機能
	GameEngine::DebugParameter debugParame_{ "Player" };

	// モデル
	GameEngine::ModelComponent modelComponent_;

	// 移動速度
	float moveSpeed_ = 5.0f;
	// 向きたい角度
	float targetRotateY_ = 0.0f;
	// 振り向く速さ
	float turnSpeed_ = 10.0f;


	// 弾を生成する機能
	GameEngine::GameObjectManager* gameObjectManager_ = nullptr;
	// 弾のモデル
	GameEngine::Model* bulletModel_ = nullptr;
	// 弾の速さ
	float bulletSpeed_ = 20.0f;
	// 弾の寿命(秒)
	float bulletLifeTime_ = 2.0f;
	// 弾の大きさ
	float bulletScale_ = 0.3f;
	// 弾を出す位置(プレイヤーからの前方向の距離)
	float shootOffset_ = 1.0f;
	// 連射の間隔(秒)
	float shootInterval_ = 0.2f;
	// 次に撃てるまでの残り時間
	float shootTimer_ = 0.0f;

private:

	// 移動
	void Move();
	// 向きの更新
	void Rotate();

	// 弾を撃つ
	void Shoot();
};