#pragma once
#include <Engine.h>
#include <random>
#include "DebugParameter.h"
#include "GameObjectManager.h"

#include "Application/Boss/BossModels.h"
#include "Application/Boss/Hand/BossHand.h"
#include "Application/Boss/BossAttackType.h"

class Player;
class PillarManager;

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
	/// <param name="bossRotateY">ボスの向き（第2フェーズで横に付く位置に使う）</param>
	void Update(const Vector3& bossPos, bool canAttack, float bossRotateY = 0.0f);

	/// <summary>
	/// 第2フェーズで両手をボスの横に付ける（倒れていた手も起き上がる）
	/// </summary>
	/// <param name="height">どれだけ上から降りてくるか</param>
	/// <param name="time">降りてくる時間</param>
	void StartAttach(float height, float time);

	// 第2フェーズでボスの横に付いているか
	bool IsAttachMode() const { return isAttachMode_; }

	/// <summary>
	/// ステージ（円）の範囲を両手に渡す
	/// </summary>
	void SetArena(const Vector3& center, float radius);

	/// <summary>
	/// 柱の管理を両手に渡す
	/// </summary>
	void SetPillarManager(PillarManager* pillarManager);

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

	/// <summary>
	/// 登場演出を終えて、両手を待機にする
	/// </summary>
	void EndAppearance();

	/// <summary>
	/// 降りてくる途中でも、待機位置まで降ろしきって待機にする（ムービーをスキップした時）
	/// </summary>
	void FinishAppearance();

	/// <summary>
	/// 登場演出中の手の開き具合を設定（閉じた幅から普段の幅へ）
	/// </summary>
	/// <param name="closedWidth">閉じている時の、真ん中から片手までの距離</param>
	/// <param name="openRate">開き具合(0で閉じている、1で普段の幅)</param>
	void SetAppearanceWidth(float closedWidth, float openRate);

	/// <summary>
	/// 登場演出中の開き具合をやめて、普段の幅に戻す
	/// </summary>
	void ClearAppearanceWidth() { isAppearanceWidth_ = false; }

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

	// -- 柱落とし --
	// 柱の管理
	PillarManager* pillarManager_ = nullptr;
	// 次の攻撃で柱を落とすか（登場明けと、手が砕かれた後）
	bool isPillarAttackPending_ = true;
	// 柱を落とすのを待っているか
	bool isPillarDropWaiting_ = false;
	// 柱を落とすまでの時間（手を掲げ終わるまで）
	float pillarDropTimer_ = 0.0f;

	// 第2フェーズでボスの横に付いているか
	bool isAttachMode_ = false;

	// 両手が並んでいる時に空ける間隔（左右が入れ替わらないように）
	float sideGap_ = 2.0f;

	// -- 登場演出中の開き具合 --
	// 使っているか
	bool isAppearanceWidth_ = false;
	// 真ん中から片手までの距離
	float appearanceWidth_ = 0.0f;

	// プレイヤー（どっち側にいるかを見る）
	const Player* player_ = nullptr;

	// 乱数
	std::mt19937 randomEngine_;

private:

	// 調整用の値をエディタに登録
	void RegisterParam();

	// 攻撃を選ぶ
	void SelectAttack(float deltaTime);

	// 単独攻撃を始める
	void StartSoloAttack(BossHand* hand, SoloHandAttackType type);

	// 単独攻撃の種類をランダムに選ぶ
	SoloHandAttackType RandomSoloType();

	// その場で撃つ攻撃か（プレイヤーの方へ動かない攻撃）
	bool IsShotType(SoloHandAttackType type) const;

	// プレイヤーがいる側の手（左手は+x側、右手は-x側）
	BossHand* GetHandOnPlayerSide();

	// 待機・戻り中の手を相手の手より外側に押し出す（両手が動ける時だけ）
	void KeepSides(Vector3 homes[2]);

	// 同時攻撃を始める
	void StartPairAttack();

	// 両手で柱を落とす攻撃を始める
	void StartPillarAttack();
	// 手を掲げ終わったら柱を落とす
	void UpdatePillarDrop();

	// 0~1の乱数
	float Random01();
	// 0~count-1の乱数
	int RandomIndex(int count);
};
