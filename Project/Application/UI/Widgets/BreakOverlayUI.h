#pragma once
#include <memory>
#include <vector>
#include <Engine.h>
#include "IGameObject.h"
#include "Sprite.h"
#include "DebugParameter.h"

class Player;

/// <summary>
/// 突進で砕いた時のカメラになった時に出す「BREAK!」の演出
/// 左上と右下に矢印の帯が流れて、BREAK!がバンッと出る
/// カメラが戻り始めたら、BREAK!はぼやけながら消えて、矢印は一気に流れ去る
/// </summary>
class BreakOverlayUI : public GameEngine::IGameObject {
public:
	BreakOverlayUI(const Player* player, uint32_t chevronTexture, uint32_t textTexture, uint32_t whiteTexture);
	~BreakOverlayUI() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

	// 演出中か（ミニマップなどを消すのに使う）
	bool IsPlaying() const { return state_ != State::kNone; }

private:
	// 演出の段階
	enum class State {
		kNone, // 出していない
		kPlay, // 入ってきて、流れている
		kExit, // 消えていく
	};

	// 矢印の帯1本分
	struct Band {
		// 帯の始まりの位置（画面のピクセル。ここから進む向きへ並ぶ）
		Vector2 start = { -200.0f,300.0f };
		// 進む向き（度。0で右、90で下）
		float angle = -16.0f;
		// 矢印の色
		Vector4 color = { 0.27f,0.84f,0.88f,0.92f };
		// 矢印
		std::vector<std::unique_ptr<GameEngine::Sprite>> chevrons;
		// 消え始めた時の、それぞれの矢印の位置（ここから流れ去る）
		std::vector<float> exitStart;
	};

	// 帯を作る
	void InitBand(Band& band, uint32_t texture);

	// 帯を更新
	void UpdateBand(Band& band);

	// 流れている間の、帯の中での矢印の位置
	float CalcPlayPos(int32_t index) const;

	// BREAK!を更新
	void UpdateText();

	// 度をラジアンにする
	static float ToRadian(float degree);

private:
	const Player* player_ = nullptr;
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// 今の段階
	State state_ = State::kNone;
	// 始まってからの時間
	float playTimer_ = 0.0f;
	// 消え始めてからの時間
	float exitTimer_ = 0.0f;
	// 前のフレームに砕いた時のカメラだったか
	bool wasBreakFocus_ = false;

	// 左上の帯、右下の帯
	Band topLeft_;
	Band bottomRight_;
	// BREAK!
	std::unique_ptr<GameEngine::Sprite> text_;
	// 出た瞬間の白い光
	std::unique_ptr<GameEngine::Sprite> flash_;

	// -- 矢印（両方の帯で同じ） --
	// 1本の帯の矢印の数
	int32_t chevronCount_ = 11;
	// 矢印の間隔
	float chevronSpacing_ = 150.0f;
	// 矢印の大きさ
	float chevronSize_ = 150.0f;
	// 帯の後ろほど小さく・薄くする割合（0で全部同じ）
	float chevronTailFade_ = 0.7f;
	// 入ってくる時間
	float enterTime_ = 0.16f;
	// 入ってくる時に、どれだけ遠くから来るか
	float enterDistance_ = 1500.0f;
	// 普段の流れる速さ（1秒に進むピクセル）
	float flowSpeed_ = 260.0f;
	// 流れ去る時の加速（大きいほど一気に流れる）
	float exitAccel_ = 6000.0f;
	// 流れ去るまでの時間
	float exitTime_ = 0.3f;

	// -- BREAK! --
	// 画像の1コマの大きさ（ぼかしの段階を縦に並べてある）
	Vector2 textFrameSize_ = { 768.0f,256.0f };
	int32_t textFrameCount_ = 4;
	// 位置（真ん中）と大きさ
	Vector2 textPosition_ = { 760.0f,470.0f };
	float textScale_ = 1.0f;
	// 出てくるのを遅らせる時間
	float textDelay_ = 0.0f;
	// 出た瞬間の大きさの倍率（ここから一瞬で縮む）
	float textPopScale_ = 1.9f;
	// 縮むのにかける時間
	float textPopTime_ = 0.07f;
	// 縮んだ後に弾む強さと速さ
	float textBounce_ = 0.05f;
	float textBounceSpeed_ = 60.0f;
	// 消える時に大きくなる割合
	float textExitScaleUp_ = 0.12f;
	// 消える時間
	float textExitTime_ = 0.3f;
	// 色（画像の色に掛ける）
	Vector4 textColor_ = { 1.0f,1.0f,1.0f,1.0f };

	// -- 白い光 --
	float flashAlpha_ = 0.43f;
	float flashTime_ = 0.08f;
};
