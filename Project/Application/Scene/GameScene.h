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
#include "Application/UI/Widgets/BreakOverlayUI.h"
#include "Application/UI/Widgets/ResultUI.h"
#include "Application/UI/Widgets/ChainCounterUI.h"
#include "Application/UI/Widgets/RushPromptUI.h"
#include "Application/Camera/CameraDirector.h"
#include "Application/Effect/BossMovieEffect.h"
#include "Application/Boss/Pillar/PillarManager.h"
#include "Application/UI/Widgets/PillarGaugeUI.h"
#include "Application/UI/Effects/ScreenFlashUI.h"
#include "Application/UI/Effects/DamageVignetteUI.h"
#include "Application/UI/Widgets/SkipGaugeUI.h"
#include "Application/UI/Widgets/MovieNameUI.h"
#include "Application/UI/Widgets/TitleUI.h"
#include "Application/Camera/TitleCamera.h"
#include "Application/Stage/IceFloor.h"
#include "Application/Stage/SkyDome.h"
#include "Application/Stage/SealStone.h"
#include "Application/UI/Widgets/SealStoneGaugeUI.h"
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
	/// ブレイクの演出中は、ミニマップと操作説明を消す
	/// </summary>
	void UpdateBreakHide();

	/// <summary>
	/// 負けた時・勝った時の結果の流れ（スロー→結果の画面→暗転→シーンを移る）
	/// </summary>
	void UpdateResult();

	/// <summary>
	/// 結果の流れを始める
	/// </summary>
	void StartResult(ResultUI::Type type);

	/// <summary>
	/// 全部を描かないようにする（シーンを移る前に、GPUが使っている物を減らす）
	/// </summary>
	void HideAll();

	/// <summary>
	/// キーボード・マウス・パッドのどれかのボタンが押されているか
	/// </summary>
	bool IsAnyButtonHeld() const;

	/// <summary>
	/// タイトルに入る（プレイヤー・ボス・手を止めて隠す）
	/// </summary>
	void EnterTitle();

	/// <summary>
	/// タイトルの更新（カメラを回して、選んだ物に応じて本番を始める・やめる）
	/// </summary>
	void UpdateTitle();

	/// <summary>
	/// 本番を始める（真っ暗な間に、隠していた物を戻して登場ムービーから）
	/// </summary>
	void StartBattle();

	/// <summary>
	/// プレイヤー・ボス・手を動かす・描くか
	/// </summary>
	void SetBattleObjectsActive(bool isActive);

	/// <summary>
	/// 封印石の周りに柱を立てる（タイトルとチュートリアル用）
	/// </summary>
	void PlaceTutorialPillars();

	/// <summary>
	/// チュートリアルを始める（タイトルが真っ暗になった時。プレイヤーだけ出す）
	/// </summary>
	void StartTutorial();

	/// <summary>
	/// チュートリアルの更新（封印石を砕いたら、スロー→暗転→本番）
	/// </summary>
	void UpdateTutorial();

	/// <summary>
	/// BGMの更新（場面に合わせて曲を変えて、暗転に合わせて小さくする）
	/// </summary>
	void UpdateBgm();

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
	// シーンを作り直した時に、タイトルから始めるか（リトライの時は飛ばす。作り直しても残るようにstatic）
	inline static bool isStartTitle_ = true;
	// 第2フェーズから始めるのを、最初の更新で行うか
	bool isStartSecondPhase_ = false;
	// 第2フェーズの曲にしたか（第2フェーズのムービーに切り替えた瞬間から）
	bool isSecondPhaseBgm_ = false;
	// BGMを鳴らさないか（死亡ムービーに切り替えた瞬間から）
	bool isBgmSilent_ = false;
	// 凍らせられる柱の管理
	std::unique_ptr<PillarManager> pillarManager_;
	// 柱の凍結ゲージの表示
	PillarGaugeUI* pillarGauge_ = nullptr;
	// 衝撃波の炎（広がる球の大きさに合わせて出すので、エフェクトではなくパーティクルを直接持つ）
	GameEngine::ParticleBehavior* shockWaveFire_ = nullptr;

	// 氷の床（ステージの床の上に重ねて描く）
	IceFloor* iceFloor_ = nullptr;
	// 回り続ける天球
	SkyDome* skyDome_ = nullptr;

	// -- タイトル --
	// 今の段階
	enum class FlowState {
		kTitle,       // タイトル
		kTutorial,    // チュートリアル（封印石を砕くまで）
		kStartBattle, // 本番を始めた直後（タイトルの暗転を外す）
		kBattle,      // 本番
	};
	FlowState flowState_ = FlowState::kBattle;

	// -- チュートリアル --
	// 段階
	enum class TutorialStep {
		kFadeIn,  // 暗転から明るくする
		kPlay,    // 遊んでいる（封印石を砕くまで）
		kSlow,    // 砕いた瞬間のスロー
		kFadeOut, // スローのまま暗転する
	};
	TutorialStep tutorialStep_ = TutorialStep::kFadeIn;
	// 段階に入ってからの時間（実時間）
	float tutorialTimer_ = 0.0f;
	// 真ん中の封印石
	SealStone* sealStone_ = nullptr;
	// 封印石の凍結ゲージ
	SealStoneGaugeUI* sealStoneGauge_ = nullptr;
	// チュートリアルの調整値
	GameEngine::DebugParameter tutorialParame_{ "Tutorial" };
	// 明るくする時間
	float tutorialFadeInTime_ = 0.6f;
	// 砕いた後のスローの時間（実時間）と、時間の速さ
	float tutorialSlowTime_ = 1.0f;
	float tutorialSlowScale_ = 0.25f;
	// スローのまま暗転する時間
	float tutorialFadeOutTime_ = 0.8f;
	// 封印石の周りに立てる柱の数と、封印石からの距離
	int32_t tutorialPillarCount_ = 3;
	float tutorialPillarRadius_ = 7.0f;
	// タイトルのカメラ
	std::unique_ptr<TitleCamera> titleCamera_;
	// タイトルのUI
	TitleUI* titleUI_ = nullptr;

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

	// 砕いた時の「BREAK!」の演出
	BreakOverlayUI* breakOverlay_ = nullptr;
	// 柱をつないだ数（「3 CHAIN」）
	ChainCounterUI* chainCounter_ = nullptr;

	// -- 結果の画面（hierarchyの ResultFlow でいじる） --
	// 結果の流れの段階
	enum class ResultState {
		kNone,    // ゲーム中
		kSlowing, // だんだん遅くして、ぼかしていく
		kShowing, // 時間が止まって、結果の画面を出している
		kFadeOut, // 選んだので暗転している
		kHide,    // 真っ暗のまま、全部描かずに数フレーム待つ（GPUが使い終わるのを待つ）
	};
	ResultState resultState_ = ResultState::kNone;
	// 結果の画面
	ResultUI* result_ = nullptr;
	// 結果の種類
	ResultUI::Type resultType_ = ResultUI::Type::kDefeat;
	// 今の段階になってからの時間（実時間）
	float resultTimer_ = 0.0f;
	// 真っ暗になってから待ったフレーム数
	int32_t hideFrameCount_ = 0;
	// 全部描かないようにしたか
	bool isHideAll_ = false;
	GameEngine::DebugParameter resultParame_{ "ResultFlow" };
	// だんだん遅くして時間が止まるまでの時間（実時間）
	float resultSlowTime_ = 1.5f;
	// 選んでから真っ暗になるまでの時間（実時間）
	float resultFadeTime_ = 0.6f;
	// 真っ暗になってから、シーンを移るまでに待つフレーム数
	int32_t resultHideFrames_ = 4;
	// ブレイクの演出中に、ミニマップと操作説明を消す濃さ
	float breakHideAlpha_ = 1.0f;
	// 消すのにかける時間（実時間）
	float breakHideOutTime_ = 0.1f;
	// 戻すのにかける時間（実時間）
	float breakHideInTime_ = 0.4f;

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