#pragma once
#include <cstdint>

/// <summary>
/// ムービーに入る時に、弾や爆発などの攻撃を全部消すための合図
/// 消してほしい時に数を1つ増やす。攻撃は作られた時の数と今の数が違ったら自分を消す
/// </summary>
class MovieCleanup {
public:
	// 全部消してほしいと頼む
	static void Request() { count_++; }

	// 今の数（攻撃は作られた時にこれを覚えておく）
	static uint32_t GetCount() { return count_; }

	// 覚えた数の後に、消してほしいと頼まれたか
	static bool IsRequested(uint32_t savedCount) { return savedCount != count_; }

private:
	// 頼まれた回数
	static inline uint32_t count_ = 0;
};
