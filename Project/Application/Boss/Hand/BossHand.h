#pragma once
#include <Engine.h>
#include "IGameObject.h"
#include "ModelComponent.h"
#include "Collider.h"
#include "GameObjectManager.h"
#include "Animator.h"
#include "IceMaterial.h"
#include "DestructibleObject.h"

#include <map>
#include <memory>
#include <string>
#include <algorithm>

#include "Application/Boss/BossModels.h"
#include "Application/Boss/FreezeGauge.h"
#include "Application/Boss/Attack/AttackRangeIndicator.h"
#include "Application/Player/IRushTarget.h"

class Player;
namespace GameEngine { class EffectObject; }
class PillarManager;

// 左右どっちの手か
enum class HandSide {
	kLeft,
	kRight,
};

// 手が実際に行う動き（同時攻撃はHandControllerが分解してこれを渡す）
enum class HandActionType {
	kSlam,       // たたきつけ
	kPunch,      // パンチ（一直線の突進）
	kShotHoming, // 3連時間差追尾射撃
	kShot,       // 5連時間差射撃
	kPincer,     // 挟み撃ち（片手分）
	kPairShot,   // 交互射撃（片手分）
	kPillarDrop, // 柱落とし（片手分。手を掲げて振り下ろす）
	kGroundPunch, // 地面殴り（第2フェーズの柱落とし。その場で振り上げてグーで地面を殴る）

	kCount,
};

// 手の調整用の値（両手で共有。HandControllerが持ってエディタに登録する）
struct HandParam {
	// -- 共通 --
	// 待機位置（ボスからのずれ。xは左手基準で、右手は反転）
	Vector3 homeOffset = { 5.0f, 0.0f, -2.0f };
	// 待機中の高さ
	float homeHeight = 2.5f;
	// 第2フェーズでボスの横に付く位置（ボスから見て。xは横、yは高さ、zは前。左右は反転）
	// 弾が当たらないことが分かるように、第1フェーズより高く浮かせる
	Vector3 attachOffset = { 5.5f, 3.0f, 0.5f };
	// 待機位置へ追いつく速さ
	float followSpeed = 5.0f;
	// ふわふわの揺れ幅
	float floatAmplitude = 0.3f;
	// ふわふわの速さ
	float floatSpeed = 2.0f;
	// 8の字に揺れる横幅
	float swayWidth = 2.0f;
	// 8の字に揺れる奥行き
	float swayDepth = 1.0f;
	// 8の字に揺れる速さ
	float swaySpeed = 0.6f;
	// 指鉄砲の時にプレイヤーの方へ回る速さ
	float shotTurnSpeed = 15.0f;
	// 指鉄砲の時の向きの補正（指先が正面からずれている時用。ラジアン）
	float shotYawOffset = 0.0f;
	// 弾が出る位置（手から見た位置。zが指先の方向、yが上、xが横。手の大きさを掛けて使う）
	Vector3 muzzleOffset = { 0.0f,0.0f,0.0f };
	// 手の大きさ
	float scale = 1.0f;
	// 手の当たり判定の半径（弾を受ける）
	float bodyRadius = 1.0f;
	// 攻撃の当たり判定の半径（薙ぎ払い・挟み撃ち）
	float attackRadius = 1.2f;
	// 地面の高さ
	float groundHeight = 0.0f;
	// 攻撃後に待機位置へ戻る時間
	float returnTime = 0.6f;
	// ステージの壁からどれだけ内側までしか行けないか（手の大きさ分）
	float arenaMargin = 1.5f;

	// -- たたきつけ --
	// 構える高さ
	float slamHeight = 6.0f;
	// 予兆の時間
	float slamWindupTime = 1.2f;
	// 予兆のうちプレイヤーを追いかける割合
	float slamTrackRatio = 0.7f;
	// 構える位置へ寄る速さ
	float slamTrackSpeed = 8.0f;
	// 落ちる速さ
	float slamFallSpeed = 40.0f;
	// 攻撃範囲の半径
	float slamRadius = 3.0f;
	// 当たり判定が出ている時間
	float slamHitTime = 0.15f;
	// 硬直
	float slamRecoveryTime = 0.8f;
	// 構えている間の揺れの最大の幅（落ちる直前に一番大きくなる）
	float slamShakeMax = 0.35f;
	// 構えている間の揺れの速さ
	float slamShakeSpeed = 45.0f;
	// 着地した時のカメラの揺れ幅
	float slamLandShake = 0.5f;
	// 着地した時のカメラの揺れる時間
	float slamLandShakeTime = 0.25f;

	// -- パンチ（一直線の突進） --
	// プレイヤーからどれだけ横で構えるか
	float punchStartDistance = 10.0f;
	// 突っ込む高さ
	float punchHeight = 1.0f;
	// 予兆の時間
	float punchWindupTime = 1.0f;
	// 突っ込む長さ
	float punchLength = 20.0f;
	// 突っ込む速さ
	float punchSpeed = 25.0f;
	// 硬直
	float punchRecoveryTime = 0.6f;

	// -- 3連時間差追尾射撃 --
	// 撃つ数
	int32_t homingShotCount = 3;
	// 予兆の時間
	float homingShotWindupTime = 0.5f;
	// 撃つ間隔
	float homingShotInterval = 0.3f;
	// 弾の速さ
	float homingShotSpeed = 8.0f;
	// 曲がる速さ（ラジアン/秒）
	float homingShotTurnSpeed = 1.5f;
	// 追尾する時間
	float homingShotTime = 2.0f;
	// 硬直
	float homingShotRecoveryTime = 0.6f;

	// -- 5連時間差射撃 --
	// 撃つ数
	int32_t shotCount = 5;
	// 予兆の時間
	float shotWindupTime = 0.3f;
	// 弾を出す間隔
	float shotSpawnInterval = 0.15f;
	// 全部出してから発射するまでの時間
	float shotReleaseDelay = 0.4f;
	// 弾を並べる扇の角度（ラジアン）
	float shotSpreadAngle = 1.2f;
	// 弾を並べる手からの距離
	float shotSpawnDistance = 1.5f;
	// 弾の速さ
	float shotSpeed = 14.0f;
	// 硬直
	float shotRecoveryTime = 0.6f;

	// -- 挟み撃ち --
	// プレイヤーからどれだけ横で構えるか
	float pincerDistance = 8.0f;
	// 挟む高さ
	float pincerHeight = 1.0f;
	// 予兆の時間
	float pincerWindupTime = 1.0f;
	// 挟む時間（構えてから真ん中でぶつかるまで）
	float pincerActionTime = 0.25f;
	// ぶつかった時の、真ん中から手の中心までの距離（見た目で隙間が消えるように合わせる）
	float pincerContactGap = 1.0f;
	// 硬直
	float pincerRecoveryTime = 0.8f;

	// -- 交互射撃 --
	// 片手で撃つ数
	int32_t pairShotCount = 5;
	// 予兆の時間
	float pairShotWindupTime = 0.3f;
	// 片手の撃つ間隔
	float pairShotInterval = 0.3f;
	// 弾の速さ
	float pairShotSpeed = 12.0f;
	// 硬直
	float pairShotRecoveryTime = 0.5f;

	// -- 柱落とし --
	// 手を掲げる高さ
	float pillarRaiseHeight = 4.0f;
	// 手を掲げる時間（終わったら柱が落ち始める）
	float pillarWindupTime = 0.8f;
	// 振り下ろす時間
	float pillarSwingTime = 0.15f;
	// 硬直
	float pillarRecoveryTime = 1.0f;
	// 地面を殴れなかった時に、これだけ待ったら柱を降らせる
	float pillarAttackWaitTime = 3.0f;

	// -- 地面殴り（第2フェーズの柱落とし） --
	// 振り上げる高さ
	float groundPunchRaiseHeight = 4.0f;
	// 振り上げる時間（揺れがだんだん大きくなる）
	float groundPunchWindupTime = 0.8f;
	// 振り下ろす速さ
	float groundPunchFallSpeed = 50.0f;
	// 殴った後の硬直
	float groundPunchRecoveryTime = 0.8f;
	// 殴った時のカメラの揺れ幅
	float groundPunchShake = 0.8f;
	// 殴った時のカメラの揺れる時間
	float groundPunchShakeTime = 0.35f;

	// -- 弾共通 --
	// 弾の大きさ
	float bulletScale = 0.4f;
	// 弾の寿命
	float bulletLifeTime = 5.0f;

	// -- 体力 --
	// 最大HP
	float maxHp = 300.0f;
	// 弾1発のダメージ
	float bulletDamage = 2.0f;
	// 凍結破壊のダメージ（2回砕くと倒れるくらい）
	float breakDamage = 160.0f;

	// -- 凍結 --
	// 凍結が自然に解けるまでの時間
	float freezeDuration = 5.0f;
	// 凍結ゲージ
	FreezeGauge::Param freeze;

	// -- 凍結の氷 --
	// 突進で砕く時のダメージ量
	float shatterDamage = 100.0f;
	// 突進で砕く時の範囲
	float shatterRadius = 6.0f;
	// 砕けた破片が消えるまでの時間
	float shatterShowTime = 3.0f;
	// 破片が溶けて消えるのにかける時間（消える直前のこの時間で溶かす）
	float shatterFadeTime = 1.0f;
	// 砕かれずに解けた時に溶けて消える時間
	float thawFadeTime = 0.5f;
	// 段階1・2の氷が出る・消える時間
	float stageIceFadeTime = 0.2f;
	// 砕けた破片が消える時に地面へ沈む深さ
	float shatterSinkDepth = 1.5f;

	// -- 見た目 --
	// 色で状態を表すか（本番のモデルは氷で表すのでオフ）
	bool isTintColor = false;
	// 普段の色
	Vector4 normalColor = { 0.9f,0.9f,0.9f,1.0f };
	// 凍った色
	Vector4 freezeColor = { 0.4f,0.8f,1.0f,1.0f };
	// 気絶中の色
	Vector4 stunColor = { 0.3f,0.3f,0.35f,1.0f };
};

/// <summary>
/// ボスの手（左右で同じクラスを使う）
/// </summary>
class BossHand : public GameEngine::IGameObject, public IRushTarget {
public:
	BossHand(HandSide side, const BossModels& models, GameEngine::GameObjectManager* gameObjectManager, const Player* player, const HandParam* param);
	~BossHand() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

	// 状態
	enum class State {
		kIdle,   // 待機（待機位置でふわふわ）
		kAttack, // 攻撃中
		kFreeze, // 凍結中（突進待ち）
		kStun,   // 気絶（倒れたまま）
		kAppearance, // 登場（上から降りてくる）
		kRecover,    // 立ち直り（やられた後・解けた後、少しの間動かない）

		kCount,
	};

	// 攻撃の段階
	enum class AttackStep {
		kWait,     // 始まるまで待つ（交互射撃のずらし用）
		kWindup,   // 予兆
		kAction,   // 実行
		kRecovery, // 硬直
		kReturn,   // 待機位置へ戻る
	};

	/// <summary>
	/// 攻撃を始める
	/// </summary>
	/// <param name="type">動きの種類</param>
	/// <param name="startDelay">始まるまで待つ時間</param>
	void StartAction(HandActionType type, float startDelay = 0.0f);

	/// <summary>
	/// 凍結破壊（突進が当たった時に呼ぶ。凍結中じゃなければ何もしない）
	/// 大ダメージを受けて、HPが残っていれば氷が解けてまた動き出す
	/// </summary>
	/// <returns>砕けたか</returns>
	bool BreakFreeze();

	/// <summary>
	/// 氷や予告を全部すぐに消す（ムービーに入る時）
	/// </summary>
	void ClearForMovie();

	/// <summary>
	/// 無理やり凍らせる（デバッグ用）
	/// </summary>
	void ForceFreeze();

	/// <summary>
	/// 登場（待機位置の上から降りてくる）
	/// </summary>
	/// <param name="height">どれだけ上から降りてくるか</param>
	/// <param name="time">降りてくる時間</param>
	void StartAppearance(float height, float time);

	/// <summary>
	/// 登場を終えて待機にする（それまでは降りきっても待機位置で止まったまま）
	/// </summary>
	void EndAppearance();

	/// <summary>
	/// 第2フェーズでボスの横に付く（倒れていても起き上がって、上から降りてくる）
	/// </summary>
	/// <param name="height">どれだけ上から降りてくるか</param>
	/// <param name="time">降りてくる時間</param>
	void StartAttach(float height, float time);

	// 第2フェーズでボスの横に付いているか（凍らない・弾が当たらない）
	bool IsAttached() const { return isAttached_; }

	/// <summary>
	/// 待機位置を設定（ボスの位置から毎フレーム決める）
	/// </summary>
	void SetHomePosition(const Vector3& pos) { homePos_ = pos; }

	/// <summary>
	/// ステージ（円）の範囲を設定（ボスから毎フレーム受け取る）
	/// </summary>
	void SetArena(const Vector3& center, float radius) { arenaCenter_ = center; arenaRadius_ = radius; }

	// 状態を取得
	State GetState() const { return state_; }
	// 待機中か
	bool IsIdle() const { return state_ == State::kIdle; }
	// 凍結中か
	bool IsFreeze() const { return state_ == State::kFreeze; }
	// 気絶中か
	bool IsStun() const { return state_ == State::kStun; }
	// 登場中か
	bool IsAppearance() const { return state_ == State::kAppearance; }
	// 立ち直り中か
	bool IsRecovering() const { return state_ == State::kRecover; }
	// 砕かれたか（1回聞いたら元に戻る。HandControllerが柱攻撃を出すのに使う）
	bool ConsumeBroken();
	// 地面殴りで地面を殴ったか（1回聞いたら元に戻る。ボスが柱を降らせるのに使う）
	bool ConsumePunchLanded();
	// 攻撃の後に待機位置へ戻っているところか
	bool IsReturning() const { return state_ == State::kAttack && step_ == AttackStep::kReturn; }
	// 位置を取得
	const Vector3& GetPos() const { return modelComponent_.worldTransform_.transform_.translate; }
	// どっちの手か
	HandSide GetSide() const { return side_; }
	// 降りてくる途中でも、待機位置まで降ろしきって待機にする（ムービーをスキップした時）
	void FinishAppearance();
	// 見えなくする（ボスの死亡演出で、本体と一緒に消える）
	void SetHidden(bool isHidden) { isHidden_ = isHidden; }

	// 弾を受ける当たり判定を出すか（タイトル・チュートリアルで隠している間は切る。
	// 止めている間は当たり判定が原点に残って、弾を吸ってしまうため）
	void SetBodyColliderActive(bool isActive) { bodyCollider_.SetActive(isActive); }
	// 凍結ゲージを取得
	const FreezeGauge& GetFreezeGauge() const { return freezeGauge_; }
	// HPを取得
	float GetHp() const { return hp_; }
	// 最大HPを取得
	float GetMaxHp() const { return param_->maxHp; }

	// -- 突進で割られる側 --
	// 凍っていれば突進できる
	bool CanRush() const override { return state_ == State::kFreeze; }
	// 突進先の位置
	Vector3 GetRushPosition() const override { return GetPos(); }
	// 手の大きさ
	float GetRushRadius() const override { return param_->bodyRadius; }
	// 突進が当たったら砕ける
	void OnRushHit() override { BreakFreeze(); }
	// 次の突進のダメージの倍率
	void SetRushBonusRate(float rate) override { rushBonusRate_ = rate; }

	// 柱の管理を設定（砕かれた後に柱を落とす）
	void SetPillarManager(PillarManager* pillarManager) { pillarManager_ = pillarManager; }
	// 凍結が解けるまでの残り時間の割合
	float GetRushTimeRate() const override { return (param_->freezeDuration > 0.0f) ? (std::max)(freezeTimer_ / param_->freezeDuration, 0.0f) : 0.0f; }

private:
	// どっちの手か
	HandSide side_ = HandSide::kRight;
	// 見えなくしているか
	bool isHidden_ = false;
	// 左なら1、右なら-1（ボスから見た左右）
	float sideSign_ = 1.0f;

	// 調整用の値
	const HandParam* param_ = nullptr;
	// 使うモデル
	BossModels models_;
	// 弾などを生成する機能
	GameEngine::GameObjectManager* gameObjectManager_ = nullptr;
	// プレイヤー
	const Player* player_ = nullptr;

	// モデル
	GameEngine::ModelComponent modelComponent_;
	// 弾を受ける当たり判定
	GameEngine::SphereCollider bodyCollider_;
	// 攻撃の当たり判定
	GameEngine::SphereCollider attackCollider_;
	// 攻撃範囲表示
	AttackRangeIndicator indicator_;
	// 凍結ゲージ
	FreezeGauge freezeGauge_;

	// 状態
	State state_ = State::kIdle;

	// HP
	float hp_ = 0.0f;

	// -- 攻撃に関する変数 --
	// 今の動き
	HandActionType actionType_ = HandActionType::kSlam;
	// 攻撃の段階
	AttackStep step_ = AttackStep::kWait;
	// 段階の経過時間
	float stepTimer_ = 0.0f;
	// 段階が変わった最初のフレームか
	bool isStepFirstFrame_ = false;
	// 始まるまで待つ時間
	float startDelay_ = 0.0f;
	// 攻撃の始点
	Vector3 actionStartPos_ = { 0.0f,0.0f,0.0f };
	// 攻撃の目標
	Vector3 actionTargetPos_ = { 0.0f,0.0f,0.0f };
	// 攻撃の向き
	Vector3 actionDir_ = { 0.0f,0.0f,1.0f };
	// 攻撃中に進んだ距離
	float actionMoved_ = 0.0f;
	// 攻撃で進む長さ（構える位置がステージの端で押し戻された時に変わる）
	float actionLength_ = 0.0f;
	// 撃った弾の数
	int32_t shotIndex_ = 0;
	// 次の弾までの時間
	float shotTimer_ = 0.0f;
	// たたきつけが地面に着いたか
	bool isSlamLanded_ = false;
	// 地面殴りで地面を殴ったことを、まだボスに知らせていないか
	bool isPunchLanded_ = false;
	// 構えている間の揺れのずれ（毎フレーム外してから付け直す）
	Vector3 windupShakeOffset_ = { 0.0f,0.0f,0.0f };

	// -- 移動に関する変数 --
	// 待機位置
	Vector3 homePos_ = { 0.0f,0.0f,0.0f };
	// 戻り始めた位置
	Vector3 returnStartPos_ = { 0.0f,0.0f,0.0f };
	// ふわふわ用の時間
	float floatTimer_ = 0.0f;

	// -- 登場 --
	// 経過時間
	float appearanceTimer_ = 0.0f;
	// 降りてくる時間（ボスから受け取る）
	float appearanceTime_ = 0.0f;
	// どれだけ上から降りてくるか（ボスから受け取る）
	float appearanceHeight_ = 0.0f;

	// -- アニメーション --
	// 手のアニメーション（名前→データ）
	const std::map<std::string, AnimationData>* animations_ = nullptr;
	// 手のアニメーションの再生
	std::unique_ptr<GameEngine::Animator> animator_;
	// 今再生しているアニメーションの名前
	std::string currentAnimation_;
	// 今再生しているアニメーションのデータ
	const AnimationData* currentAnimationData_ = nullptr;
	// 再生時間（切り替えで0に戻す。手と氷に同じ時間を渡す）
	float animationTime_ = 0.0f;
	// ループするか
	bool isAnimationLoop_ = true;

	// -- 凍結の氷 --
	// 氷のマテリアル（段階1用。段階2とは別にして、別々に溶かせるようにする）
	GameEngine::IceMaterial iceMaterial_;
	// 段階2の氷のマテリアル
	GameEngine::IceMaterial ice2Material_;
	// 段階1・2の氷の見え具合（0で消えている、1で全部見えている）
	float ice1Visibility_ = 0.0f;
	float ice2Visibility_ = 0.0f;
	// 段階1の氷（手と同じアニメーションを同時に再生する）
	std::unique_ptr<GameEngine::ModelComponent> ice1Component_;
	std::unique_ptr<GameEngine::Animator> ice1Animator_;
	// 段階2の氷
	std::unique_ptr<GameEngine::ModelComponent> ice2Component_;
	std::unique_ptr<GameEngine::Animator> ice2Animator_;
	// 凍結時の氷（突進で砕ける）
	std::unique_ptr<GameEngine::DestructibleObject> frozenIce_;
	// 凍結時の氷を出すか
	bool isFrozenIceVisible_ = false;
	// 凍結時の氷が砕けたか
	bool isFrozenIceBroken_ = false;
	// 消えるまでの残り時間（砕けた時・解けた時に数える）
	float frozenIceTimer_ = 0.0f;
	// 溶かすのにかける時間
	float frozenIceFadeTime_ = 1.0f;
	// 消える途中か
	bool isFrozenIceLeaving_ = false;
	// 消え始めた時の氷の位置・大きさ（ここから縮む・沈む）
	Transform frozenIceLeaveTransform_{};

	// -- ステージ --
	// ステージ（円）の中心
	Vector3 arenaCenter_ = { 0.0f,0.0f,0.0f };
	// ステージ（円）の半径
	float arenaRadius_ = 1000.0f;

	// -- 凍結に関する変数 --
	// 凍結が解けるまでの時間
	float freezeTimer_ = 0.0f;
	// 立ち直るまでの残り時間
	float recoverTimer_ = 0.0f;
	// 砕かれたことをまだHandControllerに知らせていないか
	bool isBrokenNotice_ = false;
	// 第2フェーズでボスの横に付いているか
	bool isAttached_ = false;

	// -- エフェクト（出していない時はnullptr） --
	// 凍っている時の冷気
	GameEngine::EffectObject* frostEffect_ = nullptr;
	// 横払いの砂埃
	GameEngine::EffectObject* sweepDustEffect_ = nullptr;
	// 挟み撃ちの砂埃
	GameEngine::EffectObject* pincerDustEffect_ = nullptr;
	// 柱の管理
	PillarManager* pillarManager_ = nullptr;
	// 次の突進のダメージの倍率（使ったら1に戻す）
	float rushBonusRate_ = 1.0f;

private:

	// 待機
	void UpdateIdle(float deltaTime);
	// 攻撃
	void UpdateAttack(float deltaTime);
	// 凍結
	void UpdateFreeze(float deltaTime);
	// 気絶
	void UpdateStun(float deltaTime);
	// 登場
	void UpdateAppearance(float deltaTime);
	// 立ち直り
	void UpdateRecover(float deltaTime);

	// 射撃（指鉄砲）の攻撃か
	bool IsShotAction() const;
	// プレイヤーの方へ回る（左右の向きだけ）
	void TurnToPlayer(float deltaTime);

	// -- 攻撃ごとの処理 --
	void UpdateSlam(float deltaTime);
	void UpdatePunch(float deltaTime);
	void UpdateShotHoming(float deltaTime);
	void UpdateShot(float deltaTime);
	void UpdatePincer(float deltaTime);
	void UpdatePairShot(float deltaTime);
	void UpdatePillarDrop(float deltaTime);
	void UpdateGroundPunch(float deltaTime);
	// 構えている間の揺れを外す（位置を動かす前に呼ぶ）
	void RemoveWindupShake();
	// 構えている間の揺れを付ける（rateは0~1。大きいほど大きく揺れる）
	void AddWindupShake(float rate);
	// 待機位置へ戻る
	void UpdateReturn(float deltaTime);

	// 攻撃の段階を変える
	void ChangeStep(AttackStep step);
	// 攻撃を終えて戻り始める
	void BeginReturn();

	// 凍結する
	void EnterFreeze();
	// 凍結が解ける
	void Thaw();

	// ダメージを受ける（0になったら気絶）
	void TakeDamage(float damage);
	// 気絶する（もう起きない）
	void EnterStun();
	// 凍結の氷を砕く（突進で砕いた時と、凍ったまま倒された時）
	void ShatterIce();

	// 攻撃の当たり判定を出す・消す
	void SetAttackHit(bool isActive, float radius = 0.0f);

	// ステージの中か
	bool IsInArena(const Vector3& pos) const;
	// ステージの外に出ないように押し戻す
	void ClampToArena(Vector3& pos) const;
	// 挟み撃ちの真ん中を、両手の構えがステージに入る所まで内側に寄せる
	void ClampPincerCenter(Vector3& center) const;
	// エフェクト（冷気・砂埃）を出す・止める
	void UpdateEffects();

	// 弾を撃つ
	void FireBullet(const Vector3& position, const Vector3& direction, float speed, float waitTime, bool isAimOnRelease, float homingTurnSpeed, float homingTime);

	// プレイヤーの位置（地面の高さ）
	Vector3 GetPlayerGroundPos() const;
	// 弾が出る位置（手の向きと大きさに合わせて指先へずらす）
	Vector3 GetMuzzlePos() const;

	// 弾が当たった
	void OnCollision(const GameEngine::CollisionResult& result);

	// 色を更新
	void UpdateColor();

	// アニメーションを切り替える（isRestartがtrueなら同じものでも最初から）
	void PlayAnimation(const std::string& name, bool isLoop, bool isRestart = false);
	// アニメーションを進める（手と氷を同じだけ進める）
	void UpdateAnimation();
	// 氷を手に合わせる
	void UpdateIce(float deltaTime);
	// 氷の描画
	void DrawIce();
	// 氷のマテリアルを付ける
	void SetupIceComponent(GameEngine::ModelComponent& component, GameEngine::IceMaterial& material);
};
