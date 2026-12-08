#pragma once
#include <memory>
#include <vector>
#include <Engine.h>
#include "IGameObject.h"
#include "Sprite.h"
#include "DebugParameter.h"

class Player;
class Boss;
class PillarManager;
class SealStone;

/// <summary>
/// 左下に出すミニマップ
/// ステージの戦える範囲を全部収めて、プレイヤー（矢じり）・ボスと手（●）・柱（◆、凍ると白）を出す
/// マップは回らない（画面の上がステージの奥）
/// </summary>
class MinimapUI : public GameEngine::IGameObject {
public:
	// 使う画像
	struct Textures {
		uint32_t base = 0;    // 円い背景
		uint32_t arrow = 0;   // プレイヤーの矢じり
		uint32_t dot = 0;     // ●
		uint32_t diamond = 0; // ◆
	};

	MinimapUI(const Player* player, Boss* boss, const PillarManager* pillarManager, const Textures& textures);
	~MinimapUI() = default;

	// 初期化処理
	void Initialize() override;

	// 更新処理
	void Update() override;

	// 描画処理
	void Draw() override;

	// 追加の濃さを設定（ブレイクの演出中は消す）
	void SetExtraAlpha(float alpha) { extraAlpha_ = alpha; }

	// チュートリアルの封印石を設定（ボスと同じ見た目で出す）
	void SetSealStone(const SealStone* sealStone) { sealStone_ = sealStone; }

private:
	// アイコン1つ分
	struct Icon {
		std::unique_ptr<GameEngine::Sprite> sprite;
		bool isVisible = false;
	};

	// アイコンを作る
	void InitIcon(Icon& icon, uint32_t texture);

	// アイコンを置く（ゲームの中の位置から、マップの上の位置にする）
	void SetIcon(Icon& icon, const Vector3& worldPos, float size, const Vector4& color, float rotate = 0.0f);

	// ゲームの中の位置を、画面の上の位置にする
	Vector2 WorldToMap(const Vector3& worldPos) const;

	// 柱の数が変わったら作り直す
	void RebuildPillars();

private:
	const Player* player_ = nullptr;
	Boss* boss_ = nullptr;
	const PillarManager* pillarManager_ = nullptr;
	// チュートリアルの封印石
	const SealStone* sealStone_ = nullptr;
	Textures textures_;

	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// 背景
	std::unique_ptr<GameEngine::Sprite> base_;
	// プレイヤー
	Icon playerIcon_;
	// ボス
	Icon bossIcon_;
	// 封印石
	Icon sealStoneIcon_;
	// 手（左、右の順）
	Icon handIcons_[2];
	// 柱
	std::vector<Icon> pillarIcons_;

	// 今の濃さ（ムービー中は消す）
	float alpha_ = 1.0f;
	// 追加の濃さ（ブレイクの演出中は消す）
	float extraAlpha_ = 1.0f;

	// -- 配置 --
	// マップの中心（画面のピクセル）
	Vector2 position_ = { 124.0f,596.0f };
	// マップの大きさ（直径）
	float size_ = 220.0f;
	// 全体の濃さ
	float opacity_ = 1.0f;

	// -- ステージ --
	// ステージの中心
	Vector3 stageCenter_ = { 0.0f,0.0f,0.0f };
	// マップの端に来るステージの半径（戦える範囲より少し大きく）
	float stageRadius_ = 56.0f;
	// 背景の画像のうち、マップの円が占める割合（画像の端の余白の分）
	float baseFillRate_ = 0.96f;

	// -- アイコン --
	float playerSize_ = 20.0f;
	float bossSize_ = 16.0f;
	float handSize_ = 11.0f;
	float pillarSize_ = 12.0f;
	// プレイヤーの矢じりの向きのずれ（画像の向きが違った時に直す）
	float arrowRotateOffset_ = 0.0f;
	Vector4 bossColor_ = { 1.0f,0.27f,0.9f,1.0f };
	Vector4 handColor_ = { 0.8f,0.24f,0.75f,1.0f };
	Vector4 pillarColor_ = { 0.43f,0.59f,0.75f,0.9f };
	Vector4 frozenPillarColor_ = { 1.0f,1.0f,1.0f,1.0f };
};
