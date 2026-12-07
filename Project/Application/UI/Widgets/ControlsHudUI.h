#pragma once
#include <memory>
#include <Engine.h>
#include "IGameObject.h"
#include "Sprite.h"
#include "DebugParameter.h"

/// <summary>
/// 画面の右下に出しておく操作説明
/// パッドがつながっていればパッドの絵、つながっていなければキーボードの絵を出す
/// </summary>
class ControlsHudUI : public GameEngine::IGameObject {
public:
	ControlsHudUI(uint32_t padTexture, uint32_t keyboardTexture);
	~ControlsHudUI() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

	// 追加の濃さを設定（ブレイクの演出中は消す）
	void SetExtraAlpha(float alpha) { extraAlpha_ = alpha; }

private:
	// パッドがつながっているか
	bool IsPadConnected() const;

	// スプライトを置く（右下が基準）
	void SetSprite(GameEngine::Sprite* sprite, const Vector2& textureSize, float alpha);

private:
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// パッドの絵
	std::unique_ptr<GameEngine::Sprite> pad_;
	// キーボードの絵
	std::unique_ptr<GameEngine::Sprite> keyboard_;
	// パッドの絵を出すか
	bool isPad_ = false;

	// 画像の大きさ（ピクセル）
	Vector2 padTextureSize_ = { 437.0f,233.0f };
	Vector2 keyboardTextureSize_ = { 276.0f,216.0f };

	// -- 配置 --
	// 右下の角の位置
	Vector2 position_ = { 1264.0f,708.0f };
	// 大きさの倍率
	float scale_ = 0.75f;
	// 濃さ（1で画像のまま）
	float alpha_ = 1.0f;
	// 追加の濃さ（ブレイクの演出中は消す）
	float extraAlpha_ = 1.0f;
	// 今の濃さ（0なら描画しない）
	float currentAlpha_ = 1.0f;
};
