#pragma once
#include <Engine.h>
#include "IGameObject.h"
#include "ModelComponent.h"
#include "Collider.h"
#include "IceMaterial.h"

#include "Application/Boss/Attack/AttackRangeIndicator.h"

namespace GameEngine { class EffectObject; }

// 柱の調整用の値（PillarManagerが持ってエディタに登録する）
struct PillarParam {
	// -- 凍結 --
	// 凍るまでに当てる弾の数
	int32_t hitsToFreeze = 3;
	// 凍ってから解けるまでの時間（1発当たると満タンに戻る）
	float thawTime = 8.0f;

	// -- 落下 --
	// 落ちる前の予告の時間
	float warningTime = 0.8f;
	// どれだけ上から落ちてくるか
	float dropHeight = 30.0f;
	// 落ちる速さ
	float dropSpeed = 90.0f;
	// 刺さった時にダメージを与える半径
	float landingRadius = 1.6f;
	// 刺さった時のダメージの当たり判定が出ている時間
	float landingHitTime = 0.1f;
	// 地面の高さ
	float groundHeight = 0.0f;
	// 刺さった時のカメラの揺れ幅
	float landShake = 0.4f;
	// 刺さった時のカメラの揺れる時間
	float landShakeTime = 0.25f;

	// -- 投げられた時（ボスの槍投げ） --
	// 当たり判定の半径
	float throwHitRadius = 1.2f;
	// 飛ぶ時の傾き（柱の先を進む方向へ向ける。向きが逆なら符号を変える）
	float throwPitch = 1.5708f;
	// これだけ飛んだら砕ける
	float throwMaxDistance = 90.0f;
	// 砕けた時のカメラの揺れ幅
	float throwBreakShake = 0.25f;
	// 砕けた時のカメラの揺れる時間
	float throwBreakShakeTime = 0.2f;

	// -- 見た目・当たり判定 --
	// 柱の大きさ
	float scale = 1.0f;
	// 高さだけの倍率（太さはそのままで高くする）
	float heightScale = 1.5f;
	// 太さだけの倍率（高さはそのままで太くする）
	float widthScale = 1.3f;
	// モデルの高さ（倍率を掛ける前。ゲージを出す位置に使う）
	float modelHeight = 5.6f;
	// 凍った時に重ねる氷の大きさ（柱に対する倍率）
	float iceScale = 1.15f;
	// 弾を受ける当たり判定の半径
	float colliderRadius = 0.9f;
	// 柱の真ん中の高さ（突進先に使う）
	float centerHeight = 2.4f;
	// 弾を受ける当たり判定の高さ（根元から。倍率は掛けない）
	float colliderHeight = 3.6f;
	// 砕けて消えるまでの時間
	float breakTime = 0.15f;
};

/// <summary>
/// 凍らせられる柱（手やボスが上から落としてくる）
/// 凍らせておくと、突進の時に連鎖して砕ける
/// </summary>
class IcePillar : public GameEngine::IGameObject {
public:
	IcePillar(GameEngine::Model* model, GameEngine::Model* circleModel, GameEngine::Model* rectModel, const PillarParam* param);
	~IcePillar() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

	/// <summary>
	/// 落下を始める（予告を出してから落ちてくる）
	/// </summary>
	/// <param name="groundPos">刺さる位置（地面）</param>
	/// <param name="startDelay">予告を出し始めるまでの時間</param>
	void StartDrop(const Vector3& groundPos, float startDelay = 0.0f);

	/// <summary>
	/// 落とさずに、最初から刺さった状態で置く（揺れ・砂埃・音は出さない）
	/// </summary>
	/// <param name="groundPos">置く地面の位置</param>
	void PlaceStanding(const Vector3& groundPos);

	/// <summary>
	/// 砕く（縮んで消える。落ちる前ならそのまま消える）
	/// </summary>
	void Break();

	/// <summary>
	/// エフェクトを出さずに、すぐに消す（ムービーに入る時）
	/// </summary>
	void Clear();

	// 使われているか（予告・落下・立っている・砕けている途中）
	bool IsActive() const { return state_ != State::kNone; }
	// 立っているか
	bool IsStanding() const { return state_ == State::kStanding; }
	// 凍っているか
	bool IsFrozen() const { return state_ == State::kStanding && isFrozen_; }
	// 地面の位置
	const Vector3& GetGroundPos() const { return groundPos_; }
	// 柱の真ん中の位置（突進先）
	Vector3 GetCenter() const;
	// 弾を受ける当たり判定の位置
	Vector3 GetColliderPos() const;
	// 柱のてっぺんの位置（ゲージ表示用）
	Vector3 GetTopPos() const;
	// 落ちる前か（予告・落下中）
	bool IsDropping() const { return state_ == State::kWarning || state_ == State::kFalling; }
	// ボスが引き抜けるか（立っていて、凍っていない）
	bool CanPull() const { return state_ == State::kStanding && !isFrozen_; }
	// ボスに引き抜かれて浮いているか（まだ投げられていない）
	bool IsHeld() const { return state_ == State::kPulled; }

	/// <summary>
	/// ボスに引き抜かれる（地面から浮き上がって、持つ位置まで動く）
	/// </summary>
	/// <param name="holdPos">持たれる位置</param>
	/// <param name="pullTime">持つ位置に着くまでの時間</param>
	void StartPull(const Vector3& holdPos, float pullTime);

	/// <summary>
	/// 持たれる位置を変える（ボスに合わせて毎フレーム）
	/// </summary>
	void SetHoldPos(const Vector3& holdPos) { holdPos_ = holdPos; }

	/// <summary>
	/// 持たれる位置を、今の位置から時間をかけて動かす（投げる位置へ下ろす時）
	/// </summary>
	/// <param name="holdPos">新しく持たれる位置</param>
	/// <param name="moveTime">着くまでの時間</param>
	void MoveHoldPos(const Vector3& holdPos, float moveTime);

	/// <summary>
	/// 持たれている間に、先を狙う向きへ向けて横に倒す
	/// </summary>
	/// <param name="dir">狙う向き</param>
	/// <param name="tiltRate">倒れ具合(0で立ったまま、1で横倒し)</param>
	void SetAim(const Vector3& dir, float tiltRate);

	/// <summary>
	/// 投げられる（まっすぐ飛んで、プレイヤーか地面に当たるか、遠くまで飛んだら砕ける）
	/// </summary>
	/// <param name="dir">飛ぶ向き</param>
	/// <param name="speed">飛ぶ速さ</param>
	/// <param name="wallCenter">壁の真ん中</param>
	/// <param name="wallRadius">壁の半径（柱の先がここまで来たら砕ける）</param>
	void Throw(const Vector3& dir, float speed, const Vector3& wallCenter, float wallRadius);
	// 凍結ゲージの溜まり具合(0~1)
	float GetFreezeRate() const;
	// 解けるまでの残り時間の割合(0~1)
	float GetThawRate() const;
	// 何番目に落ちてきたか（古い柱を探す用）
	uint32_t GetSpawnOrder() const { return spawnOrder_; }
	void SetSpawnOrder(uint32_t order) { spawnOrder_ = order; }

private:
	// 状態
	enum class State {
		kNone,     // 使われていない
		kWarning,  // 落ちる前の予告
		kFalling,  // 落ちている
		kStanding, // 立っている
		kBreaking, // 砕けて消えている途中
		kPulled,   // ボスに引き抜かれて浮いている
		kThrown,   // ボスに投げられて飛んでいる
	};

	// 投げられて飛んでいる時の、柱の真ん中の位置
	Vector3 GetThrownCenter() const;
	// 投げられて飛んでいる時の、柱の先の位置
	Vector3 GetThrownTipPos() const;

	// 弾が当たった
	void OnCollision(const GameEngine::CollisionResult& result);
	// 刺さった
	void Land();

private:
	// 調整用の値
	const PillarParam* param_ = nullptr;
	// 状態
	State state_ = State::kNone;
	// 状態の経過時間
	float stateTimer_ = 0.0f;
	// 何番目に落ちてきたか
	uint32_t spawnOrder_ = 0;
	// 予告を出し始めるまでの時間
	float startDelay_ = 0.0f;

	// 柱のモデル
	GameEngine::ModelComponent modelComponent_;
	// 凍った時に重ねる氷
	GameEngine::ModelComponent iceComponent_;
	// 氷のマテリアル
	GameEngine::IceMaterial iceMaterial_;
	// 落下地点の予告
	AttackRangeIndicator indicator_;

	// 弾を受ける当たり判定
	GameEngine::SphereCollider bodyCollider_;
	// 刺さった時のダメージの当たり判定
	GameEngine::SphereCollider landingCollider_;
	// 刺さる位置
	Vector3 groundPos_ = { 0.0f,0.0f,0.0f };
	// 向き（落ちるたびにばらばらにする）
	float rotateY_ = 0.0f;
	// 傾き（投げられた時に先を進む方向へ向ける）
	float rotateX_ = 0.0f;

	// -- ボスに引き抜かれる・投げられる --
	// 引き抜かれ始めた位置
	Vector3 pullStartPos_ = { 0.0f,0.0f,0.0f };
	// 持たれる位置
	Vector3 holdPos_ = { 0.0f,0.0f,0.0f };
	// 持つ位置に着くまでの時間
	float pullTime_ = 0.8f;
	// 飛ぶ向き
	Vector3 throwDir_ = { 0.0f,0.0f,1.0f };
	// 飛ぶ速さ
	float throwSpeed_ = 40.0f;
	// 飛んだ距離
	float throwMoved_ = 0.0f;
	// 壁の真ん中
	Vector3 wallCenter_ = { 0.0f,0.0f,0.0f };
	// 壁の半径
	float wallRadius_ = 1000.0f;

	// -- 凍結 --
	// 凍っているか
	bool isFrozen_ = false;
	// 当たった弾の数
	int32_t hitCount_ = 0;
	// 解けるまでの残り時間
	float thawTimer_ = 0.0f;
	// 凍っている時の冷気のエフェクト
	GameEngine::EffectObject* frostEffect_ = nullptr;
};
