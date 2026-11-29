#pragma once
#include <Engine.h>
#include <random>
#include "DebugParameter.h"
#include "GameObjectManager.h"

#include "Application/Boss/BossModels.h"
#include "Application/Boss/Hand/BossHand.h"
#include "Application/Boss/BossAttackType.h"

class Player;

/// <summary>
/// 両手をまとめる指揮役（どの手に何をさせるかを決める）
/// 両手が生きている間はペアモード、片方が気絶したらソロモード
/// </summary>
class HandController {
public:
	HandController(const BossModels& models, GameEngine::GameObjectManager* gameObjectManager, const Player* player);
	~HandController() = default;

	/// <summary>
	/// 更新処理
	/// </summary>
	/// <param name="bossPos">ボスの位置（手の待機位置の基準）</param>
	/// <param name="canAttack">攻撃してよいか（登場中などはfalse）</param>
	void Update(const Vector3& bossPos, bool canAttack);

	/// <summary>
	/// ステージ（円）の範囲を両手に渡す
	/// </summary>
	void SetArena(const Vector3& center, float radius);

	/// <summary>
	/// デバッグ表示
	/// </summary>
	void DrawDebugGui();

	// 両手とも気絶したか
	bool IsAllStun() const;
	// ペアモードか（両手とも気絶してない）
	bool IsPairMode() const;
	// 手を取得
	BossHand* GetHand(HandSide side) { return hands_[static_cast<int>(side)]; }

	/// <summary>
	/// 両手を上から降ろす（登場演出）
	/// </summary>
	/// <param name="height">どれだけ上から降りてくるか</param>
	/// <param name="time">降りてくる時間</param>
	void StartAppearance(float height, float time);

	// 両手の真ん中の位置（演出カメラが見る）
	Vector3 GetHandsCenter() const;

private:
	// 調整用の値
	GameEngine::DebugParameter debugParame_{ "BossHand" };
	// 手の調整用の値（両手で共有）
	HandParam handParam_;

	// 手（左、右の順）
	BossHand* hands_[2] = { nullptr,nullptr };

	// -- 攻撃に関する変数 --
	// ペアモードで同時攻撃した後の間隔
	float pairAttackInterval_ = 2.0f;
	// ペアモードで単独攻撃した後の間隔
	float pairModeSoloInterval_ = 1.5f;
	// ソロモードの攻撃間隔（片方がやられたら少し激しくする）
	float soloModeInterval_ = 1.0f;
	// ペアモードで同時攻撃を選ぶ確率(0~1)
	float pairAttackRate_ = 0.4f;
	// 最初の攻撃までの時間
	float firstAttackDelay_ = 1.5f;
	// 次の攻撃までの時間
	float attackTimer_ = 0.0f;
	// 攻撃し始めたか（最初の待ち時間用）
	bool isStarted_ = false;

	// 乱数
	std::mt19937 randomEngine_;

private:

	// 調整用の値をエディタに登録
	void RegisterParam();

	// 攻撃を選ぶ
	void SelectAttack(float deltaTime);

	// 単独攻撃を始める
	void StartSoloAttack(BossHand* hand);

	// 同時攻撃を始める
	void StartPairAttack();

	// 0~1の乱数
	float Random01();
	// 0~count-1の乱数
	int RandomIndex(int count);
};
