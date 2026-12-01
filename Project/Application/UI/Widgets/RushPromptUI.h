#pragma once
#include <memory>
#include <vector>
#include <Engine.h>
#include "IGameObject.h"
#include "Sprite.h"
#include "Camera.h"
#include "DebugParameter.h"

class Player;

/// <summary>
/// 突進できる時の表示
/// 狙える凍った相手の周りに白いリング（凍結が解けるまでの残り時間で、上から時計回りに欠けていく）と、上にボタンを出す
/// ボタンはパッドがつながっていればRB、なければSpace
/// </summary>
class RushPromptUI : public GameEngine::IGameObject {
public:
	RushPromptUI(const Player* player, const GameEngine::Camera* camera, uint32_t whiteTexture, uint32_t spaceTexture, uint32_t rbTexture);
	~RushPromptUI() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

private:
	// ワールドの位置を画面の位置にする（カメラの後ろならfalse）
	bool WorldToScreen(const Vector3& world, Vector2& screen) const;

	// パッドがつながっているか
	bool IsPadConnected() const;

	// リングの棒を本数に合わせて作り直す
	void RebuildRingSegments();

	// 中心と大きさからスプライトを置く
	void SetSprite(GameEngine::Sprite* sprite, const Vector2& center, const Vector2& size, const Vector4& color);

private:
	// プレイヤー（狙える相手を聞く）
	const Player* player_ = nullptr;
	// カメラ（画面の位置に変換する）
	const GameEngine::Camera* camera_ = nullptr;
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// リング（細い棒を円に並べて作る。欠けていく境目の棒は少しずつ短くする）
	std::vector<std::unique_ptr<GameEngine::Sprite>> ringSegments_;
	// リングの棒に使う画像（白）
	uint32_t whiteTexture_ = 0;
	// 最初に見えている棒の番号（これより前は欠けている）
	int32_t firstVisibleSegment_ = 0;
	// Spaceのボタン
	std::unique_ptr<GameEngine::Sprite> spaceButton_;
	// RBのボタン
	std::unique_ptr<GameEngine::Sprite> rbButton_;

	// 表示するか
	bool isVisible_ = false;
	// パッドがつながっているか
	bool isPad_ = false;
	// パッドを調べ直すまでの時間（毎フレーム調べると重いので）
	float padCheckTimer_ = 0.0f;
	// ボタンの拡大縮小用の時間
	float pulseTimer_ = 0.0f;

	// -- 画面 --
	// 画面の横幅
	float screenWidth_ = 1280.0f;
	// 画面の縦幅
	float screenHeight_ = 720.0f;
	// スプライトの基準点（0,0で左上基準、0.5,0.5で中心基準）
	Vector2 spriteAnchor_ = { 0.0f,0.0f };

	// -- リング --
	// 直径（ピクセル）
	float ringSize_ = 200.0f;
	// 太さ（ピクセル）
	float ringThickness_ = 6.0f;
	// 棒の本数（多いほど滑らか。多すぎると重い）
	int32_t ringSegmentCount_ = 180;
	// 色
	Vector4 ringColor_ = { 1.0f,1.0f,1.0f,0.9f };

	// -- ボタン --
	// 相手の中心からどれだけ上に出すか（ピクセル）
	float buttonOffsetY_ = 110.0f;
	// Spaceの大きさ（ピクセル）
	Vector2 spaceButtonSize_ = { 128.0f,48.0f };
	// RBの大きさ（ピクセル）
	Vector2 rbButtonSize_ = { 80.0f,48.0f };
	// 拡大縮小の速さ
	float buttonPulseSpeed_ = 6.0f;
	// 拡大縮小の大きさ
	float buttonPulseAmount_ = 0.1f;
	// パッドを調べ直す間隔（秒）
	float padCheckInterval_ = 1.0f;
};
