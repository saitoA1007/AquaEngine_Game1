#pragma once
#include <memory>
#include <Engine.h>
#include "IGameObject.h"
#include "Sprite.h"
#include "DebugParameter.h"

class Player;

/// <summary>
/// 突進で柱をつないだ数を出す（「3 CHAIN」のように）
/// 最初の柱に当たると右から入ってきて、当たるたびに数字が飛び出るように切り替わる
/// 砕いた時のカメラが戻り始めたら（砕かずに突進が終わったら）右へ消える
/// </summary>
class ChainCounterUI : public GameEngine::IGameObject {
public:
	ChainCounterUI(const Player* player, uint32_t digitTexture, uint32_t labelTexture);
	~ChainCounterUI() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

private:
	// 段階
	enum class State {
		kNone, // 出していない
		kShow, // 入ってきて、出している
		kExit, // 右へ消えていく
	};

	// 数字のコマを選ぶ
	void SetDigit(GameEngine::Sprite* sprite, int32_t digit);

	// スプライトを置く（右下が基準）
	void SetSprite(GameEngine::Sprite* sprite, const Vector2& position, const Vector2& size, float alpha);

private:
	const Player* player_ = nullptr;
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// 今の段階
	State state_ = State::kNone;
	// 出してからの時間（実時間）
	float showTimer_ = 0.0f;
	// 消え始めてからの時間（実時間）
	float exitTimer_ = 0.0f;
	// 数字が変わってからの時間（実時間）
	float popTimer_ = 0.0f;
	// 出している数
	int32_t count_ = 0;
	// 十の位を出すか
	bool isTensVisible_ = false;

	// 数字（十の位、一の位）
	std::unique_ptr<GameEngine::Sprite> digits_[2];
	// 「CHAIN」
	std::unique_ptr<GameEngine::Sprite> label_;

	// -- 画像 --
	// 数字1つ分の大きさ（ピクセル）
	Vector2 digitCellSize_ = { 128.0f,160.0f };
	// 「CHAIN」の画像の大きさ
	Vector2 labelTextureSize_ = { 256.0f,80.0f };

	// -- 配置 --
	// 右下の角の位置（ライのHPバーの右端の下）
	Vector2 position_ = { 1020.0f,150.0f };
	// 全体の大きさの倍率
	float scale_ = 0.62f;
	// 「CHAIN」と数字の間（マイナスで重ねる）
	float gap_ = -20.0f;
	// 二桁の時の数字の間隔
	float digitSpacing_ = 60.0f;
	// 数字の下の位置のずれ（「CHAIN」の下とそろえる）
	float digitOffsetY_ = 6.0f;
	// 色（画像の色に掛ける）
	Vector4 color_ = { 1.0f,1.0f,1.0f,1.0f };

	// -- 動き --
	// 入ってくる時間と距離（右から）
	float enterTime_ = 0.18f;
	float enterDistance_ = 260.0f;
	// 数字が切り替わった瞬間の大きさの倍率と、元に戻る時間
	float popScale_ = 1.3f;
	float popTime_ = 0.12f;
	// 右へ消える時間と距離
	float exitTime_ = 0.25f;
	float exitDistance_ = 320.0f;
};
