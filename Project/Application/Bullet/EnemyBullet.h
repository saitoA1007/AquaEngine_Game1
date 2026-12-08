#pragma once
#include <Engine.h>
#include "IGameObject.h"
#include "ModelComponent.h"
#include "Collider.h"
#include "Application/Common/MovieCleanup.h"

class Player;
namespace GameEngine { class EffectObject; }

/// <summary>
/// ボスと手が撃つ弾
/// </summary>
class EnemyBullet : public GameEngine::IGameObject {
public:
	// 生成時の設定
	struct Desc {
		// 出す位置
		Vector3 position = { 0.0f,0.0f,0.0f };
		// 進む方向
		Vector3 direction = { 0.0f,0.0f,1.0f };
		// 速さ
		float speed = 10.0f;
		// 寿命(秒、発射してから数える)
		float lifeTime = 5.0f;
		// 大きさ
		float scale = 0.4f;
		// 発射までその場で待つ時間(秒)
		float waitTime = 0.0f;
		// 発射の瞬間にプレイヤーを狙い直すか
		bool isAimOnRelease = false;
		// 追尾で曲がる速さ(ラジアン/秒、0なら追尾しない)
		float homingTurnSpeed = 0.0f;
		// 追尾する時間(秒)
		float homingTime = 0.0f;
		// 上下もプレイヤーの体の高さに向けて狙うか
		bool isAimHeight = true;
		// 地面の高さ（これより下に行ったら消える）
		float groundHeight = -1000.0f;
		// 壁の真ん中
		Vector3 wallCenter = { 0.0f,0.0f,0.0f };
		// 壁の半径（これより外に出たら壁に当たって消える）
		float wallRadius = 1000.0f;
	};

	EnemyBullet(GameEngine::Model* model, const Player* target, const Desc& desc);
	~EnemyBullet();

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

private:
	// 作られた時の、ムービーで消す合図の数（変わったら自分を消す）
	uint32_t cleanupCount_ = MovieCleanup::GetCount();
	// モデル
	GameEngine::ModelComponent modelComponent_;
	// 軌跡のエフェクト
	GameEngine::EffectObject* trailEffect_ = nullptr;
	// 当たり判定
	GameEngine::SphereCollider collider_;

	// 狙う相手
	const Player* target_ = nullptr;
	// 生成時の設定
	Desc desc_;

	// 進む方向
	Vector3 direction_ = { 0.0f,0.0f,1.0f };
	// 発射までの残り時間
	float waitTimer_ = 0.0f;
	// 残りの寿命
	float lifeTimer_ = 0.0f;
	// 残りの追尾時間
	float homingTimer_ = 0.0f;
	// 発射したか
	bool isReleased_ = false;

private:

	// 発射する
	void Release();

	// 追尾
	void Homing(float deltaTime);

	// 横の向きはそのままで、上下だけプレイヤーの体の高さに向ける
	void AimHeight();

	// 進む方向から、モデルの上下の傾き(X回転)を求める
	float DirectionToRotateX(const Vector3& direction) const;

	// 何かに当たった
	void OnCollision(const GameEngine::CollisionResult& result);
};
