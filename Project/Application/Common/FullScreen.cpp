#include "pch.h"
#include "FullScreen.h"

bool FullScreen::isFullScreen_ = false;
bool FullScreen::isStarted_ = false;

void FullScreen::Enter() {
	HWND hwnd = FindGameWindow();
	if (!hwnd || isFullScreen_) { return; }

	// 枠とタイトルバーを消す
	SetWindowLongPtr(hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);

	// ウィンドウがあるモニターの、画面全体の範囲を取る
	MONITORINFO monitor = {};
	monitor.cbSize = sizeof(monitor);
	GetMonitorInfo(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &monitor);
	RECT rc = monitor.rcMonitor;

	// モニターいっぱいに広げる（SWP_FRAMECHANGED でスタイルの変更を反映させる）
	SetWindowPos(hwnd, HWND_TOP, rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top,
		SWP_FRAMECHANGED | SWP_NOOWNERZORDER);

	isFullScreen_ = true;
}

void FullScreen::StartIfNeeded() {
	if (isStarted_) { return; }
	isStarted_ = true;

#ifndef USE_IMGUI
	// Release版は、起動したらフルスクリーンにする
	Enter();
#endif
}

HWND FullScreen::FindGameWindow() {
	// エンジンがウィンドウに付けているクラス名で探す
	return FindWindowW(L"CG2WindowClass", nullptr);
}
