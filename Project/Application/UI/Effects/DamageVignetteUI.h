#pragma once
#include <memory>
#include <Engine.h>
#include "IGameObject.h"
#include "Sprite.h"
#include "DebugParameter.h"

class Player;

/// <summary>
/// プレイヤーが攻撃を受けた時に、画面の端を赤く光らせる
/// 画像は真ん中が透明で、端ほど濃い白（色はここで付ける）
/// </summary>
class DamageVignetteUI : public GameEngine::IGameObject {
public:
	DamageVignetteUI(const Player* player, uint32_t texture);
	~DamageVignetteUI() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

private:
	// プレイヤー（光の濃さを聞く）
	const Player* player_ = nullptr;
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;
	// 画面全体を覆う板
	GameEngine::Sprite sprite_;
	// 光の色
	Vector3 color_ = { 1.0f,0.1f,0.15f };
	// 画面の大きさ
	float screenWidth_ = 1280.0f;
	float screenHeight_ = 720.0f;
};
