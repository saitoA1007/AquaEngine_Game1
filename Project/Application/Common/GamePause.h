#pragma once
#include "FPSCounter.h"

/// <summary>
/// デバッグ用の一時停止
/// 時間の速さを0にして、ゲームの時間で動くものを止める
/// シーンのUpdateは回り続けるので、止めている間もパラメータの変更は反映される
/// </summary>
class GamePause {
public:
	// 止まっているか
	static bool IsPaused() { return isPaused_; }

	// 止める・動かす
	static void SetPause(bool isPause) {
		using namespace GameEngine;
		isPaused_ = isPause;
		// 動かす時は元の速さに戻す（スロー中なら次のフレームでスローがかけ直される）
		FpsCounter::SetTimeScale(isPaused_ ? 0.0f : 1.0f);
	}

	// 切り替える
	static void Toggle() { SetPause(!isPaused_); }

private:
	// 止まっているか
	static inline bool isPaused_ = false;
};
