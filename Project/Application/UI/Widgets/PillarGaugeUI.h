#pragma once
#include <memory>
#include <vector>
#include <Engine.h>
#include "IGameObject.h"
#include "Sprite.h"
#include "Camera.h"
#include "DebugParameter.h"

class PillarManager;

/// <summary>
/// 柱の上に出す円のゲージ（ピクミンの体力のような表示）
/// 凍る前は凍結ゲージの溜まり具合（水色）、凍った後は解けるまでの残り時間（白）
/// 円ゲージの画像は、溜まり具合を何段階かに分けて描いたコマを並べたもの
/// </summary>
class PillarGaugeUI : public GameEngine::IGameObject {
public:
	PillarGaugeUI(const PillarManager* pillarManager, const GameEngine::Camera* camera, uint32_t ringTexture);
	~PillarGaugeUI() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

private:
	// 柱1本分の円
	struct Ring {
		// 後ろの薄い円
		std::unique_ptr<GameEngine::Sprite> back;
		// 溜まり具合の円
		std::unique_ptr<GameEngine::Sprite> fill;
		// 表示するか
		bool isVisible = false;
		// 溜まり具合の円を表示するか（空の時は出さない）
		bool isFillVisible = false;
	};

	// 円を作り直す（柱の数に合わせる）
	void RebuildRings();
	// 円の画像のコマを選ぶ（rate は 0~1）
	void SetFrame(GameEngine::Sprite* sprite, float rate);
	// 円の位置・大きさ・色を合わせる
	void SetSprite(GameEngine::Sprite* sprite, const Vector2& center, const Vector4& color);
	// ワールドの位置を画面の位置にする（カメラの後ろならfalse）
	bool WorldToScreen(const Vector3& world, Vector2& screen) const;

private:
	// 柱の管理
	const PillarManager* pillarManager_ = nullptr;
	// カメラ
	const GameEngine::Camera* camera_ = nullptr;
	// 円ゲージの画像
	uint32_t ringTexture_ = 0;
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;
	// 柱ごとの円
	std::vector<Ring> rings_;

	// -- 画像の作り（画像を作り直した時だけ変える） --
	// 1コマの大きさ（ピクセル）
	float frameSize_ = 64.0f;
	// 横・縦に並んでいるコマの数
	int32_t frameGrid_ = 8;

	// -- 調整用 --
	// 画面の横幅
	float screenWidth_ = 1280.0f;
	// 画面の縦幅
	float screenHeight_ = 720.0f;
	// 柱のてっぺんからどれだけ上に出すか
	float offsetY_ = 1.0f;
	// 円の大きさ（ピクセル）
	float size_ = 44.0f;
	// 後ろの円の色
	Vector4 backColor_ = { 0.0f,0.0f,0.0f,0.45f };
	// 凍る前（凍結ゲージ）の色
	Vector4 freezeColor_ = { 0.35f,0.85f,1.0f,1.0f };
	// 凍った後（解けるまでの時間）の色
	Vector4 frozenColor_ = { 1.0f,1.0f,1.0f,1.0f };
};
