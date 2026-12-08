#pragma once
#include <Engine.h>
#include <memory>
#include <random>
#include "Animator.h"
#include <vector>
#include <algorithm>
#include "IGameObject.h"
#include "ModelComponent.h"
#include "Collider.h"
#include "DebugParameter.h"
#include "GameObjectManager.h"
#include "IceMaterial.h"
#include "DestructibleObject.h"

#include "Application/Boss/BossModels.h"
#include "Application/Boss/BossAttackType.h"
#include "Application/Boss/FreezeGauge.h"
#include "Application/Boss/Attack/AttackRangeIndicator.h"
#include "Application/Boss/Hand/HandController.h"
#include "Application/Boss/Attack/Mine.h"
#include "Application/Player/IRushTarget.h"

class Player;
class IcePillar;
namespace GameEngine { class EffectObject; }
namespace GameEngine { class ParticleBehavior; }
class PillarManager;

class Boss : public GameEngine::IGameObject, public IRushTarget {
public:
	Boss(const BossModels& models, GameEngine::GameObjectManager* gameObjectManager, const Player* player);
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
		kIdle,             // 待機（登場や死亡など）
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

	// 攻撃の段階
	enum class AttackStep {
		kWindup,   // 予兆
		kAction,   // 実行
		kRecovery, // 硬直
	};

	// 演出の段階（登場と第2フェーズ演出で使う）
	enum class MovieStep {
		kNone,         // 演出してない
		kSlow,         // 最後の手を倒した瞬間のスロー（第2フェーズ演出だけ）
		kDescend,      // 上から降りてくる
		kAttach,       // 両手が降りてきて横に付く（第2フェーズ演出だけ）
		kOpen,         // 手が開く・カメラが少し引く
		kAnnounce,     // 文字を出す
		kCameraReturn, // カメラが元の視点へ戻る
		kDeathSlow,    // とどめを刺した瞬間のスロー（死亡演出だけ）
		kDeathShake,   // 震えながら体のあちこちで小さく爆発する（死亡演出だけ）
		kDeathBlast,   // 大きな爆発と閃光で消える（死亡演出だけ）
	};

	/// <summary>
	/// 凍結破壊
	/// </summary>
	void BreakFreeze();

	/// <summary>
	/// 第2フェーズの演出から始める（デバッグ用。手の戦いを飛ばして、ボスが降りてくるところから）
	/// </summary>
	void StartFromSecondPhase();

	/// <summary>
	/// 真っ暗から、登場ムービーを最初からやり直す（タイトルからスタートした時）
	/// </summary>
	void RestartAppearance();

	// デバッグのボタンで頼まれた、やり直すフェーズ（0は頼まれていない。1は第1フェーズ、2は第2フェーズ。1回聞いたら0に戻る）
	int32_t ConsumeRestartRequest();

	// 位置を取得
	const Vector3& GetPos() const { return modelComponent_.worldTransform_.transform_.translate; }
	// 状態を取得
	State GetState() const { return state_; }
	// フェーズを取得
	Phase GetPhase() const { return phase_; }
	// 死んだか
	bool IsBossDead() const { return isDead_; }
	// HPを取得
	float GetHp() const { return hp_; }
	// 最大HPを取得
	float GetMaxHp() const { return maxHp_; }
	// 凍結ゲージを取得
	const FreezeGauge& GetFreezeGauge() const { return freezeGauge_; }
	// 柱の管理を設定（砕かれた後に柱を落とす）
	void SetPillarManager(PillarManager* pillarManager);

	/// <summary>
	/// 衝撃波の炎のパーティクルを設定（衝撃波に貸す）
	/// </summary>
	void SetShockWaveFire(GameEngine::ParticleBehavior* fire) { shockWaveFire_ = fire; }
	// 手の指揮役を取得（突進の対象を探す時に使う）
	HandController* GetHandController() { return handController_.get(); }
	// 地面の高さを取得
	float GetGroundHeight() const { return groundHeight_; }

	// -- 演出 --
	// 演出中か（プレイヤーは動けない）
	bool IsMovie() const { return movieStep_ != MovieStep::kNone; }
	// 演出の段階を取得
	MovieStep GetMovieStep() const { return movieStep_; }
	// 文字を出す段階か（文字の表示はここを見る）
	bool IsAnnounce() const { return movieStep_ == MovieStep::kAnnounce; }
	// 今の演出の段階の進み具合(0~1)
	float GetMovieStepProgress() const;
	// 手が開く・カメラが引く進み具合(0~1。開く前は0、開いた後は1)
	float GetMovieOpenProgress() const;
	// 演出カメラが見る位置（第1フェーズは両手、第2フェーズは本体）
	Vector3 GetMovieLookTarget() const;
	// カメラに写す相手を集める（第1フェーズは動ける手、第2フェーズは本体）
	void GetCameraTargets(std::vector<Vector3>& targets) const;
	// 雄たけびの経過時間（名前の表示はこれを見る）
	float GetRoarTimer() const { return roarTimer_; }
	// 雄たけびの長さ（名前はこの間に出て消える）
	float GetRoarTime() const { return roarTime_; }
	// 雄たけびの強さ(0~1。手が開く・カメラが引くのと同時に始まる。カメラの揺れと画面のぼかしに使う)
	float GetRoarRate() const;
	// 時間の速さをボスが動かしているか（その間はプレイヤーのヒットストップは触らない）
	bool IsControllingTimeScale() const {
		if (state_ == State::kSecondPhaseMovie && movieStep_ == MovieStep::kSlow) { return true; }
		return state_ == State::kDestroy && movieStep_ == MovieStep::kDeathSlow;
	}
	// 死亡演出か（倒されてから、カメラが戻りきるまで）
	bool IsDeathMovie() const { return state_ == State::kDestroy && movieStep_ != MovieStep::kNone; }
	// 死亡演出が全部終わったか（クリアの表示などはここを見る）
	bool IsDeathMovieFinished() const { return isDead_ && movieStep_ == MovieStep::kNone; }
	// 死亡演出の大爆発の段階か（クリアの演出はここから始める）
	bool IsDeathBlast() const { return state_ == State::kDestroy && movieStep_ == MovieStep::kDeathBlast; }
	// 死亡演出を大爆発の所で止めておく（カメラが戻る段階へ進まない。結果の画面を出す時）
	void SetDeathMovieHold(bool isHold) { isDeathMovieHold_ = isHold; }
	// 死亡演出の閃光の強さ(0~1)
	float GetDeathFlashRate() const;
	// 暗転の濃さ(0で普通、1で真っ暗)
	float GetScreenFadeRate() const;
	// 今ムービーをスキップできるか（とどめのスローの間はできない）
	bool CanSkipMovie() const;
	// ムービーをスキップする（暗転してから、ムービーの終わりへ飛ぶ）
	void SkipMovie();
	// 真っ暗になってムービーに切り替えた瞬間か（柱・プレイヤー・カメラを片付ける。1回聞いたらfalseに戻る）
	bool ConsumeMovieCut();
	// スローの途中か（UIは暗転と一緒に薄くする）
	bool IsMovieSlow() const { return movieStep_ == MovieStep::kSlow || movieStep_ == MovieStep::kDeathSlow; }

	/// <summary>
	/// 突進できる相手の候補を集める（両手と本体）
	/// </summary>
	void GetRushTargets(std::vector<IRushTarget*>& targets);

	// -- 突進で割られる側 --
	// 凍っていて、まだ砕かれてなければ突進できる
	bool CanRush() const override { return state_ == State::kFreeze && !isBreakFreeze_ && !isThawWaiting_; }
	// 突進先の位置
	Vector3 GetRushPosition() const override { return GetPos(); }
	// 体の大きさ
	float GetRushRadius() const override { return bodyRadius_; }
	// 突進が当たったら砕ける
	void OnRushHit() override { BreakFreeze(); }
	// 次の突進のダメージの倍率
	void SetRushBonusRate(float rate) override { rushBonusRate_ = rate; }
	// 凍結が解けるまでの残り時間の割合
	float GetRushTimeRate() const override { return (freezeDuration_ > 0.0f) ? (std::max)(freezeTimer_ / freezeDuration_, 0.0f) : 0.0f; }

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

	/// <summary>
	/// 登場
	/// </summary>
	void Appearance();

	/// <summary>
	/// 待機
	/// </summary>
	void Idle();

	/// <summary>
	/// 第2フェーズ演出
	/// </summary>
	void SecondPhaseMovie();
	// 第2フェーズ演出で、本体を中央の上に置いて降ろし始める
	void StartMovieDescend();

	/// <summary>
	/// 第1フェーズで手の基準をゆっくり動かす
	/// </summary>
	void Wander(float deltaTime);

	/// <summary>
	/// 死亡
	/// </summary>
	void DestroyUpdate();

	/// <summary>
	/// 状態を変える
	/// </summary>
	void ChangeState(State state);

	/// <summary>
	/// 演出の段階を変える
	/// </summary>
	void ChangeMovieStep(MovieStep step);

	// 雄たけびの時間を進める（手が開き始めてから）
	void UpdateRoar(float deltaTime);

	// 本体を見せるか（第1フェーズは見せない）
	bool IsBodyVisible() const;

	// 死亡演出を始める（まずはスロー）
	void StartDeathMovie();
	// 真っ暗になった瞬間に、ムービーに要らない物を全部消して、明るくし始める
	void CutToMovie();
	// 明るくしていく時間を進める
	void UpdateFadeIn(float deltaTime);
	// スキップの暗転を進めて、真っ暗になったらムービーの終わりへ飛ぶ
	void UpdateSkip(float deltaTime);
	// ムービーの終わりの状態にする（スキップした時）
	void FinishMovie();
	// 凍結の氷を砕く（突進で砕いた時と、凍ったまま倒された時）
	void ShatterIce();
	// 体のどこか（小さい爆発を起こす位置）
	Vector3 RandomBodyPos();
	// 弾を撃つ位置（目の位置）
	Vector3 GetMuzzlePos() const;

	/// <summary>
	/// 攻撃を始める
	/// </summary>
	void StartAttack(BossAttackType type);

	/// <summary>
	/// 攻撃の段階を変える
	/// </summary>
	void ChangeAttackStep(AttackStep step);

	// -- 攻撃ごとの処理 --
	void UpdateSlash();
	void UpdateMultipleStrikes();
	void UpdateShot();
	void UpdateShockWave();
	void UpdateThreeExplosion();
	void UpdateMine();
	void UpdatePillarRain();
	void UpdatePillarThrow();
	// 槍投げで、i本目の槍を持つ位置（ボスの頭の上に横に並べる）
	Vector3 GetThrowHoldPos(int32_t index) const;
	// 槍を投げる位置（ボスの前、プレイヤーの体の高さ。backDistanceだけ後ろへ引く）
	Vector3 GetThrowLaunchPos(const Vector3& dir, float backDistance) const;
	// 槍投げで持っている槍を全部砕く（攻撃が途中で止まった時）
	void ReleaseThrowPillars();

	/// <summary>
	/// 攻撃を終える（次の攻撃までの間隔を入れて待機へ）
	/// </summary>
	void EndAttack(float cooldown);

	/// <summary>
	/// 第2フェーズへ移る
	/// </summary>
	void StartSecondPhase();

	/// <summary>
	/// 凍結する
	/// </summary>
	void EnterFreeze();

	/// <summary>
	/// 凍結を終えて待機に戻る
	/// </summary>
	void EndFreeze();

	/// <summary>
	/// 何かに当たった
	/// </summary>
	void OnCollision(const GameEngine::CollisionResult& result);

	/// <summary>
	/// 攻撃の当たり判定を出す・消す
	/// </summary>
	void SetAttackHit(bool isActive, float radius = 0.0f);

	/// <summary>
	/// プレイヤーの方を向く
	/// </summary>
	void LookAtPlayer();

	/// <summary>
	/// 色を更新
	/// </summary>
	void UpdateColor();

	/// <summary>
	/// 調整用の値をエディタに登録
	/// </summary>
	void RegisterParam();

	/// <summary>
	/// デバッグ表示
	/// </summary>
	void DrawDebugGui();

	/// <summary>
	/// 凍結の氷を更新（段階1・2の表示、砕ける氷の追従と溶かし）
	/// </summary>
	void UpdateIce(float deltaTime);

	/// <summary>
	/// 凍結の氷を描画
	/// </summary>
	void DrawIce();

	// プレイヤーの位置（地面の高さ）
	Vector3 GetPlayerGroundPos() const;
	// ステージ内のランダムな位置
	Vector3 RandomStagePos();
	// ステージ（円）の外に出ないように押し戻す
	void ClampToArena(Vector3& pos) const;
	// 範囲の乱数
	float RandomRange(float min, float max);
	// 弾を撃つ
	void FireBullet(const Vector3& position, const Vector3& direction);

private:
	// 状態
	State state_ = State::kIdle;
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
	bool isBreakFreeze_ = false;
	// 凍結破壊のダメージ
	float breakFreezeDamage_ = 100.0f;


	// ===== ここから追加 =====

	// -- 機能 --
	// 生成する機能
	GameEngine::GameObjectManager* gameObjectManager_ = nullptr;
	// プレイヤー
	const Player* player_ = nullptr;
	// 使うモデル
	BossModels models_;
	// パラメータ機能
	GameEngine::DebugParameter debugParame_{ "Boss" };
	// モデル
	GameEngine::ModelComponent modelComponent_;
	// 体の当たり判定（弾を受ける・体当たり）
	GameEngine::SphereCollider bodyCollider_;
	// 攻撃の当たり判定（連撃など）
	GameEngine::SphereCollider attackCollider_;
	// 攻撃範囲表示
	AttackRangeIndicator indicator_;
	// 手の指揮役
	std::unique_ptr<HandController> handController_;
	// 乱数
	std::mt19937 randomEngine_;

	// -- 体力 --
	// 最大HP
	float maxHp_ = 1000.0f;

	// -- 状態共通 --
	// 状態の経過時間
	float stateTimer_ = 0.0f;

	// -- 体 --
	// アニメーション（待機で輪が回る）
	std::unique_ptr<GameEngine::Animator> animator_;
	// 大きさ
	float scale_ = 1.0f;
	// 当たり判定の半径
	float bodyRadius_ = 2.0f;
	// 地面の高さ
	float groundHeight_ = 0.0f;
	// 基本の位置
	Vector3 basePos_ = { 0.0f,0.0f,10.0f };
	// ステージ（円）の中心
	Vector3 arenaCenter_ = { 0.0f,0.0f,0.0f };
	// ステージ（円）の半径（壁の内側）
	float arenaRadius_ = 52.5f;
	// 壁からどれだけ内側までしか行けないか（体の大きさ分＋少し）
	float arenaMargin_ = 3.0f;
	// 振り向く速さ
	float turnSpeed_ = 6.0f;

	// -- 第1フェーズ --
	// 浮いている高さ
	float floatHeight_ = 8.0f;
	// ふわふわの揺れ幅
	float floatAmplitude_ = 0.5f;
	// ふわふわの速さ
	float floatSpeed_ = 1.0f;
	// うろうろする時に保つプレイヤーとの距離
	float wanderDistance_ = 10.0f;
	// うろうろする速さ
	float wanderSpeed_ = 2.0f;
	// うろうろする範囲（プレイヤーの奥側の扇の、左右それぞれの角度。ラジアン）
	float wanderAngle_ = 1.05f;
	// 次の目的地を決めるまでの時間
	float wanderInterval_ = 3.0f;
	// 次の目的地を決めるまでの残り時間
	float wanderTimer_ = 0.0f;
	// うろうろの目的地
	Vector3 wanderTarget_ = { 0.0f,0.0f,0.0f };

	// -- 登場 --
	// 登場の経過時間はstateTimer_を使う

	// -- 第2フェーズ演出 --
	// 降りてくる時間
	float secondPhaseMovieTime_ = 2.0f;
	// 両手がどれだけ上から降りてきて横に付くか
	float attachDropHeight_ = 20.0f;
	// 両手が降りてきて横に付くまでの時間
	float attachTime_ = 0.8f;
	// 両手が付いてから雄たけびまでの間
	float attachWaitTime_ = 0.3f;
	// 最後の手を突進で砕いて倒したか（砕いた演出が終わってから、スローを飛ばして演出に入る）
	bool isPhaseByBreak_ = false;
	// デバッグのボタンで頼まれた、やり直すフェーズ（0は頼まれていない）
	int32_t restartRequest_ = 0;
	// 降り始めた位置
	Vector3 movieStartPos_ = { 0.0f,0.0f,0.0f };
	// 第2フェーズで本体がいる高さ（地面から）
	float landHeight_ = 2.0f;
	// 第2フェーズでふわふわする揺れ幅
	float bobAmplitude_ = 0.3f;
	// 第2フェーズでふわふわする速さ
	float bobSpeed_ = 1.5f;
	// ふわふわ用の時間（凍っている間は進めない）
	float bobTimer_ = 0.0f;
	// 登場で降りてくる時の手の開き具合（真ん中から片手までの距離）
	float handClosedWidth_ = 1.5f;
	// 降りきってから、手が開く・カメラが引くまでの時間
	float openDelay_ = 0.3f;
	// 手が開く・カメラが引くのにかける時間
	float openTime_ = 0.6f;
	// 雄たけびの長さ
	float roarTime_ = 1.2f;
	// 雄たけびが一番強くなるまでの時間
	float roarAttackTime_ = 0.08f;
	// 雄たけびの弱まり方（1なら一定の速さ、大きいほどピークの直後にぐっと落ちて余韻が長く残る）
	float roarDecayPower_ = 2.0f;
	// 雄たけびの経過時間
	float roarTimer_ = 0.0f;
	// 第2フェーズの演出中の向き（カメラの方を向く。ラジアン）
	float movieRotateY_ = 3.14159265f;

	// -- 演出 --
	// 演出の段階
	MovieStep movieStep_ = MovieStep::kNone;
	// 段階の経過時間（実時間）
	float movieTimer_ = 0.0f;
	// 登場で手がどれだけ上から降りてくるか
	float handAppearanceHeight_ = 20.0f;
	// 第2フェーズで本体がどれだけ上から降りてくるか
	float secondPhaseStartHeight_ = 25.0f;
	// 文字を出している時間
	float announceTime_ = 1.5f;
	// カメラが元の視点へ戻る時間（戻りきったら戦闘開始）
	float cameraReturnTime_ = 1.0f;
	// 最後の手を倒した時のスローの強さ（時間の速さ）
	float phaseSlowTimeScale_ = 0.15f;
	// スローのまま保つ時間（実時間）
	float phaseSlowHoldTime_ = 1.0f;

	// -- 暗転（第2フェーズ演出と死亡演出で同じ） --
	// スローを見せた後、真っ暗になるまでの時間（実時間）
	float fadeOutTime_ = 0.8f;
	// ムービーに切り替えてから、真っ暗のまま待つ時間（実時間）
	float blackHoldTime_ = 0.3f;
	// 真っ暗から明るくなるまでの時間（実時間）
	float fadeInTime_ = 0.8f;
	// 明るくしている途中か
	bool isFadingIn_ = false;
	// 明るくし始めてからの時間
	float fadeInTimer_ = 0.0f;
	// 真っ暗になってムービーに切り替えたか（シーンが片付けに使う）
	bool isMovieCut_ = false;
	// スキップした時に真っ暗になるまでの時間（実時間）
	float skipFadeTime_ = 0.3f;
	// スキップの暗転の途中か
	bool isSkipping_ = false;
	// スキップしてからの時間
	float skipTimer_ = 0.0f;
	// スキップした時の暗転の濃さ（ここから暗くする）
	float skipStartFadeRate_ = 0.0f;

	// -- 待機・移動 --
	// 第2フェーズ最初の攻撃までの時間
	float firstAttackDelay_ = 1.5f;
	// 攻撃の代わりに移動する確率(0~1)
	float moveRate_ = 0.3f;
	// 移動するときのプレイヤーとの距離
	float moveKeepDistance_ = 8.0f;
	// 移動後の間隔
	float afterMoveInterval_ = 0.3f;
	// 移動の始点
	Vector3 moveStartPos_ = { 0.0f,0.0f,0.0f };
	// 移動の目標
	Vector3 moveTargetPos_ = { 0.0f,0.0f,0.0f };

	// -- 攻撃共通 --
	// 今の攻撃
	BossAttackType attackType_ = BossAttackType::kSlash;
	// 攻撃の段階
	AttackStep attackStep_ = AttackStep::kWindup;
	// 段階の経過時間
	float attackStepTimer_ = 0.0f;
	// 段階が変わった最初のフレームか
	bool isAttackStepFirstFrame_ = false;
	// 攻撃の向き
	Vector3 attackDir_ = { 0.0f,0.0f,1.0f };
	// 攻撃中に進んだ距離
	float attackMoved_ = 0.0f;
	// 回数を数える
	int32_t attackCount_ = 0;
	// 次までの時間
	float attackSubTimer_ = 0.0f;
	// 前の攻撃（同じ攻撃が続かないように）
	int32_t prevAttackIndex_ = -1;

	// -- 突進斬り(kSlash) --
	float slashWindupTime_ = 0.8f;      // 予兆
	float slashTrackRatio_ = 0.7f;      // 予兆のうちプレイヤーを狙い続ける割合
	float slashSpeed_ = 30.0f;          // 突進の速さ
	float slashDistance_ = 16.0f;       // 突進する距離
	float slashWidth_ = 3.0f;           // 範囲の幅
	float slashRecoveryTime_ = 0.8f;    // 硬直
	float slashCooldown_ = 1.5f;        // 次の攻撃まで

	// -- 連撃(kMultipleStrikes) --
	int32_t strikeCount_ = 6;             // 回数
	float strikeInterval_ = 0.55f;        // 次の手がげんこつを始めるまでの間（左右の手で交互に。1発の動きは手のSlamの値）
	float strikeRecoveryTime_ = 1.0f;     // 硬直
	float strikeCooldown_ = 1.5f;         // 次の攻撃まで

	// -- 射撃(kShot) --
	int32_t shotCount_ = 10;          // 撃つ数
	float shotWindupTime_ = 0.5f;     // 予兆
	float shotInterval_ = 0.08f;      // 撃つ間隔
	float shotSpeed_ = 14.0f;         // 弾の速さ
	Vector3 shotMuzzleOffset_ = { 0.0f,0.5f,2.0f }; // 撃つ位置（目の位置。ボスから見て右・上・前）
	float shotScale_ = 0.4f;          // 弾の大きさ
	float shotLifeTime_ = 5.0f;       // 弾の寿命
	float shotRecoveryTime_ = 0.6f;   // 硬直
	float shotCooldown_ = 1.2f;       // 次の攻撃まで

	// -- 衝撃波(kShockWave) --
	Vector3 shockWavePos_ = { 0.0f,0.0f,12.0f }; // 衝撃波を出す位置（中央の奥）
	float shockWaveMoveTime_ = 1.0f;     // その位置へ移動する時間
	float shockWaveWindupTime_ = 1.0f;   // 溜め
	float shockWaveMaxRadius_ = 25.0f;   // 広がる最大の半径
	float shockWaveSpeed_ = 12.0f;       // 広がる速さ
	float shockWaveHeight_ = 0.3f;       // 見た目の高さ
	float shockWaveRecoveryTime_ = 1.0f; // 硬直
	float shockWaveCooldown_ = 2.0f;     // 次の攻撃まで
	float shockWaveShake_ = 0.4f;        // 広がり始めのカメラの揺れ幅（広がるにつれて弱くなる）

	// -- 3か所爆発(kThreeExplosion) --
	int32_t explosionCount_ = 3;          // 数
	float explosionWindupTime_ = 0.5f;    // ボスの予兆
	float explosionRadius_ = 3.0f;        // 爆発の半径
	float explosionDelay_ = 1.2f;         // 予兆が出てから爆発するまで
	float explosionActiveTime_ = 0.3f;    // 爆発している時間
	float explosionRecoveryTime_ = 0.5f;  // 硬直
	float explosionCooldown_ = 1.5f;      // 次の攻撃まで

	// -- 地雷(kMine) --
	int32_t mineCount_ = 2;             // 数
	float mineWindupTime_ = 0.5f;       // 予兆
	float mineRecoveryTime_ = 0.5f;     // 硬直
	float mineCooldown_ = 1.5f;         // 次の攻撃まで
	float mineThrowInterval_ = 0.2f;    // 1個ずつ投げる間隔
	float mineThrowHeight_ = 2.0f;      // ボスの位置からどれだけ上から投げるか

	Mine::Param mineParam_;             // 地雷の調整用の値

	// -- 柱落とし(kPillarRain)（横に付いた両手で地面を殴って降らせる） --
	float pillarRainWaitTime_ = 3.0f;    // 手が殴れなかった時に、これだけ待ったら降らせる
	float pillarRecoveryTime_ = 1.0f;    // 硬直
	float pillarCooldown_ = 1.5f;        // 次の攻撃まで
	float attackOffsetY_ = 0.0f;         // 攻撃中の高さのずれ（普段の高さに足す）
	bool isPillarAttackPending_ = false; // 次の攻撃で柱を落とすか（第2フェーズの最初と、砕かれた後）
	GameEngine::EffectObject* frostEffect_ = nullptr; // 凍っている時の冷気のエフェクト

	// -- 槍投げ(kPillarThrow) --
	float pillarThrowRate_ = 0.2f;       // 攻撃を選ぶ時に、この攻撃になる確率(0~1)
	int32_t pillarThrowCount_ = 3;       // 引き抜く本数
	float pillarPullTime_ = 0.8f;        // 引き抜いて持つ位置に着くまでの時間
	float pillarHoldHeight_ = 6.0f;      // ボスのどれだけ上で持つか
	float pillarHoldSpacing_ = 4.0f;     // 持っている槍同士の間隔
	float pillarAimTime_ = 0.7f;         // 1本ごとの狙う時間（予告の線が溜まる時間）
	float pillarThrowSpeed_ = 80.0f;     // 飛ぶ速さ
	float pillarLaunchHeight_ = 1.2f;    // 投げる高さ（地面から。プレイヤーの体の高さくらい）
	float pillarLaunchForward_ = 2.0f;   // 投げる位置の、ボスからの前の距離
	float pillarLaunchMoveTime_ = 0.35f; // 投げる位置へ下ろして、横に倒すまでの時間
	float pillarPullBackTime_ = 0.15f;   // 投げる直前に後ろへ引く時間（引き始めで狙いが決まる）
	float pillarPullBackDistance_ = 1.5f; // 投げる直前に後ろへ引く距離
	float pillarThrowLineWidth_ = 1.5f;  // 予告の線の幅
	float pillarThrowLineLength_ = 40.0f; // 予告の線の長さ
	float pillarThrowRecoveryTime_ = 0.8f; // 硬直
	float pillarThrowCooldown_ = 1.5f;   // 次の攻撃まで
	std::vector<IcePillar*> throwPillars_; // 持っている槍
	int32_t throwIndex_ = 0;             // 次に投げる槍の番号
	Vector3 pillarThrowDir_ = { 0.0f,0.0f,1.0f }; // 槍を投げる向き（横だけ）

	// -- 凍結 --
	// 凍結ゲージ
	FreezeGauge freezeGauge_;
	// 凍結ゲージの調整用の値
	FreezeGauge::Param freezeParam_;
	// 凍結の残り時間
	float freezeTimer_ = 0.0f;
	// 自然に解けた後、氷が溶けきるのを待っているか（その間は動かない）
	bool isThawWaiting_ = false;
	// 溶けきるまでの残り時間
	float thawWaitTimer_ = 0.0f;
	// やられのアニメーションを再生中か
	bool isHitAnimation_ = false;
	// 柱の管理
	PillarManager* pillarManager_ = nullptr;
	// 衝撃波の炎のパーティクル（GameSceneが作る）
	GameEngine::ParticleBehavior* shockWaveFire_ = nullptr;
	// 次の突進のダメージの倍率（使ったら1に戻す）
	float rushBonusRate_ = 1.0f;
	// やられのアニメーションの再生時間
	float hitAnimationTime_ = 0.0f;
	// 凍結が解けた後の間隔
	float afterFreezeInterval_ = 1.0f;
	// 弾1発のダメージ
	float bulletDamage_ = 2.0f;

	// -- 凍結の氷 --
	// 段階1・2の氷のマテリアル（別々に溶かせるように分ける）
	GameEngine::IceMaterial ice1Material_;
	GameEngine::IceMaterial ice2Material_;
	// 段階1・2の氷
	std::unique_ptr<GameEngine::ModelComponent> ice1Component_;
	std::unique_ptr<GameEngine::ModelComponent> ice2Component_;
	// 段階1・2の氷の見え具合（0で消えている、1で全部見えている）
	float ice1Visibility_ = 0.0f;
	float ice2Visibility_ = 0.0f;
	// 凍結時の氷（突進で砕ける）
	std::unique_ptr<GameEngine::DestructibleObject> frozenIce_;
	// 凍結時の氷を出すか
	bool isFrozenIceVisible_ = false;
	// 凍結時の氷が砕けたか
	bool isFrozenIceBroken_ = false;
	// 消える途中か
	bool isFrozenIceLeaving_ = false;
	// 消えるまでの残り時間
	float frozenIceTimer_ = 0.0f;
	// 溶かすのにかける時間
	float frozenIceFadeTime_ = 1.0f;
	// 突進で砕く時のダメージ量
	float shatterDamage_ = 100.0f;
	// 突進で砕く時の範囲
	float shatterRadius_ = 8.0f;
	// 砕けた破片が消えるまでの時間
	float shatterShowTime_ = 3.0f;
	// 破片が溶けて消えるのにかける時間
	float shatterFadeTime_ = 1.0f;
	// 砕かれずに解けた時に溶けて消える時間
	float thawFadeTime_ = 0.5f;
	// 段階1・2の氷が出る・消える時間
	float stageIceFadeTime_ = 0.2f;
	// 砕けた破片が消える時に地面へ沈む深さ
	float shatterSinkDepth_ = 2.0f;
	// 消え始めた時の氷の位置・大きさ（ここから縮む・沈む）
	Transform frozenIceLeaveTransform_{};

	// -- 死亡 --
	// 死亡演出の時間
	float destroyTime_ = 2.0f;
	// とどめのスローの強さ（時間の速さ）
	float deathSlowTimeScale_ = 0.05f;
	// スローのまま保つ時間（実時間）
	float deathSlowHoldTime_ = 0.6f;
	// 震えながら小さく爆発する時間
	float deathShakeTime_ = 2.0f;
	// 震えの強さ（最後に向けて強くなる）
	float deathShakeAmount_ = 0.25f;
	// 小さい爆発の間隔（最初）
	float deathBlastIntervalStart_ = 0.3f;
	// 小さい爆発の間隔（最後）
	float deathBlastIntervalEnd_ = 0.08f;
	// 小さい爆発の位置の広がり（体の大きさの何倍か）
	float deathBlastSpread_ = 1.0f;
	// 次の小さい爆発までの時間
	float deathBlastTimer_ = 0.0f;
	// 小さい爆発で揺らすカメラの強さ
	float deathSmallShake_ = 0.15f;
	// 大きな爆発の後、カメラが戻り始めるまでの時間
	float deathBlastTime_ = 1.5f;
	// 大きな爆発の炎の広がり
	float deathBlastRadius_ = 6.0f;
	// 大きな爆発の炎を出し続ける時間
	float deathFireTime_ = 0.4f;
	// 大きな爆発で揺らすカメラの強さ
	float deathBigShake_ = 0.8f;
	// 大きな爆発で揺らす時間
	float deathBigShakeTime_ = 0.6f;
	// 閃光が消えるまでの時間
	float deathFlashTime_ = 0.6f;
	// 震え始めた時の位置（ここを中心に震える）
	Vector3 deathBasePos_{};
	// 死亡演出を大爆発の所で止めておくか
	bool isDeathMovieHold_ = false;

	// -- 見た目 --
	// 色で状態を表すか（本番のモデルではオフ）
	bool isTintColor_ = false;
	Vector4 normalColor_ = { 0.8f,0.8f,0.9f,1.0f };
	Vector4 freezeColor_ = { 0.4f,0.8f,1.0f,1.0f };
	Vector4 breakColor_ = { 1.0f,1.0f,1.0f,1.0f };
};
