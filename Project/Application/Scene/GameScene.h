#pragma once
#include "IScene.h"

// エンジン機能をインクルード
#include "Camera.h"
#include "DebugParameter.h"

#include "Application/Scene/Transition/Fade.h"
#include "Application/Player/Player.h"
#include "Application/Boss/Boss.h"
#include "Application/UI/Widgets/BossHudUI.h"
#include "Application/UI/Widgets/HpContainer.h"
#include "Application/UI/Widgets/PlayerHpUI.h"
#include "Application/UI/Widgets/ControlsHudUI.h"
#include "Application/UI/Widgets/MinimapUI.h"
#include "Application/UI/Widgets/RushPromptUI.h"
#include "Application/Camera/CameraDirector.h"
#include "Application/Effect/BossMovieEffect.h"
#include "Application/Boss/Pillar/PillarManager.h"
#include "Application/UI/Widgets/PillarGaugeUI.h"
#include "Application/UI/Effects/ScreenFlashUI.h"
#include "Application/UI/Effects/DamageVignetteUI.h"
#include "Application/UI/Widgets/SkipGaugeUI.h"
#include "Application/UI/Widgets/MovieNameUI.h"
#include "Animator.h"

#include <map>
#include <string>

class GameScene : public GameEngine::IScene {
public:
	GameScene();
	~GameScene();

	/// <summary>
	/// 初期化
	/// </summary>
	/// <param name="input"></param>
	void Initialize() override;

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update() override;

	/// <summary>
	/// デバック時、処理して良いものを更新する
	/// </summary>
	void DebugUpdate() override {}

	/// <summary>
	/// 描画処理
	/// </summary>
	void Draw() override;

	/// <summary>
	/// 次のシーン遷移する場面の名前を取得
	/// </summary>
	/// <returns></returns>
	std::string NextSceneName() override { return nextSceneName_; }	

	/// <summary>
	/// 遷移する演出
	/// </summary>
	/// <returns></returns>
	std::unique_ptr<ITransitionEffect> GetTransitionEffect() override { return std::make_unique<Fade>(); }

private:

	/// <summary>
	/// 入力のコマンドを設定する
	/// </summary>
	void InputRegisterCommand();

	/// <summary>
	/// カメラをプレイヤーに追従
	/// </summary>
	void UpdateFollowCamera();

	/// <summary>
	/// 平行光源に調整用の値を入れる
	/// </summary>
	void ApplySceneLight();

	/// <summary>
	/// ムービー中はUIを消して、終わったらフェードインさせる
	/// </summary>
	void UpdateUiFade();

	/// <summary>
	/// 長押しでムービーをスキップする
	/// </summary>
	void UpdateSkip();

	/// <summary>
	/// キーボード・マウス・パッドのどれかのボタンが押されているか
	/// </summary>
	bool IsAnyButtonHeld() const;

private: // シーン機能

	// -- メインカメラ --
	std::unique_ptr<GameEngine::Camera> mainCamera_;
	// カメラのオフセット
	Vector3 cameraOffset_ = { 0.0f,10.0f,-10.0f };
	// 見下ろし角度
	float cameraPitch_ = 0.785f;
	// カメラの左右の角度
	float cameraYaw_ = 0.0f;
	// オフセットから角度を自動で計算するか
	bool isAutoLookAt_ = true;
	// パラメータ機能
	GameEngine::DebugParameter debugParame_{ "FollowCamera" };

	// -- 平行光源（hierarchyの SceneLight でいじる） --
	GameEngine::DebugParameter lightParame_{ "SceneLight" };
	// 向き（光が進む方向）
	Vector3 lightDirection_ = { 0.0f,-1.0f,0.0f };
	// 強さ
	float lightIntensity_ = 0.9f;
	// 色
	Vector4 lightColor_ = { 1.0f,1.0f,1.0f,1.0f };
	// カメラの演出（突進のズーム、登場・第2フェーズ演出）
	std::unique_ptr<CameraDirector> cameraDirector_;
	// 登場演出のパーティクル
	std::unique_ptr<BossMovieEffect> bossMovieEffect_;

	// -- デバッグ用のやり直し --
	// 次のシーンの名前（やり直す時は自分と同じGame）
	std::string nextSceneName_ = "Title";
	// やり直した時に、どのフェーズから始めるか（シーンを作り直しても残るようにstatic）
	inline static int32_t startPhase_ = 1;
	// 第2フェーズから始めるのを、最初の更新で行うか
	bool isStartSecondPhase_ = false;
	// 凍らせられる柱の管理
	std::unique_ptr<PillarManager> pillarManager_;
	// 柱の凍結ゲージの表示
	PillarGaugeUI* pillarGauge_ = nullptr;
	// 衝撃波の炎（広がる球の大きさに合わせて出すので、エフェクトではなくパーティクルを直接持つ）
	GameEngine::ParticleBehavior* shockWaveFire_ = nullptr;

	// プレイヤー
	Player* player_ = nullptr;

	// ボス
	Boss* boss_ = nullptr;

	// ボスのHP・凍結ゲージ
	BossHudUI* bossHud_ = nullptr;

	// プレイヤーのHP
	PlayerHpUI* playerHp_ = nullptr;

	// 右下の操作説明
	ControlsHudUI* controlsHud_ = nullptr;

	// 左下のミニマップ
	MinimapUI* minimap_ = nullptr;

	// 突進できる時の表示
	RushPromptUI* rushPrompt_ = nullptr;

	// ボスの死亡演出の閃光
	ScreenFlashUI* screenFlash_ = nullptr;

	// 攻撃を受けた時の、画面の端の赤い光
	DamageVignetteUI* damageVignette_ = nullptr;

	// ムービーで出す名前
	MovieNameUI* movieName_ = nullptr;

	// -- ムービー中のUI（hierarchyの UiFade でいじる） --
	GameEngine::DebugParameter uiFadeParame_{ "UiFade" };
	// ムービーが終わってからUIが出きるまでの時間（実時間）
	float uiFadeInTime_ = 0.5f;

	// -- ムービーのスキップ --
	// 長押しの溜まり具合の表示
	SkipGaugeUI* skipGauge_ = nullptr;
	// スキップするのに長押しする時間（実時間）
	float skipHoldTime_ = 1.0f;
	// 長押ししている時間
	float skipHoldTimer_ = 0.0f;
	// 一度離したか（押しっぱなしのままムービーに入っても、すぐにはスキップしない）
	bool isSkipReady_ = false;

	// -- アニメーションデータ（オブジェクトはここを指すので、シーンが持っておく） --
	std::map<std::string, AnimationData> playerAnimations_;
	std::map<std::string, AnimationData> bossAnimations_;
	std::map<std::string, AnimationData> handAnimationsR_;
	std::map<std::string, AnimationData> handAnimationsL_;

};