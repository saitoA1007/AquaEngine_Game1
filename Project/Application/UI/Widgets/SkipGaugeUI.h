#pragma once
#include <memory>
#include <Engine.h>
#include "IGameObject.h"
#include "Sprite.h"
#include "DebugParameter.h"

/// <summary>
/// ムービーをスキップする長押しの溜まり具合（画面の右下に輪で出す）
/// 何かボタンが押されたら、輪の横に「ボタン長押しでスキップ」の文字を出す
/// 輪の画像は柱の凍結ゲージと同じ物を使う
/// </summary>
class SkipGaugeUI : public GameEngine::IGameObject {
public:
	SkipGaugeUI(uint32_t ringTexture, uint32_t textTexture);
	~SkipGaugeUI() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

	// 溜まり具合を設定(0~1。0なら出さない)
	void SetRate(float rate) { rate_ = rate; }

	// 「ボタン長押しでスキップ」の文字を出すか（出す時はフェードイン、消す時はすぐ消える）
	void SetTextVisible(bool isVisible);

private:
	// コマを選んでUVをずらす
	void SetFrame(GameEngine::Sprite* sprite, float rate);

	// スプライトを置く
	void SetSprite(GameEngine::Sprite* sprite, const Vector4& color);

	// 文字の濃さ(0~1)
	float GetTextAlpha() const;

private:
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// 後ろの円（満タンのコマ）
	std::unique_ptr<GameEngine::Sprite> back_;
	// 前の円（溜まり具合のコマ）
	std::unique_ptr<GameEngine::Sprite> fill_;

	// 「ボタン長押しでスキップ」の文字
	std::unique_ptr<GameEngine::Sprite> text_;

	// 溜まり具合
	float rate_ = 0.0f;
	// 文字を出しているか
	bool isTextVisible_ = false;
	// 文字を出してからの時間
	float textTimer_ = 0.0f;

	// -- 画像 --
	// 1コマの大きさ（ピクセル）
	float frameSize_ = 64.0f;
	// 縦横のコマ数
	int32_t frameGrid_ = 8;

	// -- 配置 --
	// 輪の中心の位置（画面のピクセル）
	Vector2 position_ = { 1236.0f,48.0f };
	// 輪の大きさ
	float size_ = 40.0f;
	// 文字の位置（輪の中心から。文字の右端の真ん中を合わせる）
	Vector2 textOffset_ = { -30.0f,0.0f };
	// 文字の大きさの倍率（1で画像そのままの大きさ）
	float textScale_ = 1.0f;
	// 文字がフェードインする時間
	float textFadeTime_ = 0.25f;
	// 文字の画像の大きさ（ピクセル）
	Vector2 textTextureSize_ = { 342.0f,48.0f };

	// -- 色 --
	Vector4 backColor_ = { 0.0f,0.0f,0.0f,0.5f };
	Vector4 fillColor_ = { 1.0f,1.0f,1.0f,1.0f };
	Vector4 textColor_ = { 1.0f,1.0f,1.0f,1.0f };
};
