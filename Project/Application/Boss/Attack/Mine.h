#pragma once
#include <Engine.h>
#include "IGameObject.h"
#include "ModelComponent.h"
#include "Collider.h"

#include "Application/CollisionConfig.h"
#include "Application/Boss/BossModels.h"
#include "Application/Boss/Attack/AttackRangeIndicator.h"
#include "Application/Common/MovieCleanup.h"

/// <summary>
/// 地雷（ボスから山なりに投げられて着地し、踏むか時間切れで爆発する）
/// </summary>
namespace GameEngine { class EffectObject; }

class Mine : public GameEngine::IGameObject {
public:
	// 調整用の値（ボスが持ってエディタに登録する）
	struct Param {
		// 投げられてから着地するまでの時間
		float flightTime = 0.8f;
		// 山なりの高さ（始点と着地点の高い方からどれだけ上がるか）
		float arcHeight = 6.0f;
		// 飛んでいる間に回る速さ（ラジアン/秒）
		float spinSpeed = 12.0f;
		// 着地点の予告の大きさ（爆発の半径に対する割合）
		float landingMarkerRatio = 0.4f;
		// 置かれてから作動するまでの時間
		float armTime = 1.0f;
		// プレイヤーを感知する半径
		float triggerRadius = 1.5f;
		// 感知してから爆発するまでの時間
		float fuseTime = 0.6f;
		// 爆発の半径
		float explosionRadius = 3.5f;
		// 爆発している時間
		float explosionActiveTime = 0.3f;
		// 置かれてから勝手に爆発するまでの時間
		float lifeTime = 10.0f;
		// 地雷の大きさ
		float scale = 0.6f;
	};

	Mine(const BossModels& models, const Vector3& startPosition, const Vector3& landingPosition, const Param& param);
	~Mine();

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

private:
	// 作られた時の、ムービーで消す合図の数（変わったら自分を消す）
	uint32_t cleanupCount_ = MovieCleanup::GetCount();
	// 状態
	enum class State {
		kFlying,  // 投げられて飛んでいる
		kArming,  // 作動待ち
		kArmed,   // 作動中（踏まれるのを待つ）
		kFuse,    // 爆発までの猶予
		kExplode, // 爆発中
	};

	// 地雷のモデル
	GameEngine::ModelComponent mineModel_;
	// 爆発のモデル
	GameEngine::ModelComponent explosionModel_;
	// 当たり判定（感知と爆発で使い回す）
	GameEngine::SphereCollider collider_;
	// 攻撃範囲表示
	AttackRangeIndicator indicator_;

	// 調整用の値
	Param param_;
	// 状態
	State state_ = State::kFlying;
	// 経過時間
	float timer_ = 0.0f;
	// 置かれてからの時間
	float lifeTimer_ = 0.0f;
	// 置かれた位置（着地点）
	Vector3 position_ = { 0.0f,0.0f,0.0f };
	// 投げられた位置
	Vector3 startPosition_ = { 0.0f,0.0f,0.0f };
	// 投げられている間の軌跡のエフェクト
	GameEngine::EffectObject* trailEffect_ = nullptr;

	// 作動中の色
	Vector4 armedColor_ = { 1.0f,0.24f,0.94f,1.0f };
	// 作動前の色
	Vector4 armingColor_ = { 0.4f,0.4f,0.4f,1.0f };
	// 爆発の色
	Vector4 explosionColor_ = { 1.0f,0.6f,0.95f,1.0f };

private:

	// 状態を変える
	void ChangeState(State state);

	// 飛んでいる間の更新
	void UpdateFlying();

	// 何かに当たった
	void OnCollision(const GameEngine::CollisionResult& result);

	// 当たり判定の種類を変える
	void SetColliderType(CollisionTypeID typeID, float radius);
};
