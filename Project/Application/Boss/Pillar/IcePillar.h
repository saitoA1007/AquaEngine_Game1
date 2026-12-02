#pragma once
#include <Engine.h>
#include "IGameObject.h"
#include "ModelComponent.h"
#include "Collider.h"
#include "IceMaterial.h"

#include "Application/Boss/Attack/AttackRangeIndicator.h"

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
	/// 砕く（縮んで消える。落ちる前ならそのまま消える）
	/// </summary>
	void Break();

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
	};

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

	// -- 凍結 --
	// 凍っているか
	bool isFrozen_ = false;
	// 当たった弾の数
	int32_t hitCount_ = 0;
	// 解けるまでの残り時間
	float thawTimer_ = 0.0f;
};
