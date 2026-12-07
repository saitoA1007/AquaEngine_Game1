#pragma once
#include <Engine.h>
#include "IGameObject.h"
#include "ModelComponent.h"
#include "DebugParameter.h"
#include "IceMaterial.h"

/// <summary>
/// 氷のマテリアルで描く床（下に普通の床を置いて、氷越しに見せる）
/// </summary>
class IceFloor : public GameEngine::IGameObject {
public:
	IceFloor(GameEngine::Model* model);
	~IceFloor() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

	// デバックの更新
	void DebugUpdate() override;

private:
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// 氷のマテリアル
	GameEngine::IceMaterial iceMaterial_;

	// モデル
	GameEngine::ModelComponent modelComponent_;

	// 床の高さ
	float height_ = 0.0f;
};
