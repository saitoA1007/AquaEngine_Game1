#pragma once
#include <memory>
#include <Engine.h>
#include "IGameObject.h"
#include "ModelComponent.h"
#include "Collider.h"
#include "DebugParameter.h"
#include "IceMaterial.h"
#include "Application/Player/IRushTarget.h"

namespace GameEngine { class EffectObject; }

/// <summary>
/// ステージの真ん中の封印石（チュートリアル用）
/// 弾を当てると凍って、凍ったら突進で砕ける。砕けたらボス戦が始まる
/// </summary>
class SealStone : public GameEngine::IGameObject, public IRushTarget {
public:
	SealStone(GameEngine::Model* model, GameEngine::Model* iceModel);
	~SealStone();

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

	// -- 突進の的 --
	// 今突進できるか（凍っているか）
	bool CanRush() const override;
	// 突進先の位置
	Vector3 GetRushPosition() const override;
	// 相手の大きさ（この分だけ手前で止まる）
	float GetRushRadius() const override { return rushRadius_; }
	// 突進が当たった（砕ける）
	void OnRushHit() override;

	// 凍結ゲージの溜まり具合(0~1)
	float GetFreezeRate() const;
	// 凍っているか
	bool IsFrozen() const { return isFrozen_; }
	// 砕けたか
	bool IsBroken() const { return isBroken_; }
	// 見せているか
	bool IsVisible() const { return isVisible_; }
	// ゲージを出す位置（石の上）
	Vector3 GetGaugePos() const;

	// 見せるか（隠している間は、弾も受けない）
	void SetVisible(bool isVisible);

private:
	// 何かに当たった
	void OnCollision(const GameEngine::CollisionResult& result);

private:
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// 石のモデル
	GameEngine::ModelComponent modelComponent_;
	// 凍った時に重ねる氷
	GameEngine::ModelComponent iceComponent_;
	GameEngine::IceMaterial iceMaterial_;
	// 弾を受ける当たり判定
	GameEngine::SphereCollider collider_;
	// 凍っている間の冷気
	GameEngine::EffectObject* frostEffect_ = nullptr;

	// 当たった弾の数
	int32_t hitCount_ = 0;
	// 凍っているか
	bool isFrozen_ = false;
	// 砕けたか
	bool isBroken_ = false;
	// 見せているか
	bool isVisible_ = true;

	// -- 調整用 --
	// 置く位置（yは地面の高さ）
	Vector3 position_ = { 0.0f,0.0f,0.0f };
	// 大きさ
	float scale_ = 1.0f;
	// 凍るまでに当てる弾の数
	int32_t hitsToFreeze_ = 5;
	// 弾を受ける当たり判定の半径と、地面からの高さ
	float colliderRadius_ = 2.0f;
	float colliderHeight_ = 1.5f;
	// 突進で手前に止まる距離
	float rushRadius_ = 1.8f;
	// 突進先の高さ（地面から）
	float rushHeight_ = 1.0f;
	// 重ねる氷の大きさの倍率
	float iceScale_ = 1.0f;
	// ゲージを出す高さ（地面から）
	float gaugeHeight_ = 9.5f;
};
