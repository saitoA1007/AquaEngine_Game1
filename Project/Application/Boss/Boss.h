#pragma once
#include <Engine.h>

class Boss : public GameEngine::IGameObject {
public:
	Boss(GameEngine::Model* model, GameEngine::GameObjectManager* gameObjectManager);
	~Boss() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;


	// 状態
	enum class State {
		kAppearance,       // 登場
		kIdol,             // 待機（登場や死亡など）
		kAttack,           // 攻撃中
		kMove,             // 移動するだけ
		kFreeze,           // 凍結中
		kSecondPhaseMovie, // 第2フェーズ演出
		kDestroy,          // 死亡

		kCount,
	};

	// フェーズ
	enum class Phase {
		kFirst,
		kSecond,

		kCount,
	};

	/// <summary>
	/// 凍結破壊
	/// </summary>
	void BreakFreeze();

private:
	// メンバ関数
	
	/// <summary>
	/// 攻撃
	/// </summary>
	void Attack();

	/// <summary>
	/// 移動
	/// </summary>
	void Move();

	/// <summary>
	/// 凍結（破壊か時間経過で解除される）
	/// </summary>
	void Freeze();

private:
	// 状態
	State state_ = State::kIdol;
	// フェーズ
	Phase phase_ = Phase::kFirst;

	// -- 生死系 --
	// HP
	float hp_ = 1000.0f;
	// 生死
	bool isDead_ = false;


	// -- 登場に関する変数 --
	// 登場に使える総時間
	float appearanceTime_ = 0.0f;
	// 登場中のSRT
	Transform transform_{};


	// -- 攻撃に関する変数 --
	// 攻撃クールタイム（攻撃の種類に応じて代入される値は変更）
	float attackInterval_ = 0.0f;
	


	// -- 移動に関する変数 --
	// 移動に使える総時間
	float moveTime_ = 0.0f;



	// -- 凍結に関する変数 --
	// 凍結持続時間
	float freezeDuration_ = 0.0f;
	// 凍結が突進で破壊されたときの演出時間
	float breakFreezeTime_ = 0.0f;
	// 凍結が突進で破壊されたかどうか
	bool isBreakFrezze_ = false;
	// 凍結破壊のダメージ
	float breakFreezeDamage_ = 100.0f;
};