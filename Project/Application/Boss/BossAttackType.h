#pragma once

// 数は目安

// ボス本体攻撃種類
enum class BossAttackType {
	kSlash,           // プレイヤーに向かって突進
	kMultipleStrikes, // プレイヤーに接近して連撃（回避必須）
	kShot,            // 10発の弾を短い時間差でプレイヤーに向けて発射（追尾しない）
	kShockWave,       // ボスが中央z軸奥のほうで衝撃波を出す（どういう感じかは要検討）
	kThreeExplosion,  // ステージのランダム箇所に3発同時爆発
	kMine,            // 2つ地雷設置
	kPillarRain,      // 浮き上がって沈むと同時に柱を降らせる（第2フェーズの最初と、砕かれた後だけ。抽選には入れない）
	kPillarThrow,     // 立っている槍を3本引き抜いて、順番に飛ばす（たまに選ぶ。続けては出さない）

	kCount,
};

// 手単独攻撃種類
enum class SoloHandAttackType {
	kSlam,             // たたきつけ
	kPunch,            // パンチ（一直線の突進）
	kShotHoming,  // 3連時間差追尾射撃（目標ベクトルはプレイヤーの位置、ガチガチに追尾はしない）
	kShot,         // 5連時間差射撃（ポポポポポンと時間差で5つ出し、その後同時にプレイヤー向けて発射）

	kCount,
};

// 手同時攻撃種類
enum class PairHandAttackType {
	kPincer,  // 挟み撃ち
	kShot, // 交互に5発ずつプレイヤーに向けて射撃（追尾はしない）

	kCount,
};