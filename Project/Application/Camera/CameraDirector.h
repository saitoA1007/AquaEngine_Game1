#pragma once
#include <Engine.h>
#include "Camera.h"
#include "DebugParameter.h"
#include "PostProcess/PostEffectManager.h"
#include <random>
#include <string>

class Player;
class Boss;
class PillarManager;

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

	// 突進のカメラ演出（寄る・引く・砕いた時のカット）がまだ戻りきっていないか（戻るまでプレイヤーを動かさない）
	bool IsRushCameraActive() const;

	/// <summary>
	/// 柱の管理を設定（凍った柱も写す範囲に入れる）
	/// </summary>
	void SetPillarManager(const PillarManager* pillarManager) { pillarManager_ = pillarManager; }

	// 結果の画面のぼかしの強さを設定(0~1)
	void SetResultBlurRate(float rate) { resultBlurRate_ = rate; }
	// 画面のぼかしだけ更新する（カメラを動かさないタイトルでも、前のシーンのぼかしを残さないため）
	void UpdateBlurOnly() { UpdateRoarBlur(); }

	/// <summary>
	/// 突進のカメラを全部やめて、すぐに演出カメラにする（暗転してムービーに切り替えた瞬間）
	/// </summary>
	void ResetForMovie();

private:
	// カメラの位置と回転
	struct Pose {
		Vector3 translate;
		Vector3 rotate;
	};

	// 砕いた時のカットの値（手とボスで分ける）
	struct BreakShotParam {
		// 寄りきった時の距離
		float minDistance = 8.0f;
		// 見下ろす角度（度）
		float pitch = 20.0f;
		// 飛んできた方向とカメラの向きの角度（度。90で真横から見る。プレイヤーが左手前、相手が右奥になる）
		float yawAngle = 65.0f;
		// 見る位置の高さのずらし
		float focusOffsetY = 0.0f;
		// 見る位置をプレイヤーと相手のどこにするか（0でプレイヤー、1で相手）
		float focusRatio = 0.6f;
	};

	// プレイヤーと敵が全員写る見る位置と距離を更新
	void UpdateFraming(float deltaTime, const Vector3& rotate);
	// 箱の角が全部画面に入るのに必要な距離（注視点からカメラまで）
	float CalcFitDistance(const Vector3& center, float minX, float maxX, float minZ, float maxZ, float bottom, float top, const Vector3& rotate) const;
	// 回転から前・右・上の向きを求める
	static void CalcAxes(const Vector3& rotate, Vector3& forward, Vector3& right, Vector3& up);
	// 突進のズームを足す
	Pose ApplyRush(const Pose& follow, float deltaTime);
	// 最後の相手へ飛ぶ時に引く画角を決める（飛び始めた瞬間に1回だけ）
	void LatchFinalPull(const Vector3& rotate);
	// 砕いた時のカットを決める（砕いた瞬間に1回だけ）
	void LatchBreakShot(const Vector3& rotate, float currentDistance);
	// 砕いた時のカットの回転（今のパラメータから毎フレーム求める）
	Vector3 CalcBreakRotate(const Vector3& followRotate) const;
	// 砕いた相手に合わせた、砕いた時のカットの値
	const BreakShotParam& GetBreakParam() const;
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
	// 凍った柱1本を囲む箱の大きさ（中心から端まで）
	float pillarBoxSize_ = 2.0f;
	// 凍った柱もカメラに収めるか（ミニマップで見せるので、今はオフ）
	bool isIncludeFrozenPillars_ = false;
	// 柱の管理
	const PillarManager* pillarManager_ = nullptr;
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
	// 最後の相手へ飛ぶ時の、プレイヤーと相手の周りの余白
	float finalFrameMargin_ = 1.5f;
	// 最後の相手に当たった後、元のカメラに戻る速さ
	float finalReturnSpeed_ = 6.0f;
	// 最後の相手へ飛ぶ時に引く量（プレイヤーと相手が収まる距離の倍率）
	float finalPullBackScale_ = 1.4f;
	// 最後の相手へ飛ぶ時に引く速さ
	float finalPullSpeed_ = 15.0f;
	// 引く具合(0~1)
	float finalPullWeight_ = 0.0f;
	// 引いた時に見る位置
	Vector3 finalPullCenter_ = { 0.0f,0.0f,0.0f };
	// 引いた時の距離
	float finalPullDistance_ = 30.0f;
	// 最後の相手へ飛ぶ方向
	Vector3 finalDashDir_ = { 0.0f,0.0f,1.0f };
	// 砕いた時のカットに切り替わるまでの時間（実時間）
	float finalAngleBlendTime_ = 0.1f;
	// 砕いた時に寄りきるまでの時間（実時間）
	float breakZoomTime_ = 0.4f;
	// 砕いてからの時間
	float breakTimer_ = 0.0f;
	// 砕いた時に寄り始める距離
	float breakStartDistance_ = 30.0f;
	// 前のフレームで砕いた後のスロー中だったか
	bool wasBreakFocus_ = false;
	// 砕いた時のカットの混ぜ具合(0~1)
	float finalFocusWeight_ = 0.0f;
	// 手を砕いた時
	BreakShotParam breakHand_;
	// ボスを砕いた時
	BreakShotParam breakBoss_ = { 12.0f, 20.0f, 65.0f, 0.0f, 0.6f };
	// 決めたカットの、見る位置（砕いた相手）
	Vector3 finalShotTargetPos_ = { 0.0f,0.0f,0.0f };
	// 引く画角を決めた時の、最後の相手へ飛んだ回数（変わったら決め直す）
	uint32_t latchedFinalDashCount_ = 0;

	// -- 連鎖中 --
	// 連鎖中のプレイヤーまでの距離
	float chainDistance_ = 20.0f;
	// 連鎖中にプレイヤーを追いかける速さ
	float chainFollowSpeed_ = 12.0f;
	// 連鎖中のカメラへ移る速さ
	float chainBlendSpeed_ = 10.0f;
	// 連鎖中のカメラの混ぜ具合(0~1)
	float chainShotWeight_ = 0.0f;
	// 連鎖中に見る位置
	Vector3 chainFocus_ = { 0.0f,0.0f,0.0f };
	// 今の見る位置のずらし具合
	float rushFocusWeight_ = 0.0f;
	// 突進の演出が戻ったとみなす混ぜ具合（これより小さくなったらプレイヤーを動かせる）
	float controlLockThreshold_ = 0.05f;

	// -- 演出 --
	// 演出カメラの位置（見る相手の足元から）
	Vector3 movieCameraOffset_ = { 0.0f,1.0f,-12.0f };
	// 手が開いた後（少し引いた後）の演出カメラの位置
	Vector3 movieCameraOffsetOpen_ = { 0.0f,4.0f,-16.0f };
	// ボスの死亡演出のカメラの位置（ボスの足元から）
	Vector3 deathCameraOffset_ = { 0.0f,3.0f,-14.0f };
	// ボスの死亡演出のカメラに切り替わる時間（実時間）
	float deathBlendInTime_ = 0.6f;
	// 雄たけびの時のカメラの揺れ幅
	float roarShakeAmount_ = 0.25f;
	// 雄たけびの時の画面のぼかしの強さ（一番強い時）
	float roarBlurStrength_ = 4.0f;
	// 結果の画面のぼかしの一番強い時の強さ
	float resultBlurStrength_ = 6.0f;
	// 結果の画面のぼかしの強さ(0~1。シーンが決める)
	float resultBlurRate_ = 0.0f;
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
