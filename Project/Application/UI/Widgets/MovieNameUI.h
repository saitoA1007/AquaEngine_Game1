#pragma once
#include <memory>
#include <Engine.h>
#include "IGameObject.h"
#include "Sprite.h"
#include "DebugParameter.h"

class Boss;

/// <summary>
/// ムービーで出す名前（登場は「ライ＆レフ」、第2フェーズは「マスター セン」）
/// 雄たけびが始まると、まだらに滲んで出てきて、雄たけびが終わるのと同時に同じ演出で消える
/// 画像はコマを並べた物で、1コマずつUVをずらして使う
/// </summary>
class MovieNameUI : public GameEngine::IGameObject {
public:
	MovieNameUI(const Boss* boss, uint32_t raiLefTexture, uint32_t senTexture);
	~MovieNameUI() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

private:
	// 名前1つ分
	struct Name {
		// 画像
		std::unique_ptr<GameEngine::Sprite> sprite;
		// 画面の位置（真ん中）
		Vector2 position = { 640.0f,560.0f };
		// 大きさの倍率（1でコマの大きさのまま）
		float scale = 0.8f;
		// 表示するか
		bool isVisible = false;
	};

	// 名前を作る
	void InitName(Name& name, uint32_t texture);

	// 出し具合(0~1)からコマを選んで置く
	void UpdateName(Name& name, float rate);

	// 雄たけびの時間から、出し具合(0~1)を求める
	float CalcRevealRate() const;

private:
	// ボス（雄たけびの時間を聞く）
	const Boss* boss_ = nullptr;
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// 登場の名前（ライ＆レフ）
	Name raiLef_;
	// 第2フェーズの名前（マスター セン）
	Name sen_;

	// -- 画像 --
	// 1コマの大きさ（ピクセル）
	Vector2 frameSize_ = { 1024.0f,256.0f };
	// 横と縦のコマ数
	int32_t columns_ = 4;
	int32_t rows_ = 8;

	// -- 演出の時間 --
	// 出てくるのにかける時間（雄たけびが始まってから）
	float inTime_ = 0.5f;
	// 消えるのにかける時間（雄たけびが終わるのに合わせて消し切る）
	float outTime_ = 0.5f;
};
