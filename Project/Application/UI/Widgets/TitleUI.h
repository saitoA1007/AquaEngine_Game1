#pragma once
#include <memory>
#include <Engine.h>
#include "IGameObject.h"
#include "Sprite.h"
#include "DebugParameter.h"
#include "InputCommand.h"

/// <summary>
/// タイトル画面のUI（タイトルの文字と「スタート」「ゲームをやめる」）
/// スタートを選んだら暗転して、真っ暗になったら知らせる
/// </summary>
class TitleUI : public GameEngine::IGameObject {
public:
	// 選んだ物
	enum class Choice {
		kNone,  // まだ選んでいない
		kStart, // スタート（真っ暗になってから知らせる）
		kQuit,  // ゲームをやめる
	};

	// 使う画像
	struct Textures {
		uint32_t white = 0;     // 暗転に使う白い画像
		uint32_t optionBar = 0; // 選択肢の帯
		uint32_t cursor = 0;    // ▶
		uint32_t logo = 0;       // タイトルの文字
		uint32_t labelStart = 0; // 「スタート」
		uint32_t labelQuit = 0;  // 「ゲームをやめる」
	};

	TitleUI(GameEngine::InputCommand* inputCommand, const Textures& textures);
	~TitleUI() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

	// タイトルを出す（選択は一番上から）
	void Show();

	// タイトルを消す（暗転も外す）
	void Hide();

	// 選んだ物を取得（1回聞いたらkNoneに戻る）
	Choice ConsumeChoice();

	// 暗転の濃さを取得(0~1。BGMを一緒に小さくするのに使う)
	float GetBlackAlpha() const { return blackAlpha_; }

private:
	// 状態
	enum class State {
		kHide,    // 出していない
		kShow,    // 選んでいる
		kFadeOut, // スタートを選んで暗転している
		kBlack,   // 真っ暗で待っている
	};

	// 画像全体を使う、中心が基準のスプライトを作る
	std::unique_ptr<GameEngine::Sprite> CreateSprite(uint32_t texture, const Vector2& size, const Vector2& anchor = { 0.5f,0.5f });

	// スプライトを置く
	void SetSprite(GameEngine::Sprite* sprite, const Vector2& position, const Vector2& size, const Vector4& color);

	// 上下で選んで、決定で決める
	void UpdateSelect();

private:
	GameEngine::InputCommand* inputCommand_ = nullptr;
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// 状態
	State state_ = State::kHide;
	// 出してからの時間（実時間）
	float showTimer_ = 0.0f;
	// 暗転を始めてからの時間（実時間）
	float fadeTimer_ = 0.0f;
	// 暗転の濃さ
	float blackAlpha_ = 0.0f;
	// 今選んでいる選択肢の番号（0がスタート、1がゲームをやめる）
	int32_t selectIndex_ = 0;
	// 選んだ物
	Choice choice_ = Choice::kNone;
	// 前のフレームに上下を押していたか（押しっぱなしで動き続けないように）
	bool wasUp_ = false;
	bool wasDown_ = false;

	// -- スプライト・文字 --
	std::unique_ptr<GameEngine::Sprite> logo_;
	std::unique_ptr<GameEngine::Sprite> labels_[2];
	std::unique_ptr<GameEngine::Sprite> bars_[2];
	std::unique_ptr<GameEngine::Sprite> cursor_;
	std::unique_ptr<GameEngine::Sprite> black_;

	// -- 画像の大きさ（ピクセル） --
	Vector2 screenSize_ = { 1280.0f,720.0f };
	Vector2 barTextureSize_ = { 400.0f,64.0f };
	Vector2 logoTextureSize_ = { 1024.0f,160.0f };
	Vector2 labelTextureSize_ = { 320.0f,64.0f };

	// -- タイトルの文字 --
	Vector2 titlePosition_ = { 640.0f,150.0f };
	// 画像の何倍で出すか
	float titleScale_ = 0.8f;
	Vector4 titleColor_ = { 0.9f,0.96f,1.0f,1.0f };

	// -- 選択肢 --
	// 1つ目の選択肢の中心
	Vector2 optionPosition_ = { 640.0f,520.0f };
	// 選択肢の間隔
	float optionSpacing_ = 74.0f;
	float barScale_ = 1.0f;
	// 文字の画像の何倍で出すか
	float labelScale_ = 1.0f;
	// ▶の位置（帯の中心から）と大きさ
	Vector2 cursorOffset_ = { -230.0f,0.0f };
	float cursorSize_ = 40.0f;
	// ▶の左右の揺れ（揺れ幅のピクセルと、1秒に揺れる回数）
	float cursorSwayAmount_ = 8.0f;
	float cursorSwaySpeed_ = 1.5f;
	Vector4 barColor_ = { 0.08f,0.08f,0.12f,0.55f };
	Vector4 selectedBarColor_ = { 0.16f,0.6f,0.72f,0.85f };
	Vector4 labelColor_ = { 1.0f,1.0f,1.0f,1.0f };
	Vector4 unselectedLabelColor_ = { 0.7f,0.7f,0.76f,1.0f };
	// 出てから選べるようになるまでの時間（押しっぱなしで決めてしまわないように）
	float inputDelay_ = 0.3f;

	// -- 暗転 --
	// スタートを選んでから真っ暗になるまでの時間
	float fadeOutTime_ = 0.6f;
};
