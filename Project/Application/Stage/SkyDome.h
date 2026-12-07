#pragma once
#include <Engine.h>
#include "IGameObject.h"
#include "ModelComponent.h"
#include "DebugParameter.h"

/// <summary>
/// 回り続ける天球（床に映る星が止まって見えないように）
/// </summary>
class SkyDome : public GameEngine::IGameObject {
public:
	SkyDome(GameEngine::Model* model, uint32_t textureHandle);
	~SkyDome() = default;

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

	// モデル
	GameEngine::ModelComponent modelComponent_;

	// 回る速さ(ラジアン/秒)
	float rotateSpeed_ = 0.01f;
	// 色（明るさの調整用）
	Vector4 color_ = { 1.0f,1.0f,1.0f,1.0f };

	// 影のレイには当たらず、見た目と反射だけに出すためのマスク
	uint32_t instanceMask_ = 0x04;
};
