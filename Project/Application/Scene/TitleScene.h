#pragma once
#include "IScene.h"

// エンジン機能をインクルード
#include "Camera.h"
#include "Text.h"
#include "DebugParameter.h"

#include "Application/Scene/Transition/Fade.h"

/// <summary>
/// タイトル（仮）
/// Spaceかゲームパッドの決定ボタンでGameシーンへ進む
/// </summary>
class TitleScene : public GameEngine::IScene {
public:
	TitleScene();
	~TitleScene();

	/// <summary>
	/// 初期化
	/// </summary>
	void Initialize() override;

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update() override;

	/// <summary>
	/// デバック時、処理して良いものを更新する
	/// </summary>
	void DebugUpdate() override;

	/// <summary>
	/// 描画処理
	/// </summary>
	void Draw() override;

	/// <summary>
	/// 次のシーン遷移する場面の名前を取得
	/// </summary>
	std::string NextSceneName() override { return "Game"; }

	/// <summary>
	/// 遷移する演出
	/// </summary>
	std::unique_ptr<ITransitionEffect> GetTransitionEffect() override { return std::make_unique<Fade>(); }

private:
	// メインカメラ
	std::unique_ptr<GameEngine::Camera> mainCamera_;

	// タイトルの文字
	std::unique_ptr<GameEngine::Text> titleText_;
	// 操作の案内の文字
	std::unique_ptr<GameEngine::Text> guideText_;

	// パラメータ機能
	GameEngine::DebugParameter debugParame_{ "TitleScene" };
	// タイトルの文字の位置と大きさ
	Vector2 titlePos_ = { 640.0f,260.0f };
	float titleSize_ = 72.0f;
	// 案内の文字の位置と大きさ
	Vector2 guidePos_ = { 640.0f,480.0f };
	float guideSize_ = 32.0f;
	// 案内の文字が点滅する速さ
	float blinkSpeed_ = 2.0f;
	// 点滅用の時間
	float blinkTimer_ = 0.0f;
};
