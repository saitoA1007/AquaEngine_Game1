#pragma once
#include <memory>
#include <Engine.h>
#include "Camera.h"
#include "DebugParameter.h"

/// <summary>
/// タイトル画面のカメラ（ステージの上を回りながら見下ろす）
/// </summary>
class TitleCamera {
public:
	TitleCamera();
	~TitleCamera() = default;

	/// <summary>
	/// 回して、カメラの位置と向きを決める
	/// </summary>
	/// <param name="camera">動かすカメラ</param>
	void Update(GameEngine::Camera* camera);

private:
	// パラメータ機能
	std::unique_ptr<GameEngine::DebugParameter> debugParame_;

	// 今の回っている角度(ラジアン)
	float angle_ = 0.0f;

	// 回る中心
	Vector3 center_ = { 0.0f,0.0f,0.0f };
	// 回る速さ(ラジアン/秒)
	float orbitSpeed_ = 0.15f;
	// 中心からの横の距離
	float distance_ = 46.0f;
	// カメラの高さ
	float height_ = 38.0f;
	// 見る点の高さ
	float lookAtHeight_ = 2.0f;
};
