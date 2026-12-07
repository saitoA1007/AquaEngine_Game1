#pragma once
#include <memory>
#include <Engine.h>
#include "IGameObject.h"
#include "Sprite.h"
#include "DebugParameter.h"
#include "InputCommand.h"

/// <summary>
/// 結果の画面（負けた時のDEFEAT、勝った時のCLEAR）
/// 半透明の黒とグラデーションを重ねて、文字と選択肢を出す
/// 選んだら暗転する（暗転の濃さはシーンが決める）
/// </summary>
class ResultUI : public GameEngine::IGameObject {
public:
	// 結果の種類
	enum class Type {
		kDefeat, // 負け
		kClear,  // 勝ち
	};

	// 選んだ物
	enum class Choice {
		kNone,  // まだ選んでいない
		kRetry, // リトライ
		kTitle, // タイトルへ
	};

	// 使う画像
	struct Textures {
		uint32_t white = 0;           // 半透明の黒・暗転に使う白い画像
		uint32_t gradient = 0;        // 下に行くほど濃くなるグラデーション
		uint32_t defeatFill = 0;      // DEFEATの塗り
		uint32_t defeatOutline = 0;   // DEFEATの縁と影
		uint32_t defeatGlow = 0;      // DEFEATの外の光
		uint32_t clearFill = 0;       // CLEARの塗り
		uint32_t clearOutline = 0;    // CLEARの縁と影
		uint32_t clearGlow = 0;       // CLEARの外の光
		uint32_t optionBar = 0;       // 選択肢の帯
		uint32_t labelRetry = 0;      // 「リトライ」
		uint32_t labelTitle = 0;      // 「タイトルへ」
		uint32_t cursor = 0;          // ▶
	};

	ResultUI(GameEngine::InputCommand* inputCommand, const Textures& textures);
	~ResultUI() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

	// 結果の画面を出す
	void Show(Type type);

	// 出しているか
	bool IsShowing() const { return isShowing_; }

	// 選んだ物を取得（1回聞いたらkNoneに戻る）
	Choice ConsumeChoice();

	// 暗転の濃さを設定(0~1)
	void SetBlackAlpha(float alpha) { blackAlpha_ = alpha; }

private:
	// 文字の色（塗り・縁・光）
	struct TitleColor {
		Vector4 fill;
		Vector4 outline;
		Vector4 glow;
	};

	// 種類ごとの見た目
	struct Look {
		// グラデーションの色（下の方の色）
		Vector4 gradientColor;
		// 文字の色
		TitleColor title;
		// 選んでいる帯の色
		Vector4 selectedBarColor;
	};

	// 画像全体を使う、中心が基準のスプライトを作る
	std::unique_ptr<GameEngine::Sprite> CreateSprite(uint32_t texture, const Vector2& size, const Vector2& anchor = { 0.5f,0.5f });

	// スプライトを置く
	void SetSprite(GameEngine::Sprite* sprite, const Vector2& position, const Vector2& size, const Vector4& color);

	// 今の見た目
	const Look& GetLook() const { return (type_ == Type::kDefeat) ? defeatLook_ : clearLook_; }

	// 選択肢の数
	int32_t GetOptionCount() const { return (type_ == Type::kDefeat) ? 2 : 1; }

private:
	GameEngine::InputCommand* inputCommand_ = nullptr;
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// 出しているか
	bool isShowing_ = false;
	// 種類
	Type type_ = Type::kDefeat;
	// 出してからの時間（実時間）
	float showTimer_ = 0.0f;
	// 今選んでいる選択肢の番号
	int32_t selectIndex_ = 0;
	// 選んだ物
	Choice choice_ = Choice::kNone;
	// もう決めたか（決めた後は動かさない）
	bool isDecided_ = false;
	// 前のフレームに上下を押していたか（押しっぱなしで動き続けないように）
	bool wasUp_ = false;
	bool wasDown_ = false;
	// 暗転の濃さ
	float blackAlpha_ = 0.0f;

	// -- スプライト --
	std::unique_ptr<GameEngine::Sprite> dim_;
	std::unique_ptr<GameEngine::Sprite> gradient_;
	std::unique_ptr<GameEngine::Sprite> defeatGlow_;
	std::unique_ptr<GameEngine::Sprite> defeatOutline_;
	std::unique_ptr<GameEngine::Sprite> defeatFill_;
	std::unique_ptr<GameEngine::Sprite> clearGlow_;
	std::unique_ptr<GameEngine::Sprite> clearOutline_;
	std::unique_ptr<GameEngine::Sprite> clearFill_;
	std::unique_ptr<GameEngine::Sprite> bars_[2];
	std::unique_ptr<GameEngine::Sprite> labels_[2];
	std::unique_ptr<GameEngine::Sprite> cursor_;
	std::unique_ptr<GameEngine::Sprite> black_;
	// ラベルの画像（負けた時は「リトライ」「タイトルへ」、勝った時は「タイトルへ」だけ）
	uint32_t labelRetryTexture_ = 0;
	uint32_t labelTitleTexture_ = 0;

	// -- 画像の大きさ（ピクセル） --
	Vector2 screenSize_ = { 1280.0f,720.0f };
	Vector2 titleTextureSize_ = { 1280.0f,400.0f };
	Vector2 barTextureSize_ = { 400.0f,64.0f };
	Vector2 labelTextureSize_ = { 320.0f,64.0f };
	Vector2 cursorTextureSize_ = { 64.0f,64.0f };

	// -- 背景 --
	// 半透明の黒の濃さ
	float dimAlpha_ = 0.47f;
	// 出てくるのにかける時間
	float appearTime_ = 0.4f;

	// -- 文字 --
	Vector2 titlePosition_ = { 640.0f,234.0f };
	float titleScale_ = 0.62f;
	// 出た瞬間の大きさの倍率（ここから縮む）
	float titlePopScale_ = 1.4f;

	// -- 選択肢 --
	// 1つ目の選択肢の中心
	Vector2 optionPosition_ = { 640.0f,456.0f };
	// 選択肢の間隔
	float optionSpacing_ = 74.0f;
	float barScale_ = 1.0f;
	float labelScale_ = 1.0f;
	// ▶の位置（帯の中心から）と大きさ
	Vector2 cursorOffset_ = { -230.0f,0.0f };
	float cursorSize_ = 40.0f;
	Vector4 barColor_ = { 0.08f,0.08f,0.12f,0.55f };
	Vector4 labelColor_ = { 1.0f,1.0f,1.0f,1.0f };
	Vector4 unselectedLabelColor_ = { 0.7f,0.7f,0.76f,1.0f };
	// 出てから選べるようになるまでの時間（押しっぱなしで決めてしまわないように）
	float inputDelay_ = 0.5f;

	// -- 種類ごとの見た目 --
	Look defeatLook_ = {
		{ 0.55f,0.02f,0.05f,1.0f },
		{ { 1.0f,0.6f,0.65f,1.0f },{ 0.12f,0.0f,0.03f,1.0f },{ 1.0f,0.1f,0.2f,0.6f } },
		{ 0.78f,0.16f,0.24f,0.85f },
	};
	Look clearLook_ = {
		{ 0.1f,0.7f,0.9f,0.75f },
		{ { 0.75f,1.0f,1.0f,1.0f },{ 0.04f,0.1f,0.2f,1.0f },{ 0.3f,0.9f,1.0f,0.6f } },
		{ 0.16f,0.6f,0.72f,0.85f },
	};
};
