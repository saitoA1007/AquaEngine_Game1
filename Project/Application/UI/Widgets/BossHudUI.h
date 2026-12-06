#pragma once
#include <memory>
#include <Engine.h>
#include "IGameObject.h"
#include "Sprite.h"
#include "DebugParameter.h"

class Boss;

/// <summary>
/// ボス戦のHP・凍結ゲージ表示
/// 第1フェーズは左右の手の分を横並び、第2フェーズはボスの分を中央に出す
/// </summary>
class BossHudUI : public GameEngine::IGameObject {
public:
	BossHudUI(Boss* boss, uint32_t texture, uint32_t lefNameTexture, uint32_t raiNameTexture, uint32_t senNameTexture);
	~BossHudUI() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

private:
	// ゲージ1本分
	struct Gauge {
		// 枠
		std::unique_ptr<GameEngine::Sprite> frame;
		// 背景
		std::unique_ptr<GameEngine::Sprite> back;
		// 減った分が遅れて縮む部分
		std::unique_ptr<GameEngine::Sprite> effect;
		// 中身
		std::unique_ptr<GameEngine::Sprite> fill;
		// 遅れて縮む部分の割合
		float effectRatio = 1.0f;
		// 縮み始めるまでの時間
		float effectDelayTimer = 0.0f;
		// 前のフレームの割合
		float prevRatio = 1.0f;
		// 表示するか
		bool isVisible = false;
	};

	// ボス
	Boss* boss_ = nullptr;
	// 使う画像（白い画像に色を付けて使う）
	uint32_t texture_ = 0;
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// 手のHP（左、右の順）
	Gauge handHp_[2];
	// 手の凍結ゲージ（左、右の順）
	Gauge handFreeze_[2];
	// ボスのHP
	Gauge bossHp_;
	// ボスの凍結ゲージ
	Gauge bossFreeze_;

	// -- 名前（HPバーの左上に出す） --
	// 手の名前（左、右の順。左はレフ、右はライ）
	std::unique_ptr<GameEngine::Sprite> handName_[2];
	// ボスの名前（セン）
	std::unique_ptr<GameEngine::Sprite> bossName_;
	// 手の名前を出すか
	bool isHandNameVisible_[2] = { false,false };
	// ボスの名前を出すか
	bool isBossNameVisible_ = false;
	// 名前の画像の大きさ（ピクセル）
	Vector2 nameTextureSize_ = { 256.0f,96.0f };
	// HPバーの左上から、名前の左上までのずれ
	Vector2 nameOffset_ = { -8.0f,-44.0f };
	// 名前の大きさの倍率（1で画像の大きさのまま）
	float nameScale_ = 0.45f;

	// -- 配置 --
	// 画面の中心X
	float centerX_ = 640.0f;
	// 画面上からの位置
	float topY_ = 56.0f;
	// 手のバー1本の幅
	float handBarWidth_ = 360.0f;
	// 左右の手のバーの間
	float handBarGap_ = 40.0f;
	// HPバーの高さ
	float hpBarHeight_ = 10.4f;
	// 凍結ゲージの高さ
	float freezeBarHeight_ = 8.0f;
	// HPバーと凍結ゲージの間
	float rowGap_ = 4.0f;
	// 枠の太さ
	float frameThickness_ = 2.0f;
	// スプライトの基準点（左上なら0,0、中心なら0.5,0.5）
	Vector2 spriteAnchor_ = { 0.0f,0.0f };

	// -- 演出 --
	// 減ってから遅れ部分が縮み始めるまでの時間
	float effectDelay_ = 0.3f;
	// 遅れ部分が縮む速さ（1秒あたりの割合）
	float effectSpeed_ = 1.2f;
	// 凍結中の点滅の速さ
	float freezeBlinkSpeed_ = 8.0f;
	// 点滅用の時間
	float blinkTimer_ = 0.0f;

	// -- 色 --
	Vector4 frameColor_ = { 0.85f,0.8f,1.0f,0.8f };
	Vector4 backColor_ = { 0.05f,0.04f,0.08f,0.85f };
	Vector4 hpColor_ = { 0.75f,0.4f,1.0f,1.0f };
	Vector4 effectColor_ = { 1.0f,1.0f,1.0f,0.9f };
	Vector4 freezeColor_ = { 0.45f,0.85f,1.0f,1.0f };
	Vector4 freezeFullColor_ = { 0.9f,1.0f,1.0f,1.0f };
	Vector4 stunColor_ = { 0.3f,0.3f,0.35f,1.0f };

private:

	// ゲージを作る
	void InitGauge(Gauge& gauge);

	// ゲージを更新
	void UpdateGauge(Gauge& gauge, float left, float top, float width, float height,
		float ratio, const Vector4& fillColor, bool isVisible, bool useEffect, float deltaTime);

	// スプライトを四角として配置
	void SetRect(GameEngine::Sprite* sprite, float left, float top, float width, float height, const Vector4& color);

	// ゲージを描画
	void DrawGauge(const Gauge& gauge);

	// 名前を作る
	std::unique_ptr<GameEngine::Sprite> CreateName(uint32_t texture);

	// 名前をHPバーの左上に置く
	void SetName(GameEngine::Sprite* sprite, float barLeft, float barTop);
};
