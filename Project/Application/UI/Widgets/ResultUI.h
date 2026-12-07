#pragma once
#include <memory>
#include <random>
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
		uint32_t clearLettersFill = 0;    // CLEARを1文字ずつに分けた塗り
		uint32_t clearLettersOutline = 0; // CLEARを1文字ずつに分けた縁と影
		uint32_t clearGlowBand = 0;       // CLEARの後ろの光（横長のぼかし。開くのに合わせて伸ばす）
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

	// 画像の一部だけを使う、中心が基準のスプライトを作る
	std::unique_ptr<GameEngine::Sprite> CreateSubSprite(uint32_t texture, const Vector2& leftTop, const Vector2& cutSize, const Vector2& textureSize);

	// DEFEATの文字（出る時は色ずれ・帯のずれ・ノイズで崩れて、出た後はたまに小さくずれる）
	void UpdateDefeatTitle(float deltaTime);

	// CLEARの文字（バァンと出た後、Eを真ん中にして横に開く）
	void UpdateClearTitle();

	// 出た後に、たまに小さくずれるか（ずれている間は1、それ以外は0）
	float UpdateTwitch(float deltaTime);

	// min~maxの乱数
	float Random(float min, float max);

	// 最後はゆっくり止まる
	float EaseOutCubic(float t) const;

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
	// DEFEATの色ずれ（塗りに赤と水色を付けて、左右にずらす）
	std::unique_ptr<GameEngine::Sprite> defeatAberrationRed_;
	std::unique_ptr<GameEngine::Sprite> defeatAberrationCyan_;
	// DEFEATの縁と塗りを、横の帯に分けたもの（帯ごとにずらす）
	static const int32_t kSliceCount = 8;
	std::unique_ptr<GameEngine::Sprite> defeatOutlineSlices_[kSliceCount];
	std::unique_ptr<GameEngine::Sprite> defeatFillSlices_[kSliceCount];
	// DEFEATのノイズの線
	static const int32_t kNoiseMax = 8;
	std::unique_ptr<GameEngine::Sprite> noiseLines_[kNoiseMax];
	// CLEARの1文字ずつ（光・縁・塗り）
	static const int32_t kLetterCount = 5;
	// CLEARの後ろの光（1枚で、文字全体の幅に合わせて伸ばす）
	std::unique_ptr<GameEngine::Sprite> clearGlowBand_;
	std::unique_ptr<GameEngine::Sprite> clearLetterOutlines_[kLetterCount];
	std::unique_ptr<GameEngine::Sprite> clearLetterFills_[kLetterCount];
	// CLEARの残像（遠い方・近い方の2つ）
	std::unique_ptr<GameEngine::Sprite> clearGhosts_[2][kLetterCount];
	// CLEARの白いフラッシュ
	std::unique_ptr<GameEngine::Sprite> flash_;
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

	// -- DEFEATのグリッチ --
	// 乱数
	std::mt19937 randomEngine_{ std::random_device{}() };
	// 次にたまのずれが起こるまでの時間
	float twitchTimer_ = 3.0f;
	// たまのずれの残り時間
	float twitchRemain_ = 0.0f;
	// 出る時に派手に崩れる時間
	float glitchTime_ = 0.6f;
	// 色ずれの量（ピクセル。出た後・出る時に足す量・たまのずれで足す量）
	float idleAberration_ = 4.0f;
	float appearAberration_ = 40.0f;
	float twitchAberration_ = 10.0f;
	// 出る時の揺れの量（ピクセル）
	Vector2 appearJitter_ = { 28.0f,6.0f };
	// たまのずれ（間隔の最短・最長、長さ、横にずれる量）
	float twitchIntervalMin_ = 2.0f;
	float twitchIntervalMax_ = 5.0f;
	float twitchTime_ = 0.05f;
	float twitchJitter_ = 6.0f;
	// 帯のずれ（最大の量と、帯がずれる確率）
	float sliceShift_ = 80.0f;
	float sliceRate_ = 0.5f;
	// ノイズの線（一番多い時の本数・濃さ・太さの最大・長さの最大）
	int32_t noiseCount_ = 6;
	float noiseAlpha_ = 0.6f;
	float noiseHeightMax_ = 10.0f;
	float noiseWidthMax_ = 560.0f;
	// 色ずれの色
	Vector4 aberrationRedColor_ = { 1.0f,0.1f,0.25f,0.7f };
	Vector4 aberrationCyanColor_ = { 0.1f,0.9f,1.0f,0.6f };

	// -- CLEARの出方 --
	// バァン（大きい所から縮む時間・最初の大きさ・行き過ぎた大きさ・戻る時間・見えるまでの時間）
	float bangTime_ = 0.16f;
	float bangStartScale_ = 2.4f;
	float bangUnderScale_ = 0.92f;
	float settleTime_ = 0.14f;
	float bangFadeInTime_ = 0.06f;
	// 残像（出ている時間・遠い方と近い方の大きさの倍率と濃さ）
	float ghostTime_ = 0.2f;
	float ghostFarScale_ = 1.35f;
	float ghostNearScale_ = 1.15f;
	float ghostFarAlpha_ = 0.25f;
	float ghostNearAlpha_ = 0.4f;
	// 白いフラッシュ（時間・最初の濃さ・色）
	float flashTime_ = 0.14f;
	float flashAlpha_ = 0.8f;
	Vector4 flashColor_ = { 0.86f,0.98f,1.0f,1.0f };
	// 揺れ（時間・量）
	float shakeTime_ = 0.35f;
	Vector2 shakeAmount_ = { 16.0f,10.0f };
	// 開く（出てから開き始めるまでの時間・開く時間・文字のすき間）
	float spreadDelay_ = 0.45f;
	float spreadTime_ = 0.35f;
	float letterGap_ = 70.0f;
	// 後ろの光（文字全体の幅に足す左右の余白と、高さ。どちらも画面のピクセル）
	float glowPadding_ = 200.0f;
	float glowHeight_ = 260.0f;

	// -- CLEARを分けた画像の情報（画像のピクセル。元の画像の真ん中が0） --
	// 1文字のマスの大きさ
	Vector2 letterCellSize_ = { 320.0f,400.0f };
	// 元の画像で、各マスの真ん中があった位置
	float letterCellX_[kLetterCount] = { -340.0f,-201.0f,-12.0f,116.0f,309.0f };
	// 元の画像で、各文字の真ん中があった位置
	float letterCenterX_[kLetterCount] = { -316.5f,-182.5f,-12.5f,114.5f,297.0f };
	// 各文字の幅
	float letterWidth_[kLetterCount] = { 181.0f,151.0f,203.0f,179.0f,192.0f };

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
	// ▶の左右の揺れ（揺れ幅のピクセルと、1秒に揺れる回数）
	float cursorSwayAmount_ = 8.0f;
	float cursorSwaySpeed_ = 1.5f;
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
