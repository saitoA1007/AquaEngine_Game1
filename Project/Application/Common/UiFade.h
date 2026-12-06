#pragma once

/// <summary>
/// ムービー中にUIを消して、終わったらフェードインさせるための濃さ
/// シーンが値を決めて、UIは色の濃さにこれを掛ける
/// </summary>
class UiFade {
public:
	// 今の濃さ(0で見えない、1で普通)
	static float GetAlpha() { return alpha_; }

	// 濃さを設定
	static void SetAlpha(float alpha) { alpha_ = alpha; }

	// 見えているか（0なら描画しなくていい）
	static bool IsVisible() { return alpha_ > 0.0f; }

private:
	// 今の濃さ
	static inline float alpha_ = 1.0f;
};
