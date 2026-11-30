#pragma once
#include "IGameObject.h"
#include "ModelComponent.h"
#include "DebugParameter.h"
#include "InputCommand.h"
#include "Collider.h"
#include "Animator.h"
#include <map>
#include <string>

#include "GameObjectManager.h"

#include <memory>
#include "Application/Player/IRushTarget.h"
#include "Application/Boss/Attack/AttackRangeIndicator.h"

class Boss;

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
	// 当たり判定の中心（足元から少し上）
	Vector3 GetBodyCenter() const {
		const Vector3& pos = GetPos();
		return { pos.x, pos.y + bodyOffsetY_, pos.z };
	}

	/// <summary>
	/// 突進の相手を探すボスを設定
	/// </summary>
	void SetBoss(Boss* boss) { boss_ = boss; }

	/// <summary>
	/// アニメーションを設定（待機をループ再生する）
	/// </summary>
	void SetAnimations(const std::map<std::string, AnimationData>* animations);

	/// <summary>
	/// 突進のマーカーに使うモデルを設定
	/// </summary>
	void SetRushMarkerModels(GameEngine::Model* circleModel, GameEngine::Model* rectModel);

	// 突進中か
	bool IsRushing() const { return rushState_ != RushState::kNone; }
	// 無敵か（溜めと突進中、被弾後しばらくは無敵）
	bool IsInvincible() const { return rushState_ == RushState::kWindup || rushState_ == RushState::kRush || damageInvincibleTimer_ > 0.0f; }

	// HPを取得
	int32_t GetHp() const { return hp_; }
	// 最大HPを取得
	int32_t GetMaxHp() const { return maxHp_; }
	// やられたか
	bool IsDead() const { return isDead_; }

	// 操作できるかを設定（演出中は止める）
	void SetCanControl(bool canControl) { canControl_ = canControl; }

	// -- カメラ演出用 --
	// 突進の溜め中か
	bool IsRushWindup() const { return rushState_ == RushState::kWindup; }
	// 突っ込み中か
	bool IsRushDash() const { return rushState_ == RushState::kRush; }
	// ヒットストップ中か
	bool IsHitStop() const { return hitStopState_ != HitStopState::kNone; }
	// 突進の相手の位置（突進し始めた時に決まる）
	const Vector3& GetRushFocusPos() const { return rushFocusPos_; }

private:
	// 入力機能
	GameEngine::InputCommand* inputCommand_ = nullptr;

	// パラメータ機能
	GameEngine::DebugParameter debugParame_{ "Player" };

	// モデル
	GameEngine::ModelComponent modelComponent_;
	// モデル本体（アニメーション用）
	GameEngine::Model* model_ = nullptr;
	// アニメーションの再生
	std::unique_ptr<GameEngine::Animator> animator_;

	// 移動速度
	float moveSpeed_ = 5.0f;
	// 向きたい角度
	float targetRotateY_ = 0.0f;
	// スティックが反応しない範囲（0~1）
	float stickDeadZone_ = 0.25f;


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


	// -- 突進 --
	// 突進の状態
	enum class RushState {
		kNone,      // 突進してない
		kWindup,    // 溜め（少し後ろに下がる）
		kRush,      // 突っ込み中
		kKnockback, // 当たって跳ね返り中
	};
	// ヒットストップの状態
	enum class HitStopState {
		kNone,    // なし
		kHold,    // スローのまま保つ
		kRecover, // スローから戻っていく
	};

	// 突進の相手を探すボス
	Boss* boss_ = nullptr;
	// 今狙える相手（一番近い凍った相手）
	IRushTarget* rushTarget_ = nullptr;
	// 突進の状態
	RushState rushState_ = RushState::kNone;
	// 状態の経過時間
	float rushTimer_ = 0.0f;
	// 溜めの始点
	Vector3 windupStartPos_ = { 0.0f,0.0f,0.0f };
	// 突進の始点
	Vector3 rushStartPos_ = { 0.0f,0.0f,0.0f };
	// 突進の終点
	Vector3 rushEndPos_ = { 0.0f,0.0f,0.0f };
	// 突進の向き
	Vector3 rushDir_ = { 0.0f,0.0f,1.0f };
	// 突進の相手の位置（カメラが寄る先）
	Vector3 rushFocusPos_ = { 0.0f,0.0f,0.0f };
	// 跳ね返りの始点
	Vector3 knockbackStartPos_ = { 0.0f,0.0f,0.0f };

	// 溜めの時間
	float windupTime_ = 0.15f;
	// 溜めで後ろに下がる距離
	float windupDistance_ = 1.2f;
	// 溜めで浮く高さ
	float rushRiseHeight_ = 2.0f;
	// 突進前の高さ（突進が終わったらここに戻る）
	float rushGroundY_ = 0.0f;
	// 突っ込むのにかかる時間
	float rushTime_ = 0.12f;
	// 相手の手前で止まる距離
	float rushStopOffset_ = 0.5f;
	// 突進できる最大の距離
	float rushMaxDistance_ = 40.0f;
	// 跳ね返る距離
	float knockbackDistance_ = 2.5f;
	// 跳ね返りの時間
	float knockbackTime_ = 0.35f;

	// -- ヒットストップ --
	// ヒットストップの状態
	HitStopState hitStopState_ = HitStopState::kNone;
	// ヒットストップの経過時間（実時間）
	float hitStopTimer_ = 0.0f;
	// スローのまま保つ時間（実時間）
	float slowHoldTime_ = 0.25f;
	// スローから元の速さに戻る時間（実時間）
	float slowTime_ = 0.5f;
	// スローの強さ（時間の速さ）
	float slowTimeScale_ = 0.2f;

	// -- 突進のマーカー --
	// 相手の足元のリング
	std::unique_ptr<AttackRangeIndicator> rushRingMarker_;
	// 相手までの線
	std::unique_ptr<AttackRangeIndicator> rushLineMarker_;
	// リングの大きさ（相手の大きさに対する倍率）
	float rushRingScale_ = 1.6f;
	// 線の太さ
	float rushLineWidth_ = 0.25f;
	// マーカーの色
	Vector4 rushMarkerColor_ = { 0.3f,1.0f,0.9f,0.5f };
	// マーカーの点滅用
	float rushMarkerTimer_ = 0.0f;


	// -- ステージ --
	// ステージ（円）の中心
	Vector3 arenaCenter_ = { 0.0f,0.0f,0.0f };
	// ステージ（円）の半径（壁の内側）
	float arenaRadius_ = 52.5f;
	// 壁からどれだけ内側までしか行けないか
	float arenaMargin_ = 1.0f;


	// -- 体力 --
	// 最大HP
	int32_t maxHp_ = 5;
	// 今のHP
	int32_t hp_ = 5;
	// 当たり判定
	GameEngine::SphereCollider bodyCollider_;
	// 当たり判定の半径
	float bodyRadius_ = 0.8f;
	// 当たり判定の中心の高さ（足元から）
	float bodyOffsetY_ = 1.0f;
	// 被弾後の無敵時間（実時間）
	float damageInvincibleTime_ = 1.5f;
	// 無敵の残り時間
	float damageInvincibleTimer_ = 0.0f;
	// 無敵中の点滅の速さ（1秒に何回）
	float blinkSpeed_ = 15.0f;
	// やられたか
	bool isDead_ = false;

	// 操作できるか
	bool canControl_ = true;

private:

	// 移動
	void Move();
	// 左スティックの傾きを取得（-1~1、長さは1まで）
	Vector2 GetLeftStick() const;
	// 向きの更新
	void Rotate();

	// 弾を撃つ
	void Shoot();

	// 突進できる相手を探す
	void FindRushTarget();
	// 突進を始める
	void StartRush();
	// 突進の更新
	void UpdateRush();
	// ヒットストップの更新
	void UpdateHitStop();
	// 突進のマーカーの更新
	void UpdateRushMarker();

	// ステージ（円）の外に出ないように押し戻す
	void ClampToArena();

	// 何かに当たった
	void OnCollision(const GameEngine::CollisionResult& result);
	// ダメージを受ける（causeは何に当たったか、ログ用）
	void TakeDamage(int32_t damage, const std::string& cause);
};