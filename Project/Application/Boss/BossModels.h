#pragma once
#include <map>
#include <string>
#include "Model.h"
#include "Animator.h"

// ボス関連で使うモデルのまとめ（今は仮のobjを入れておく）
struct BossModels {
	// ボス本体
	GameEngine::Model* body = nullptr;
	// 手（右・左）
	GameEngine::Model* handR = nullptr;
	GameEngine::Model* handL = nullptr;
	// 手の凍結の氷：段階1（右・左）
	GameEngine::Model* handIce1R = nullptr;
	GameEngine::Model* handIce1L = nullptr;
	// 手の凍結の氷：段階2（右・左）
	GameEngine::Model* handIce2R = nullptr;
	GameEngine::Model* handIce2L = nullptr;
	// 手の凍結の氷：砕ける氷（右・左、Cell Fracture済み）
	GameEngine::Model* handFrozenIceR = nullptr;
	GameEngine::Model* handFrozenIceL = nullptr;
	// ボス本体の凍結の氷：段階1・段階2・砕ける氷（Cell Fracture済み）
	GameEngine::Model* bossIce1 = nullptr;
	GameEngine::Model* bossIce2 = nullptr;
	GameEngine::Model* bossFrozenIce = nullptr;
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

	// -- アニメーション（名前→データ。GameSceneが持っているものを指す） --
	// ボス本体
	const std::map<std::string, AnimationData>* bossAnimations = nullptr;
	// 手（右・左）
	const std::map<std::string, AnimationData>* handAnimationsR = nullptr;
	const std::map<std::string, AnimationData>* handAnimationsL = nullptr;
};
