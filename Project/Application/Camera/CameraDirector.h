#pragma once
#include <Engine.h>
#include "Camera.h"
#include "DebugParameter.h"

class Player;
class Boss;

/// <summary>
/// カメラの演出（突進のズーム、登場・第2フェーズ演出の見上げるカメラ）
/// 追従カメラの位置・回転に演出を足してカメラに入れる
/// </summary>
class CameraDirector {
public:
	CameraDirector(const Player* player, const Boss* boss);
	~CameraDirector() = default;

	/// <summary>
	/// 更新処理（追従カメラを入れた後に呼ぶ）
	/// </summary>
	/// <param name="camera">追従の位置・回転が入っているカメラ</param>
	void Update(GameEngine::Camera* camera);

private:
	// カメラの位置と回転
	struct Pose {
		Vector3 translate;
		Vector3 rotate;
	};

	// 突進のズームを足す
	Pose ApplyRush(const Pose& follow, float deltaTime);
	// 演出カメラ（相手の足元から見上げる）
	Pose CalcMoviePose() const;
	// 演出カメラの混ぜ具合を更新
	void UpdateMovieWeight(float deltaTime);

	// fromからtoを向く回転
	static Vector3 LookAtRotate(const Vector3& from, const Vector3& to);
	// 2つの位置・回転を混ぜる
	static Pose LerpPose(const Pose& a, const Pose& b, float t);
	// ゆっくり始まってゆっくり終わる
	static float EaseInOut(float t);
	// 目標へだんだん近づける（speedが大きいほど速い）
	static float Approach(float value, float target, float speed, float deltaTime);

	// 調整用の値をエディタに登録
	void RegisterParam();

private:
	// プレイヤー
	const Player* player_ = nullptr;
	// ボス
	const Boss* boss_ = nullptr;
	// パラメータ機能
	GameEngine::DebugParameter debugParame_{ "CameraDirector" };

	// -- 突進 --
	// 溜め中に引く量（追従の距離の倍率）
	float rushPullBackScale_ = 1.3f;
	// 突っ込み〜スロー中に寄る量（追従の距離の倍率）
	float rushZoomScale_ = 0.55f;
	// 寄る時に見る位置を相手の方へどれだけずらすか(0~1)
	float rushFocusRatio_ = 0.5f;
	// 引く速さ
	float rushPullBackSpeed_ = 15.0f;
	// 寄る速さ
	float rushZoomSpeed_ = 20.0f;
	// 元の視点に戻る速さ
	float rushReturnSpeed_ = 4.0f;
	// 今の距離の倍率
	float rushDistanceScale_ = 1.0f;
	// 今の見る位置のずらし具合
	float rushFocusWeight_ = 0.0f;

	// -- 演出 --
	// 演出カメラの位置（見る相手の足元から）
	Vector3 movieCameraOffset_ = { 0.0f,1.0f,-12.0f };
	// 演出カメラに切り替わる時間（実時間）
	float movieBlendInTime_ = 0.5f;
	// 演出カメラの混ぜ具合（0で追従、1で演出）
	float movieWeight_ = 0.0f;
	// 最初のフレームか（始まりは演出カメラから）
	bool isFirstFrame_ = true;
};
