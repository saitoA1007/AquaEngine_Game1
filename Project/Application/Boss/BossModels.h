#pragma once
#include "Model.h"

// ボス関連で使うモデルのまとめ（今は仮のobjを入れておく）
struct BossModels {
	// ボス本体
	GameEngine::Model* body = nullptr;
	// 手
	GameEngine::Model* hand = nullptr;
	// 敵の弾
	GameEngine::Model* bullet = nullptr;
	// 爆発・衝撃波
	GameEngine::Model* sphere = nullptr;
	// 地雷
	GameEngine::Model* mine = nullptr;
	// 攻撃範囲表示（円）
	GameEngine::Model* rangeCircle = nullptr;
	// 攻撃範囲表示（矩形）
	GameEngine::Model* rangeRect = nullptr;
};
