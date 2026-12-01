#pragma once
#include <Engine.h>
#include "Camera.h"
#include "DebugParameter.h"
#include "PostProcess/PostEffectManager.h"
#include <random>
#include <string>

class Player;
class Boss;

/// <summary>
/// カメラの演出（突進のズーム、登場・第2フェーズ演出の見上げるカメラ）
/// 追従カメラの位置・回転に演出を足してカメラに入れる
/// 追従カメラは、プレイヤーと敵が全員写るように見る位置と距離を変える
/// </summary>
class CameraDirector {
public:
	CameraDirector(const Player* player, const Boss* boss, GameEngine::PostEffectManager* postEffectManager);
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

	// プレイヤーと敵が全員写る見る位置と距離を更新
	void UpdateFraming(float deltaTime, const Vector3& rotate);
	// 回転から前・右・上の向きを求める
	static void CalcAxes(const Vector3& rotate, Vector3& forward, Vector3& right, Vector3& up);
	// 突進のズームを足す
	Pose ApplyRush(const Pose& follow, float deltaTime);
	// 演出カメラ（相手の足元から見上げる）
	Pose CalcMoviePose() const;
	// 演出カメラの混ぜ具合を更新
	void UpdateMovieWeight(float deltaTime);
	// 雄たけびのカメラの揺れを足す
	void ApplyRoarShake(Pose& pose);
	// 雄たけびの画面のぼかしを更新
	void UpdateRoarBlur();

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

	// -- 全員を写す --
	// 写す範囲の外側の余白
	float frameMargin_ = 4.0f;
	// プレイヤーを囲む箱の大きさ（中心から端まで）
	float playerBoxSize_ = 1.0f;
	// 敵1体を囲む箱の大きさ（中心から端まで）
	float enemyBoxSize_ = 2.0f;
	// 箱の高さ（浮いている手も入るように）
	float frameBoxHeight_ = 3.0f;
	// 一番寄った時の距離
	float frameMinDistance_ = 15.0f;
	// 一番引いた時の距離
	float frameMaxDistance_ = 150.0f;
	// 縦の画角（エンジンのカメラと同じ値にする）
	float fovY_ = 0.45f;
	// 画面の横幅/縦幅
	float aspectRatio_ = 1280.0f / 720.0f;
	// 見る位置と距離が追いつく速さ
	float frameSpeed_ = 3.0f;
	// 今の見る位置
	Vector3 frameCenter_ = { 0.0f,0.0f,0.0f };
	// 今の距離
	float frameDistance_ = 50.0f;

	// -- 突進 --
	// 溜め中に引く量（今の距離の倍率）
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
	// 手が開いた後（少し引いた後）の演出カメラの位置
	Vector3 movieCameraOffsetOpen_ = { 0.0f,4.0f,-16.0f };
	// 雄たけびの時のカメラの揺れ幅
	float roarShakeAmount_ = 0.25f;
	// 雄たけびの時の画面のぼかしの強さ（一番強い時）
	float roarBlurStrength_ = 4.0f;
	// ポストエフェクトの管理（エディタでグラフが読み直されることがあるので、ノードは毎回名前で探す）
	GameEngine::PostEffectManager* postEffectManager_ = nullptr;
	// ぼかしのノードの名前（PostEffectGraph.jsonの名前と合わせる）
	std::string screenBlurVerticalName_ = "ScreenBlurVertical";
	std::string screenBlurHorizontalName_ = "ScreenBlurHorizontal";
	// 揺れ用の乱数
	std::mt19937 randomEngine_{ std::random_device{}() };
	// 演出カメラに切り替わる時間（実時間）
	float movieBlendInTime_ = 0.5f;
	// 演出カメラの混ぜ具合（0で追従、1で演出）
	float movieWeight_ = 0.0f;
	// 最初のフレームか（始まりは演出カメラから）
	bool isFirstFrame_ = true;
};
