#pragma once
#include <memory>
#include <Engine.h>
#include "IGameObject.h"
#include "Sprite.h"
#include "DebugParameter.h"

/// <summary>
/// プレイヤーのHP表示（顔のアイコン × 残りの数）
/// 減った時は数字を点滅させて目立たせる
/// 数字と×は1枚の画像に横に並べてあり（×,0,1,...,9の順）、UVをずらして切り替える
/// </summary>
class PlayerHpUI : public GameEngine::IGameObject {
public:
	PlayerHpUI(uint32_t faceTexture, uint32_t digitTexture);
	~PlayerHpUI() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

	// 今のHPを設定
	void SetCurrentHp(int32_t hp);

	// 追加の濃さを設定（ブレイクの演出中は消す）
	void SetExtraAlpha(float alpha) { extraAlpha_ = alpha; }

private:
	// 帯の何番目の文字を出すか選ぶ（0が×、1から10が0から9）
	void SetCell(GameEngine::Sprite* sprite, int32_t cell);

	// スプライトを置く（中心の位置）
	void SetSprite(GameEngine::Sprite* sprite, const Vector2& center, const Vector2& size, float alpha);

	// 文字1つ分のスプライトを作る
	std::unique_ptr<GameEngine::Sprite> CreateCell(uint32_t texture);

private:
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// 顔のアイコン
	std::unique_ptr<GameEngine::Sprite> face_;
	// ×
	std::unique_ptr<GameEngine::Sprite> cross_;
	// 数字（十の位、一の位）
	std::unique_ptr<GameEngine::Sprite> digits_[2];

	// 今のHP
	int32_t currentHp_ = 0;
	// 最初に設定されたか（最初は点滅させない）
	bool isHpSet_ = false;
	// 十の位を出すか
	bool isTensVisible_ = false;
	// 追加の濃さ（ブレイクの演出中は消す）
	float extraAlpha_ = 1.0f;
	// 今の濃さ（0なら描画しない）
	float currentAlpha_ = 1.0f;

	// -- 画像 --
	// 文字1つ分の大きさ（ピクセル）
	Vector2 cellSize_ = { 128.0f,160.0f };
	// 帯の文字の数（×と0から9）
	int32_t cellCount_ = 11;

	// -- 配置 --
	// アイコンの中心と大きさ
	Vector2 facePosition_ = { 54.0f,452.0f };
	Vector2 faceSize_ = { 60.0f,60.0f };
	// ×の中心と大きさ
	Vector2 crossPosition_ = { 100.0f,460.0f };
	Vector2 crossSize_ = { 26.0f,32.0f };
	// 数字の中心（一桁の時）と大きさ
	Vector2 numberPosition_ = { 132.0f,452.0f };
	Vector2 numberSize_ = { 44.0f,55.0f };
	// 二桁の時の、数字の間隔
	float numberSpacing_ = 40.0f;

	// -- 点滅 --
	// 減ってから点滅する時間（実時間）
	float blinkTime_ = 1.0f;
	// 点滅の速さ（1秒に何回）
	float blinkSpeed_ = 10.0f;
	// 点滅の残り時間
	float blinkTimer_ = 0.0f;
};
