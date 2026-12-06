#pragma once
#include "IGameObject.h"
#include "Sprite.h"

class Boss;

/// <summary>
/// 画面全体を白く光らせる（ボスの死亡演出の閃光）
/// ムービーに入る時の暗転もここで出す
/// </summary>
class ScreenFlashUI : public GameEngine::IGameObject {
public:
	ScreenFlashUI(const Boss* boss, uint32_t texture);
	~ScreenFlashUI() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

private:
	// ボス（閃光の強さを聞く）
	const Boss* boss_ = nullptr;
	// 画面全体を覆う白い板
	GameEngine::Sprite sprite_;
	// 暗転用の、画面全体を覆う黒い板
	GameEngine::Sprite fadeSprite_;
	// 画面の大きさ
	float screenWidth_ = 1280.0f;
	float screenHeight_ = 720.0f;
};
