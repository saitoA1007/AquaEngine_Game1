#pragma once
#include <Windows.h>

/// <summary>
/// 枠なしで、モニターいっぱいにウィンドウを広げる（ボーダーレスのフルスクリーン）
/// 描く解像度はそのままで、ウィンドウに合わせて引き伸ばして表示される
/// </summary>
class FullScreen {
public:
	/// <summary>
	/// フルスクリーンにする
	/// </summary>
	static void Enter();

	/// <summary>
	/// 起動して最初の1回だけ、Release版ならフルスクリーンにする（毎フレーム呼んでよい）
	/// </summary>
	static void StartIfNeeded();

	// フルスクリーンか
	static bool IsFullScreen() { return isFullScreen_; }

private:
	// エンジンが作ったゲームのウィンドウを探す
	static HWND FindGameWindow();

private:
	// フルスクリーンか
	static bool isFullScreen_;
	// 起動時の処理をもうしたか
	static bool isStarted_;
};
