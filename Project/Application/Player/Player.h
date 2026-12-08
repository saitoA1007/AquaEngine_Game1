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

class Boss;
class PillarManager;
class IcePillar;
namespace GameEngine { class EffectObject; }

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
	/// 突進で連鎖する柱の管理を設定
	/// </summary>
	void SetPillarManager(PillarManager* pillarManager) { pillarManager_ = pillarManager; }

	// ボス以外の突進の的を設定（チュートリアルの封印石。nullptrで外す）
	void SetExtraRushTarget(IRushTarget* target) { extraRushTarget_ = target; }

	// 最後の相手（手かボス）へ飛んでいるところか、当たった後のスロー中か（カメラが寄る）
	// （柱を連鎖した時だけ。柱を使わずに直行した時はfalse）
	bool IsFinalFocus() const { return isChainFinish_ && (isFinalDash_ || (IsRushing() && hitStopState_ != HitStopState::kNone)); }
	// 柱を連鎖してから最後の相手へ飛んでいるところか（カメラが少し引く）
	bool IsChainFinalDash() const { return isChainFinish_ && isFinalDash_; }
	// 柱を連鎖して最後の相手を砕いた後のスロー中か（カメラがアングルを変えて寄る）
	bool IsBreakFocus() const { return isChainFinish_ && hitStopState_ != HitStopState::kNone; }
	// 最後に飛んだ相手がボス本体か（手ならfalse。砕いた時のカメラを分ける）
	bool IsBreakTargetBoss() const { return isBreakTargetBoss_; }
	// 柱から柱へ飛んでいるところか
	bool IsChainDash() const { return rushState_ == RushState::kRush && currentPillar_ != nullptr; }
	// 最後の相手へ飛んだ回数（カメラが新しいカットに切り替えるのに使う）
	uint32_t GetFinalDashCount() const { return finalDashCount_; }
	// 今の突進でつないだ柱の数（次の突進を始めると0に戻る）
	int32_t GetChainCount() const { return chainCount_; }
	// 最後の相手へ飛ぶ進み具合(0~1。当たった後は1)
	float GetFinalDashProgress() const;
	// 突進の相手の今の位置（相手がいなければ突進の相手の位置）
	Vector3 GetRushTargetPos() const;

	/// <summary>
	/// アニメーションを設定（待機をループ再生する）
	/// </summary>
	void SetAnimations(const std::map<std::string, AnimationData>* animations);

	// 突進中か
	bool IsRushing() const { return rushState_ != RushState::kNone; }
	// 今狙える相手（いなければnullptr）
	const IRushTarget* GetRushTarget() const { return rushTarget_; }
	// 無敵か（溜めと突進中、被弾後しばらくは無敵）
	bool IsInvincible() const { return IsRushing() || damageInvincibleTimer_ > 0.0f || dashInvincibleTimer_ > 0.0f; }
	// 回避中か
	bool IsDashing() const { return isDashing_; }
	// 攻撃を受けた時の、画面の端の赤い光の濃さ(0~1)
	float GetDamageFlashRate() const;

	// HPを取得
	int32_t GetHp() const { return hp_; }
	// 最大HPを取得
	int32_t GetMaxHp() const { return maxHp_; }
	// やられたか
	bool IsDead() const { return isDead_; }

	// 操作できるかを設定（演出中は止める）
	void SetCanControl(bool canControl) { canControl_ = canControl; }

	/// <summary>
	/// 最初の位置と向きに戻す（ムービーが始まる時）
	/// </summary>
	void ResetToStart();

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
	// 押した方向へ回る速さ（1秒に何ラジアン回るか）
	float turnSpeed_ = 10.0f;
	// 今のフレームに移動の入力があったか（押している間だけ回る）
	bool isMoveInput_ = false;
	// 向きたい角度
	float targetRotateY_ = 0.0f;
	// 最初の位置と向き（ゲーム開始時の値を覚えておく）
	Vector3 startPos_ = { 0.0f,0.0f,0.0f };
	float startRotateY_ = 0.0f;
	// スティックが反応しない範囲（0~1）
	float stickDeadZone_ = 0.25f;

	// -- 回避（短く素早く移動する。続けて2回までできる） --
	// 1回で進む距離
	float dashDistance_ = 6.0f;
	// 1回にかける時間
	float dashTime_ = 0.18f;
	// 2回目の距離の倍率
	float secondDashScale_ = 1.0f;
	// 無敵の時間（回避を始めてから）
	float dashInvincibleTime_ = 0.2f;
	// 1回目が終わってから、2回目を受け付ける時間
	float dashChainWindow_ = 0.5f;
	// 2回使い切った後、また回避できるまでの時間
	float dashCooldown_ = 0.6f;
	// 回避中か
	bool isDashing_ = false;
	// 回避してからの時間
	float dashTimer_ = 0.0f;
	// 今の回避の向き
	Vector3 dashDir_ = { 0.0f,0.0f,1.0f };
	// 今の回避の距離
	float currentDashDistance_ = 0.0f;
	// 回避を始めた位置
	Vector3 dashStartPos_ = { 0.0f,0.0f,0.0f };
	// 続けて回避した回数（0、1、2）
	int32_t dashCount_ = 0;
	// 2回目を受け付ける残り時間
	float dashChainTimer_ = 0.0f;
	// 使い切った後の待ちの残り時間
	float dashCooldownTimer_ = 0.0f;
	// 回避の無敵の残り時間
	float dashInvincibleTimer_ = 0.0f;
	// 1回目の途中で次の回避が押されたか（終わったらすぐ2回目をする）
	bool isDashQueued_ = false;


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
	// ボス以外の突進の的
	IRushTarget* extraRushTarget_ = nullptr;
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

	// -- 柱の連鎖 --
	// 柱の管理
	PillarManager* pillarManager_ = nullptr;
	// 今飛んでいる先の柱（最後の相手へ飛んでいる時はnullptr）
	IcePillar* currentPillar_ = nullptr;
	// 最後の相手へ飛んでいるか
	bool isFinalDash_ = false;
	// 今の1回の突っ込みにかける時間
	float currentDashTime_ = 0.12f;
	// 連鎖した柱の数
	int32_t chainCount_ = 0;
	// 2体目へ続けて突っ込んだか（両手を同時に割る）
	bool isDoubleBreak_ = false;
	// 柱を連鎖してから最後の相手へ飛んだか（直行の時はfalse）
	bool isChainFinish_ = false;

	// -- エフェクト（出していない時はnullptr） --
	// 突進の溜め
	GameEngine::EffectObject* chargeEffect_ = nullptr;
	// 突進中の体
	GameEngine::EffectObject* rushAuraEffect_ = nullptr;
	// 連鎖の軌跡
	GameEngine::EffectObject* chainTrailEffect_ = nullptr;
	// 回避中の残像
	GameEngine::EffectObject* dashTrailEffect_ = nullptr;
	// 最後に飛んだ相手がボス本体か
	bool isBreakTargetBoss_ = false;
	// 最後の相手へ飛んだ回数
	uint32_t finalDashCount_ = 0;
	// 柱から柱へ飛ぶ時間（距離に関係なく一定）
	float chainDashTime_ = 0.08f;
	// 連鎖する柱を探す距離
	float chainSearchDistance_ = 40.0f;
	// 柱1本ごとに上がるダメージの割合
	float chainDamageRate_ = 0.25f;
	// 最後の相手へ飛ぶ時のスローの強さ（時間の速さ）
	float finalDashTimeScale_ = 0.35f;
	// 柱を使わずに直行する時のスローの強さ（連鎖の時より控えめ）
	float directDashTimeScale_ = 0.7f;
	// 両手を続けて割った時の、2体目のダメージの倍率
	float doubleBreakBonus_ = 1.5f;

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
	// 攻撃を受けた時のカメラの揺れの強さ
	float damageShake_ = 0.35f;
	// 攻撃を受けた時のカメラの揺れの時間
	float damageShakeTime_ = 0.2f;
	// 攻撃を受けた時の、画面の端の赤い光の一番濃い時の濃さ
	float damageFlashAlpha_ = 0.7f;
	// 画面の端の赤い光が消えるまでの時間（実時間）
	float damageFlashTime_ = 0.45f;
	// 画面の端の赤い光の残り時間
	float damageFlashTimer_ = 0.0f;
	// 無敵中の点滅の速さ（1秒に何回）
	float blinkSpeed_ = 15.0f;
	// やられたか
	bool isDead_ = false;

	// 操作できるか
	bool canControl_ = true;

private:

	// 移動
	void Move();
	// 入力の向きを取得（入力がなければfalse）
	bool GetInputDir(Vector3& dir) const;
	// 回避できるか
	bool CanDash() const;
	// 回避を始める
	void StartDash();
	// 回避の更新
	void UpdateDash();
	// 回避の受付・待ちの時間を進める
	void UpdateDashTimers(float deltaTime);
	// 左スティックの傾きを取得（-1~1、長さは1まで）
	Vector2 GetLeftStick() const;
	// 向きの更新
	void Rotate();
	// エフェクト（溜め・突進中の体・連鎖の軌跡）を出す・止める
	void UpdateEffects();

	// 弾を撃つ
	void Shoot();

	// 突進できる相手を探す
	void FindRushTarget();
	// 突進を始める
	void StartRush();
	// 突進の更新
	void UpdateRush();
	// 次の行き先を決めて飛び始める（柱があれば柱、無ければ最後の相手）
	void BeginNextDash(bool canUsePillar);
	// 最後の相手を割った後、続けて割れるもう1体を探す（無ければnullptr）
	IRushTarget* FindOtherFrozenTarget() const;
	// ヒットストップの更新
	void UpdateHitStop();

	// ステージ（円）の外に出ないように押し戻す
	void ClampToArena();

	// 何かに当たった
	void OnCollision(const GameEngine::CollisionResult& result);
	// ダメージを受ける（causeは何に当たったか、ログ用）
	void TakeDamage(int32_t damage, const std::string& cause);
};