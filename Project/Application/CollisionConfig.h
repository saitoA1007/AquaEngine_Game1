#pragma once
#include <cstdint>

// プレイヤー陣営
static inline const uint32_t kCollisionAttributePlayer = 0b1;
// 敵陣営
static inline const uint32_t kCollisionAttributeEnemy = 0b1 << 1;
// 地形陣営
static inline const uint32_t kCollisionAttributeTerrain = 0b1 << 2;
// 敵の攻撃（敵の弾・爆発など。プレイヤーの弾とは当たらない）
static inline const uint32_t kCollisionAttributeEnemyAttack = 0b1 << 3;

/// <summary>
/// 当たり判定がもつID
/// </summary>
enum class CollisionTypeID : uint32_t {
	kDefault, // 通常
	kPlayer,  // プレイヤー
	kBoss,    // ボス
	kWall,    // 壁
	kGround,  // 地面
	kIceFall, // つらら
	kWind,    // ボスの風攻撃
	kHeart,   // 回復
	kBoundaryWall, // 移動範囲制限用の壁
	kPlayerBullet, // プレイヤーの弾
	kEnemyBullet,  // 敵の弾
	kBossHand,     // ボスの手
	kBossAttack,   // ボスの攻撃（近接・爆発・衝撃波）
	kMine,         // 地雷の感知範囲
	kIcePillar,    // 凍らせられる柱
	kSealStone,    // チュートリアルの封印石
};
