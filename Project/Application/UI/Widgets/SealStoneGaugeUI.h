#pragma once
#include <memory>
#include <Engine.h>
#include "IGameObject.h"
#include "Sprite.h"
#include "Camera.h"
#include "DebugParameter.h"

class SealStone;

/// <summary>
/// 封印石の頭上に出す凍結ゲージ（ボスの凍結ゲージと同じ、右に傾いた水色のバー）
/// 弾が当たり始めたら出して、凍ったら満タンの色にする
/// </summary>
class SealStoneGaugeUI : public GameEngine::IGameObject {
public:
	SealStoneGaugeUI(const SealStone* sealStone, const GameEngine::Camera* camera, uint32_t whiteTexture, uint32_t lowerRightTriangle, uint32_t upperLeftTriangle);
	~SealStoneGaugeUI() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

private:
	// 右に傾いた平行四辺形1枚分（左の三角・真ん中の四角・右の三角を並べて作る）
	struct Slant {
		std::unique_ptr<GameEngine::Sprite> left;
		std::unique_ptr<GameEngine::Sprite> mid;
		std::unique_ptr<GameEngine::Sprite> right;
	};

	// 平行四辺形を作る
	void InitSlant(Slant& slant);

	// 平行四辺形を置く（左下の角のx、上の辺のy、幅、高さ、色）
	void SetSlant(Slant& slant, float bottomLeft, float top, float width, float height, const Vector4& color);

	// 四角いスプライトを置く（左上と大きさで指定）
	void SetRect(GameEngine::Sprite* sprite, float left, float top, float width, float height, const Vector4& color);

	// 平行四辺形を描く
	void DrawSlant(const Slant& slant);

	// ワールドの位置を画面の位置にする（カメラの後ろならfalse）
	bool WorldToScreen(const Vector3& world, Vector2& screen) const;

private:
	// 封印石
	const SealStone* sealStone_ = nullptr;
	// カメラ
	const GameEngine::Camera* camera_ = nullptr;
	// 画像（白い画像と、端の三角の画像）
	uint32_t texture_ = 0;
	uint32_t lowerRightTriangle_ = 0;
	uint32_t upperLeftTriangle_ = 0;
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// 枠・背景・中身
	Slant frame_;
	Slant back_;
	Slant fill_;
	// 表示するか
	bool isVisible_ = false;

	// -- 調整用 --
	// 画面の横幅・縦幅
	float screenWidth_ = 1280.0f;
	float screenHeight_ = 720.0f;
	// バーの幅と高さ（ピクセル）
	float width_ = 140.0f;
	float height_ = 8.0f;
	// 枠の太さ
	float frameThickness_ = 2.0f;
	// 傾き（高さ1ピクセルあたり、右へずれるピクセル数）
	float slant_ = 0.6f;
	// 色（ボスの凍結ゲージと同じ）
	Vector4 frameColor_ = { 0.85f,0.8f,1.0f,0.8f };
	Vector4 backColor_ = { 0.05f,0.04f,0.08f,0.85f };
	Vector4 freezeColor_ = { 0.45f,0.85f,1.0f,1.0f };
	Vector4 freezeFullColor_ = { 0.9f,1.0f,1.0f,1.0f };
};
