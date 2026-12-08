#include "pch.h"
#include "GameScene.h"
#include "ImguiManager.h"
using namespace GameEngine;

#include "PostProcess/PostEffectData.h"
#include "Application/Common/GamePause.h"
#include "Application/Effect/GameEffect.h"
#include "Application/Effect/GameSound.h"
#include "Application/Camera/CameraShake.h"
#include "Application/Common/UiFade.h"
#include "ParticleBehavior.h"
#include "Application/Common/MovieCleanup.h"
#include "Application/Common/FullScreen.h"
#include "Application/Boss/Pillar/IcePillar.h"
#include "FPSCounter.h"

#include <cmath>
#include <algorithm>

GameScene::~GameScene() {
	// 出ているエフェクトを全部消す（エフェクトの管理はシーンをまたいで残るため）
	GameEffect::StopAll();
	// カメラの揺れも止める
	CameraShake::Clear();
	// UIは見える状態に戻す（シーンをまたいで残るため）
	UiFade::SetAlpha(1.0f);
	// 時間の速さも元に戻す（結果の画面で止めたまま次のシーンへ行かないように）
	FpsCounter::SetTimeScale(1.0f);
	// BGMを止める（次のシーンで鳴らし直す）
	GameSound::StopBGM();
}

GameScene::GameScene() {
	// 入力コマンド設定s
	InputRegisterCommand();

	// エフェクトをどこからでも出せるようにする
	GameEffect::SetManager(effectsManager_);
	// 効果音とBGMの音量を用意する
	GameSound::Initialize();

	// やり直しで第2フェーズからと頼まれていたら、最初の更新で始める（次からはまた第1フェーズから）
	isStartSecondPhase_ = (startPhase_ == 2);
	startPhase_ = 1;
	// タイトルから始めるか（次に作り直した時は、頼まれなければタイトルから）
	bool isTitle = isStartTitle_ && !isStartSecondPhase_;
	isStartTitle_ = true;

	// 背景を設定
	uint32_t skyboxGH = textureManager_->GetHandleByName("night_sky_1k.dds");
	renderQueue_->SetSkyboxTexture(skyboxGH);
	// 回り続ける天球（床に映る星も一緒に流れる）
	skyDome_ = gameObjectManager_->AddObject<SkyDome>(modelManager_->GetNameByModel("skyDome.obj"), textureManager_->GetHandleByName("NightSky_Equirect.png"));

	// メインカメラの初期化
	mainCamera_ = std::make_unique<Camera>();
	mainCamera_->Initialize({ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,-10.0f} }, 1280, 720);
	// 描画に使用するカメラを設定
	renderQueue_->SetCamera(mainCamera_.get());

	// ライトを設定（値は SceneLight グループで調整する）
	int lightIndex = 0;
	lightParame_.Register("Direction", lightDirection_, lightIndex++);
	lightParame_.Register("Intensity", lightIntensity_, lightIndex++);
	lightParame_.Register("Color", lightColor_, lightIndex++);
	lightParame_.Apply();
	ApplySceneLight();


	// プレイヤーを生成
	auto* playerModel = modelManager_->GetNameByModel("Player.gltf");
	auto* bulletModel = modelManager_->GetNameByModel("PlayerIceBullet.obj");
	player_ = gameObjectManager_->AddObject<Player>(inputCommand_, playerModel, gameObjectManager_, bulletModel);

	// アニメーションデータを取得（AnimationsRegister.json に登録した名前）
	playerAnimations_ = animationManager_->GetNameByAnimations("Player");
	bossAnimations_ = animationManager_->GetNameByAnimations("Boss");
	handAnimationsR_ = animationManager_->GetNameByAnimations("BossHand_R");
	handAnimationsL_ = animationManager_->GetNameByAnimations("BossHand_L");
	player_->SetAnimations(&playerAnimations_);

	// ボスを生成（弾・爆発・範囲表示は今は仮のもの）
	BossModels bossModels;
	bossModels.body = modelManager_->GetNameByModel("Boss.gltf");
	bossModels.handR = modelManager_->GetNameByModel("BossHand_R.gltf");
	bossModels.handL = modelManager_->GetNameByModel("BossHand_L.gltf");
	bossModels.handIce1R = modelManager_->GetNameByModel("BossHand_R_Ice1.gltf");
	bossModels.handIce1L = modelManager_->GetNameByModel("BossHand_L_Ice1.gltf");
	bossModels.handIce2R = modelManager_->GetNameByModel("BossHand_R_Ice2.gltf");
	bossModels.handIce2L = modelManager_->GetNameByModel("BossHand_L_Ice2.gltf");
	bossModels.handFrozenIceR = modelManager_->GetNameByModel("BossHand_R_FrozenIce.obj");
	bossModels.handFrozenIceL = modelManager_->GetNameByModel("BossHand_L_FrozenIce.obj");
	bossModels.bossIce1 = modelManager_->GetNameByModel("Boss_Ice1.obj");
	bossModels.bossIce2 = modelManager_->GetNameByModel("Boss_Ice2.obj");
	bossModels.bossFrozenIce = modelManager_->GetNameByModel("Boss_FrozenIce.obj");
	bossModels.bossAnimations = &bossAnimations_;
	bossModels.handAnimationsR = &handAnimationsR_;
	bossModels.handAnimationsL = &handAnimationsL_;
	bossModels.bullet = modelManager_->GetNameByModel("BossBullet.obj");
	bossModels.sphere = modelManager_->GetNameByModel("sphere.obj");
	bossModels.mine = modelManager_->GetNameByModel("Mine.obj");
	bossModels.rangeCircle = modelManager_->GetNameByModel("sphere.obj");
	bossModels.rangeRect = modelManager_->GetNameByModel("cube.obj");
	boss_ = gameObjectManager_->AddObject<Boss>(bossModels, gameObjectManager_, player_);

	// プレイヤーに突進の相手を教える
	player_->SetBoss(boss_);

	// 凍らせられる柱（手やボスが砕かれた後に落としてくる）
	auto* pillarModel = modelManager_->GetNameByModel("IcePillar.obj");
	pillarManager_ = std::make_unique<PillarManager>(gameObjectManager_, pillarModel, bossModels.rangeCircle, bossModels.rangeRect, player_);
	boss_->SetPillarManager(pillarManager_.get());
	player_->SetPillarManager(pillarManager_.get());
	pillarManager_->SetBoss(boss_);

	// 真ん中の封印石（チュートリアルで砕くと、ボス戦が始まる）
	sealStone_ = gameObjectManager_->AddObject<SealStone>(modelManager_->GetNameByModel("SealStone.obj"), modelManager_->GetNameByModel("SealStone_Ice.obj"));

	// 氷の床（下にあるステージの床を、氷越しに見せる）
	iceFloor_ = gameObjectManager_->AddObject<IceFloor>(modelManager_->GetNameByModel("ArenaFloor.obj"));

	// 衝撃波の炎（見た目は Resources/Json/GameData/FX_ShockWaveFire.json）
	shockWaveFire_ = gameObjectManager_->AddObject<ParticleBehavior>("FX_ShockWaveFire", 512, textureManager_, modelManager_->GetNameByModel("plane.obj"));
	shockWaveFire_->SetEmitting(false);
	boss_->SetShockWaveFire(shockWaveFire_);

	// カメラの演出
	cameraDirector_ = std::make_unique<CameraDirector>(player_, boss_, postEffectManager_);
	cameraDirector_->SetPillarManager(pillarManager_.get());

	// 登場演出のパーティクル（板ポリに丸い画像を貼る）
	bossMovieEffect_ = std::make_unique<BossMovieEffect>(boss_);

	// UIを生成（白い画像に色を付けて使う）
	uint32_t whiteGH = textureManager_->GetHandleByName("white2x2.png");
	// 攻撃を受けた時の、画面の端の赤い光（HPなどのUIより下に出すので先に作る）
	damageVignette_ = gameObjectManager_->AddObject<DamageVignetteUI>(player_, textureManager_->GetHandleByName("DamageVignette.png"));

	// 砕いた時の「BREAK!」の演出（ボスのHPより奥に出すので先に作る）
	breakOverlay_ = gameObjectManager_->AddObject<BreakOverlayUI>(player_, textureManager_->GetHandleByName("BreakChevron.png"),
		textureManager_->GetHandleByName("BreakText.png"), whiteGH);

	// 柱をつないだ数（「3 CHAIN」）
	chainCounter_ = gameObjectManager_->AddObject<ChainCounterUI>(player_, textureManager_->GetHandleByName("ChainDigits.png"), textureManager_->GetHandleByName("ChainLabel.png"));

	bossHud_ = gameObjectManager_->AddObject<BossHudUI>(boss_, whiteGH,
		textureManager_->GetHandleByName("HpName_Lef.png"), textureManager_->GetHandleByName("HpName_Rai.png"), textureManager_->GetHandleByName("HpName_Sen.png"),
		textureManager_->GetHandleByName("HudTriangle_LowerRight.png"), textureManager_->GetHandleByName("HudTriangle_UpperLeft.png"));
	playerHp_ = gameObjectManager_->AddObject<PlayerHpUI>(textureManager_->GetHandleByName("PlayerFace.png"), textureManager_->GetHandleByName("HpDigits.png"));

	// 突進できる時の表示
	uint32_t rushSpaceGH = textureManager_->GetHandleByName("RushButton_Space.png");
	uint32_t rushRBGH = textureManager_->GetHandleByName("RushButton_RB.png");
	rushPrompt_ = gameObjectManager_->AddObject<RushPromptUI>(player_, mainCamera_.get(), whiteGH, rushSpaceGH, rushRBGH);

	// 柱の凍結ゲージ
	pillarGauge_ = gameObjectManager_->AddObject<PillarGaugeUI>(pillarManager_.get(), mainCamera_.get(), textureManager_->GetHandleByName("PillarRingGauge.png"));
	// 封印石の凍結ゲージ（ボスの凍結ゲージと同じ見た目で、石の頭上に出す）
	sealStoneGauge_ = gameObjectManager_->AddObject<SealStoneGaugeUI>(sealStone_, mainCamera_.get(), textureManager_->GetHandleByName("white2x2.png"),
		textureManager_->GetHandleByName("HudTriangle_LowerRight.png"), textureManager_->GetHandleByName("HudTriangle_UpperLeft.png"));
	playerHp_->SetCurrentHp(player_->GetHp());

	// 右下の操作説明（パッドとキーボードで絵を切り替える）
	controlsHud_ = gameObjectManager_->AddObject<ControlsHudUI>(textureManager_->GetHandleByName("ControlsHud_Pad.png"), textureManager_->GetHandleByName("ControlsHud_Keyboard.png"));

	// 左下のミニマップ
	MinimapUI::Textures minimapTextures;
	minimapTextures.base = textureManager_->GetHandleByName("MinimapBase.png");
	minimapTextures.arrow = textureManager_->GetHandleByName("MinimapArrow.png");
	minimapTextures.dot = textureManager_->GetHandleByName("MinimapDot.png");
	minimapTextures.diamond = textureManager_->GetHandleByName("MinimapDiamond.png");
	minimap_ = gameObjectManager_->AddObject<MinimapUI>(player_, boss_, pillarManager_.get(), minimapTextures);
	// チュートリアルの封印石もミニマップに出す
	minimap_->SetSealStone(sealStone_);

	// ムービーで出す名前（暗転より下に出すので、閃光より先に作る）
	movieName_ = gameObjectManager_->AddObject<MovieNameUI>(boss_, textureManager_->GetHandleByName("Name_RaiLef_Reveal.png"), textureManager_->GetHandleByName("Name_Sen_Reveal.png"));

	// ボスの死亡演出の閃光（UIより上に出すので最後に作る）
	screenFlash_ = gameObjectManager_->AddObject<ScreenFlashUI>(boss_, whiteGH);

	// 結果の画面（暗転も持っているので、ほぼ一番上に出す）
	ResultUI::Textures resultTextures;
	resultTextures.white = whiteGH;
	resultTextures.gradient = textureManager_->GetHandleByName("ResultGradient.png");
	resultTextures.defeatFill = textureManager_->GetHandleByName("ResultDefeat_Fill.png");
	resultTextures.defeatOutline = textureManager_->GetHandleByName("ResultDefeat_Outline.png");
	resultTextures.defeatGlow = textureManager_->GetHandleByName("ResultDefeat_Glow.png");
	resultTextures.clearFill = textureManager_->GetHandleByName("ResultClear_Fill.png");
	resultTextures.clearOutline = textureManager_->GetHandleByName("ResultClear_Outline.png");
	resultTextures.clearGlow = textureManager_->GetHandleByName("ResultClear_Glow.png");
	resultTextures.optionBar = textureManager_->GetHandleByName("ResultOptionBar.png");
	resultTextures.labelRetry = textureManager_->GetHandleByName("ResultLabel_Retry.png");
	resultTextures.labelTitle = textureManager_->GetHandleByName("ResultLabel_Title.png");
	resultTextures.cursor = textureManager_->GetHandleByName("ResultCursor.png");
	resultTextures.clearLettersFill = textureManager_->GetHandleByName("ResultClearLetters_Fill.png");
	resultTextures.clearLettersOutline = textureManager_->GetHandleByName("ResultClearLetters_Outline.png");
	resultTextures.clearGlowBand = textureManager_->GetHandleByName("ResultClearGlowBand.png");
	result_ = gameObjectManager_->AddObject<ResultUI>(inputCommand_, resultTextures);

	// 結果の流れの調整値
	resultParame_.Register("SlowTime", resultSlowTime_, 0);
	resultParame_.Register("FadeTime", resultFadeTime_, 1);
	resultParame_.Register("HideFrames", resultHideFrames_, 2);
	resultParame_.Apply();

	// ムービーをスキップする長押しの溜まり具合（暗転より上に出す）
	skipGauge_ = gameObjectManager_->AddObject<SkipGaugeUI>(textureManager_->GetHandleByName("PillarRingGauge.png"), textureManager_->GetHandleByName("SkipHoldText.png"));

	// タイトルのカメラとUI（暗転を持っているので一番上に出す）
	titleCamera_ = std::make_unique<TitleCamera>();
	TitleUI::Textures titleTextures;
	titleTextures.white = whiteGH;
	titleTextures.optionBar = textureManager_->GetHandleByName("ResultOptionBar.png");
	titleTextures.cursor = textureManager_->GetHandleByName("ResultCursor.png");
	titleTextures.logo = textureManager_->GetHandleByName("TitleLogo_Temp.png");
	titleTextures.labelStart = textureManager_->GetHandleByName("TitleLabel_Start.png");
	titleTextures.labelQuit = textureManager_->GetHandleByName("TitleLabel_Quit.png");
	titleUI_ = gameObjectManager_->AddObject<TitleUI>(inputCommand_, titleTextures);

	// ムービー中のUIの調整値
	uiFadeParame_.Register("FadeInTime", uiFadeInTime_, 0);
	uiFadeParame_.Register("SkipHoldTime", skipHoldTime_, 1);
	uiFadeParame_.Register("BreakHideOutTime", breakHideOutTime_, 2);
	uiFadeParame_.Register("BreakHideInTime", breakHideInTime_, 3);
	uiFadeParame_.Apply();
	// 最初は登場ムービーなので消しておく
	UiFade::SetAlpha(0.0f);

	// カメラの調整値を登録
	int index = 0;
	debugParame_.Register("Offset", cameraOffset_, index++);
	debugParame_.Register("Pitch", cameraPitch_, index++);
	debugParame_.Register("Yaw", cameraYaw_, index++);
	debugParame_.Register("IsAutoLookAt", isAutoLookAt_, index++);
	debugParame_.Apply();

	// チュートリアルの調整値
	index = 0;
	tutorialParame_.Register("FadeInTime", tutorialFadeInTime_, index++);
	tutorialParame_.Register("SlowTime", tutorialSlowTime_, index++);
	tutorialParame_.Register("SlowScale", tutorialSlowScale_, index++);
	tutorialParame_.Register("FadeOutTime", tutorialFadeOutTime_, index++);
	tutorialParame_.Register("PillarCount", tutorialPillarCount_, index++);
	tutorialParame_.Register("PillarRadius", tutorialPillarRadius_, index++);
	tutorialParame_.Apply();

	// タイトルから始める時は、プレイヤー・ボス・手を止めて隠す
	if (isTitle) {
		EnterTitle();
	} else {
		// リトライの時は、封印石は出さない
		sealStone_->SetVisible(false);
	}
}

void GameScene::Initialize() {

	
}

void GameScene::Update() {
	// Release版は、起動して最初の更新でフルスクリーンにする
	FullScreen::StartIfNeeded();

	// 第2フェーズから始める時は、最初の更新でボスを第2フェーズの演出にする
	if (isStartSecondPhase_) {
		isStartSecondPhase_ = false;
		boss_->StartFromSecondPhase();
	}

	// ボスのデバッグのボタンで頼まれたら、シーンを作り直してやり直す
	int32_t restartPhase = boss_->ConsumeRestartRequest();
	if (restartPhase != 0) {
		startPhase_ = restartPhase;
		nextSceneName_ = "Game";
		isStartTitle_ = false;
		GamePause::SetPause(false);
		isFinished_ = true;
	}

	// デバッグ用の一時停止（Pキー）
	if (inputCommand_->IsCommandActive("DebugPause")) {
		GamePause::Toggle();
	}
#ifdef USE_IMGUI
	ImGui::Begin("GamePause");
	bool isPause = GamePause::IsPaused();
	if (ImGui::Checkbox("Pause", &isPause)) {
		GamePause::SetPause(isPause);
	}
	ImGui::End();
#endif

	// エディタで値が変更されたときだけ反映する
	debugParame_.ApplyIfDirty();
	// 平行光源も、変えたらすぐ反映する
	lightParame_.ApplyIfDirty();
	ApplySceneLight();
	// BGM（場面に合わせて曲を変えて、暗転に合わせて小さくする）
	UpdateBgm();
	GameSound::Update();
	// タイトルの間は、タイトルだけ動かす
	if (flowState_ != FlowState::kBattle) {
		UpdateTitle();
		// エフェクトは進める
		if (!GamePause::IsPaused()) {
			effectsManager_->Update();
		}
		mainCamera_->Update();
		return;
	}

	// 暗転してムービーに切り替えた瞬間に、柱を消して、プレイヤーを最初の位置に戻す
	if (boss_->ConsumeMovieCut()) {
		// 死亡ムービーに切り替えたらBGMは鳴らさない。それ以外は第2フェーズの曲にする
		if (boss_->IsDeathMovie()) {
			isBgmSilent_ = true;
		} else {
			isSecondPhaseBgm_ = true;
		}
		pillarManager_->ClearAll();
		player_->ResetToStart();
		cameraDirector_->ResetForMovie();
		CameraShake::Clear();
	}

	// 追従カメラ更新
	UpdateFollowCamera();
	// 追従カメラに演出を足す
	cameraDirector_->Update(mainCamera_.get());
	// 登場演出のパーティクル
	bossMovieEffect_->Update();
	// 柱を落とす
	pillarManager_->Update();
	// エフェクトを進める（一時停止中と、結果の画面で時間が止まっている間は止める）
	bool isResultStopped = (resultState_ != ResultState::kNone && resultState_ != ResultState::kSlowing);
	if (!GamePause::IsPaused() && !isResultStopped) {
		effectsManager_->Update();
	}

	// 演出中はプレイヤーを動かさない
	// 突進のカメラ演出が戻りきるまでも動かさない
	// 結果の流れに入ったら動かさない
	player_->SetCanControl(!boss_->IsMovie() && !cameraDirector_->IsRushCameraActive() && resultState_ == ResultState::kNone);

	// 負けた時・勝った時の結果の流れ
	UpdateResult();

	// ムービー中はUIを消す
	UpdateUiFade();
	// 長押しでムービーをスキップ
	UpdateSkip();
	// ブレイクの演出中は、ミニマップと操作説明を消す
	UpdateBreakHide();

	// プレイヤーのHPをUIに渡す
	if (player_ && playerHp_) {
		playerHp_->SetCurrentHp(player_->GetHp());
	}

	mainCamera_->Update();
}

void GameScene::Draw() {
	// エフェクト（シーンを移る前に全部描かないようにした後は描かない）
	if (!isHideAll_) {
		effectsManager_->Draw();
	}
}

void GameScene::InputRegisterCommand() {

	// 決定ボタン
	inputCommand_->RegisterCommand("PauseAction", { KeyBinding{ DIK_M, PressType::kTrigger },PadButtonBinding{ XINPUT_GAMEPAD_START, PressType::kTrigger } });
	// デバッグ用の一時停止
	inputCommand_->RegisterCommand("DebugPause", { KeyBinding{ DIK_P, PressType::kTrigger } });
	inputCommand_->RegisterCommand("Decision", { KeyBinding{ DIK_SPACE, PressType::kTrigger },PadButtonBinding{ XINPUT_GAMEPAD_A, PressType::kTrigger } });
	// 入りのムービーを飛ばす
	inputCommand_->RegisterCommand("SkipMovie", { KeyBinding{ DIK_SPACE, PressType::kPush },PadButtonBinding{ XINPUT_GAMEPAD_A, PressType::kPush } });
	inputCommand_->RegisterCommand("SelectUp", { KeyBinding{ DIK_W, PressType::kTrigger },PadStickBinding{ PadSide::kLeft, {0.0f,1.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_UP, PressType::kTrigger } });
	inputCommand_->RegisterCommand("SelectDown", { KeyBinding{ DIK_S, PressType::kTrigger },PadStickBinding{ PadSide::kLeft, {0.0f,-1.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_DOWN, PressType::kTrigger } });

	// 移動の入力コマンドを登録する
	inputCommand_->RegisterCommand("MoveUp", { KeyBinding{ DIK_W },PadStickBinding{ PadSide::kLeft, {0.0f,1.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_UP } });
	inputCommand_->RegisterCommand("MoveDown", { KeyBinding{ DIK_S },PadStickBinding{ PadSide::kLeft, {0.0f,-1.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_DOWN } });
	inputCommand_->RegisterCommand("MoveLeft", { KeyBinding{ DIK_A },PadStickBinding{ PadSide::kLeft, {-1.0f,0.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_LEFT } });
	inputCommand_->RegisterCommand("MoveRight", { KeyBinding{ DIK_D },PadStickBinding{ PadSide::kLeft, {1.0f,0.0f} }, PadButtonBinding{ XINPUT_GAMEPAD_DPAD_RIGHT } });
	// ジャンプコマンドを登録する
	//inputCommand_->RegisterCommand("Jump", { KeyBinding{ DIK_SPACE, PressType::kTrigger },PadButtonBinding{ XINPUT_GAMEPAD_A, PressType::kTrigger } });

	// カメラ操作のコマンドを登録する
	inputCommand_->RegisterCommand("CameraMoveLeft", { KeyBinding{ DIK_LEFT },PadStickBinding{ PadSide::kRight, {-1.0f,0.0f} } });
	inputCommand_->RegisterCommand("CameraMoveRight", { KeyBinding{ DIK_RIGHT },PadStickBinding{ PadSide::kRight, {1.0f,0.0f} } });
	inputCommand_->RegisterCommand("CameraMoveUp", { KeyBinding{ DIK_UP },PadStickBinding{ PadSide::kRight, {0.0f,1.0f} } });
	inputCommand_->RegisterCommand("CameraMoveDown", { KeyBinding{ DIK_DOWN },PadStickBinding{ PadSide::kRight, {0.0f,-1.0f} } });
	// ロックオン
	inputCommand_->RegisterCommand("CameraLockOn", { KeyBinding{ DIK_L, PressType::kTrigger },PadTriggerBinding{ PadSide::kRight, PressType::kTrigger },PadTriggerBinding{ PadSide::kLeft, PressType::kTrigger } });

	// AttackDownコマンド
	inputCommand_->RegisterCommand("AttackDown", { MouseBinding{ 1, PressType::kTrigger }, PadButtonBinding{ XINPUT_GAMEPAD_X, PressType::kTrigger } });
	// RushChargeコマンド
	inputCommand_->RegisterCommand("RushCharge", { MouseBinding{ 1, PressType::kTrigger }, PadButtonBinding{ XINPUT_GAMEPAD_X, PressType::kTrigger } });
	// RushStartコマンド
	inputCommand_->RegisterCommand("RushStart", { MouseBinding{ 1, PressType::kRelease }, PadButtonBinding{ XINPUT_GAMEPAD_X, PressType::kRelease } });


	// 弾を撃つ
	inputCommand_->RegisterCommand("Shoot", { KeyBinding{ DIK_SPACE, PressType::kPush }, PadButtonBinding{ XINPUT_GAMEPAD_RIGHT_SHOULDER, PressType::kPush }, PadTriggerBinding{ PadSide::kRight, PressType::kPush } });
	// 凍った相手に突進（押した瞬間だけ。撃ちながら押し直すと突進）
	inputCommand_->RegisterCommand("Rush", { KeyBinding{ DIK_SPACE, PressType::kTrigger }, PadButtonBinding{ XINPUT_GAMEPAD_RIGHT_SHOULDER, PressType::kTrigger }, PadTriggerBinding{ PadSide::kRight, PressType::kTrigger } });
	// 回避（押した瞬間だけ）
	inputCommand_->RegisterCommand("Dash", { KeyBinding{ DIK_LSHIFT, PressType::kTrigger }, KeyBinding{ DIK_LCONTROL, PressType::kTrigger }, PadButtonBinding{ XINPUT_GAMEPAD_A, PressType::kTrigger } });
}

void GameScene::ApplySceneLight() {
	auto* light = renderQueue_->GetLightManager();

	// 向きは長さ1にする（0なら真下）
	Vector3 direction = lightDirection_;
	float length = std::sqrt(direction.x * direction.x + direction.y * direction.y + direction.z * direction.z);
	if (length > 0.0001f) {
		direction = { direction.x / length, direction.y / length, direction.z / length };
	} else {
		direction = { 0.0f,-1.0f,0.0f };
	}

	light->SetDirectionalDirction(direction);
	light->SetDirectionalIntensity(lightIntensity_);
	light->SetDirectionalColor(lightColor_);
}

void GameScene::UpdateUiFade() {
	uiFadeParame_.ApplyIfDirty();

	// 結果の流れに入ったら、遅くなるのと一緒に薄くする
	if (resultState_ != ResultState::kNone) {
		float rate = (resultSlowTime_ > 0.0f) ? resultTimer_ / resultSlowTime_ : 1.0f;
		if (resultState_ != ResultState::kSlowing) { rate = 1.0f; }
		UiFade::SetAlpha((std::min)(UiFade::GetAlpha(), 1.0f - (std::min)(rate, 1.0f)));
		return;
	}

	// とどめのスローの間は、暗転と一緒に薄くする
	if (boss_->IsMovieSlow()) {
		UiFade::SetAlpha((std::min)(UiFade::GetAlpha(), 1.0f - boss_->GetScreenFadeRate()));
		return;
	}

	// ムービーが始まったらすぐ消す
	if (boss_->IsMovie()) {
		UiFade::SetAlpha(0.0f);
		return;
	}

	// 終わったらだんだん出す（スローでも同じ速さで出るように実時間）
	float alpha = UiFade::GetAlpha();
	float add = (uiFadeInTime_ > 0.0f) ? FpsCounter::GetDeltaTime() / uiFadeInTime_ : 1.0f;
	UiFade::SetAlpha((std::min)(alpha + add, 1.0f));
}

void GameScene::UpdateResult() {
	resultParame_.ApplyIfDirty();
	float deltaTime = FpsCounter::GetDeltaTime();

	switch (resultState_) {
	case ResultState::kNone:
		// 残機が0になったら負け
		if (player_->IsDead() || player_->GetHp() <= 0) {
			StartResult(ResultUI::Type::kDefeat);
		} else if (boss_->IsDeathBlast() || boss_->IsDeathMovieFinished()) {
			// ボスの大爆発（スキップした時は演出が終わった時）から勝ち
			boss_->SetDeathMovieHold(true);
			StartResult(ResultUI::Type::kClear);
		}
		break;

	case ResultState::kSlowing:
	{
		// だんだん遅くして、ぼかしを強めていく（一時停止中は止める）
		if (!GamePause::IsPaused()) {
			resultTimer_ += deltaTime;
		}
		float rate = (resultSlowTime_ > 0.0f) ? (std::min)(resultTimer_ / resultSlowTime_, 1.0f) : 1.0f;
		// 最初はゆっくり、最後にぐっと止まる
		float timeScale = 1.0f - rate * rate;
		FpsCounter::SetTimeScale(timeScale);
		cameraDirector_->SetResultBlurRate(rate);

		// 時間が止まったら、結果の画面を出す
		if (rate >= 1.0f) {
			FpsCounter::SetTimeScale(0.0f);
			result_->Show(resultType_);
			resultState_ = ResultState::kShowing;
			resultTimer_ = 0.0f;
		}
		break;
	}

	case ResultState::kShowing:
	{
		// ほかの処理が時間の速さを変えても、止めたままにする
		FpsCounter::SetTimeScale(0.0f);
		cameraDirector_->SetResultBlurRate(1.0f);

		// 選んだら暗転していく
		ResultUI::Choice choice = result_->ConsumeChoice();
		if (choice != ResultUI::Choice::kNone) {
			// タイトルへの時も、Gameを作り直してタイトルから始める
			nextSceneName_ = "Game";
			isStartTitle_ = (choice == ResultUI::Choice::kTitle);
			resultState_ = ResultState::kFadeOut;
			resultTimer_ = 0.0f;
		}
		break;
	}

	case ResultState::kFadeOut:
	{
		FpsCounter::SetTimeScale(0.0f);
		resultTimer_ += deltaTime;
		float rate = (resultFadeTime_ > 0.0f) ? (std::min)(resultTimer_ / resultFadeTime_, 1.0f) : 1.0f;
		result_->SetBlackAlpha(rate);

		// 真っ暗になったら、全部描かないようにする
		if (rate >= 1.0f) {
			HideAll();
			resultState_ = ResultState::kHide;
			hideFrameCount_ = 0;
		}
		break;
	}

	case ResultState::kHide:
		// 真っ暗のまま数フレーム待ってから、シーンを移る（GPUが使い終わるのを待つ）
		result_->SetBlackAlpha(1.0f);
		hideFrameCount_++;
		if (hideFrameCount_ >= resultHideFrames_ && !isFinished_) {
			FpsCounter::SetTimeScale(1.0f);
			GamePause::SetPause(false);
			isFinished_ = true;
		}
		break;

	default:
		break;
	}
}

void GameScene::StartResult(ResultUI::Type type) {
	resultType_ = type;
	resultState_ = ResultState::kSlowing;
	resultTimer_ = 0.0f;
}

void GameScene::HideAll() {
	isHideAll_ = true;

	// 弾・爆発・地雷・衝撃波は自分で消える
	MovieCleanup::Request();
	// エフェクトを止める
	GameEffect::StopAll();
	if (shockWaveFire_) {
		shockWaveFire_->SetEmitting(false);
		shockWaveFire_->SetActive(false);
	}

	// プレイヤー・ボス・手・柱を描かない（動かさない）
	player_->SetActive(false);
	boss_->SetActive(false);
	HandController* hands = boss_->GetHandController();
	if (hands) {
		static_cast<IGameObject*>(hands->GetHand(HandSide::kLeft))->SetActive(false);
		static_cast<IGameObject*>(hands->GetHand(HandSide::kRight))->SetActive(false);
	}
	for (IcePillar* pillar : pillarManager_->GetPillars()) {
		static_cast<IGameObject*>(pillar)->SetActive(false);
	}
	// 氷の床も描かない
	iceFloor_->SetActive(false);
}

void GameScene::UpdateSkip() {
	// スキップできない時は溜まりを戻す（押しっぱなしで入ってきた時は、一度離すまで数えない）
	// 結果の流れに入ったらスキップしない
	if (!boss_->CanSkipMovie() || resultState_ != ResultState::kNone) {
		skipHoldTimer_ = 0.0f;
		isSkipReady_ = false;
		skipGauge_->SetRate(0.0f);
		// ムービーが終わったら文字も消す（次のムービーでは、また押されるまで出さない）
		skipGauge_->SetTextVisible(false);
		return;
	}

	// どのボタンでも、長押しすればスキップ
	bool isHold = IsAnyButtonHeld();

	// 何か押されたら「ボタン長押しでスキップ」を出す（ムービーが終わるまで出しておく）
	if (isHold) {
		skipGauge_->SetTextVisible(true);
	}
	if (!isHold) {
		// 離したら溜まりを戻す
		isSkipReady_ = true;
		skipHoldTimer_ = 0.0f;
	} else if (isSkipReady_) {
		// 押している間だけ溜める（スローでも同じ速さになるように実時間）
		skipHoldTimer_ += FpsCounter::GetDeltaTime();
		if (skipHoldTimer_ >= skipHoldTime_) {
			boss_->SkipMovie();
			skipHoldTimer_ = 0.0f;
			isSkipReady_ = false;
		}
	}

	float rate = (skipHoldTime_ > 0.0f) ? skipHoldTimer_ / skipHoldTime_ : 0.0f;
	skipGauge_->SetRate(rate);
}

void GameScene::UpdateBreakHide() {
	// 砕いた時のカメラの間と、BREAK!が消えきるまでは消しておく
	bool isHide = player_->IsBreakFocus() || breakOverlay_->IsPlaying();
	float deltaTime = FpsCounter::GetDeltaTime();
	if (isHide) {
		float sub = (breakHideOutTime_ > 0.0f) ? deltaTime / breakHideOutTime_ : 1.0f;
		breakHideAlpha_ = (std::max)(breakHideAlpha_ - sub, 0.0f);
	} else {
		float add = (breakHideInTime_ > 0.0f) ? deltaTime / breakHideInTime_ : 1.0f;
		breakHideAlpha_ = (std::min)(breakHideAlpha_ + add, 1.0f);
	}
	minimap_->SetExtraAlpha(breakHideAlpha_);
	controlsHud_->SetExtraAlpha(breakHideAlpha_);
	playerHp_->SetExtraAlpha(breakHideAlpha_);
}

bool GameScene::IsAnyButtonHeld() const {
	// キーボード
	for (int key = 0; key < 256; key++) {
		if (input_->PushKey(static_cast<BYTE>(key))) { return true; }
	}
	// パッドのボタン（十字キー・スタート・スティック押し込み・LB・RB・A・B・X・Yなど）
	for (int bit = 0; bit < 16; bit++) {
		if (input_->PushPad(static_cast<WORD>(1 << bit))) { return true; }
	}
	// パッドのトリガー
	if (input_->GetPushPadLeftTrigger() || input_->GetPushPadRightTrigger()) { return true; }
	return false;
}

void GameScene::UpdateFollowCamera() {
	if (!player_) return;

	// オフセットからプレイヤーを向く角度を計算する
	if (isAutoLookAt_) {
		float horizontal = std::sqrt(cameraOffset_.x * cameraOffset_.x + cameraOffset_.z * cameraOffset_.z);
		cameraPitch_ = std::atan2(cameraOffset_.y, horizontal);
		cameraYaw_ = std::atan2(-cameraOffset_.x, -cameraOffset_.z);
	}

	// プレイヤーの位置とオフセットを足したものをカメラ位置とする
	mainCamera_->transform_.translate = player_->GetPos() + cameraOffset_;
	
	// 見下ろす
	mainCamera_->transform_.rotate.x = cameraPitch_;
	mainCamera_->transform_.rotate.y = cameraYaw_;
}

void GameScene::EnterTitle() {
	flowState_ = FlowState::kTitle;

	// プレイヤー・ボス・手は、スタートするまで動かさない・描かない
	SetBattleObjectsActive(false);

	// HUDは消しておく
	UiFade::SetAlpha(0.0f);

	// 封印石の周りに柱を立てておく（タイトルから見えている）
	sealStone_->SetVisible(true);
	PlaceTutorialPillars();

	// タイトルを出す
	titleUI_->Show();
}

void GameScene::UpdateTitle() {
	// タイトルの間はHUDを消しておく
	UiFade::SetAlpha(0.0f);

	// 結果の画面のぼかしが残らないように切る（ぼかしの処理はシーンをまたいで残るため）
	cameraDirector_->SetResultBlurRate(0.0f);
	cameraDirector_->UpdateBlurOnly();

	switch (flowState_) {
	case FlowState::kTitle:
	{
		// 上から回って見下ろす
		titleCamera_->Update(mainCamera_.get());

		TitleUI::Choice choice = titleUI_->ConsumeChoice();
		if (choice == TitleUI::Choice::kStart) {
			// 真っ暗になったので、チュートリアルを始める
			StartTutorial();
			flowState_ = FlowState::kTutorial;
		} else if (choice == TitleUI::Choice::kQuit) {
			// アプリを閉じる
			PostQuitMessage(0);
		}
		break;
	}

	case FlowState::kTutorial:
		UpdateTutorial();
		break;

	case FlowState::kStartBattle:
		// ボスの暗転に切り替わったので、タイトルとチュートリアルの暗転を外す
		titleUI_->Hide();
		result_->SetBlackAlpha(0.0f);
		UpdateFollowCamera();
		cameraDirector_->Update(mainCamera_.get());
		flowState_ = FlowState::kBattle;
		break;

	default:
		break;
	}
}

void GameScene::StartBattle() {
	// 隠していた物を戻す
	SetBattleObjectsActive(true);

	// プレイヤーとカメラを最初の状態にする
	player_->ResetToStart();
	cameraDirector_->ResetForMovie();
	UpdateFollowCamera();

	// 真っ暗から登場ムービーを始める
	boss_->RestartAppearance();
}

void GameScene::SetBattleObjectsActive(bool isActive) {
	player_->SetActive(isActive);
	boss_->SetActive(isActive);
	HandController* hands = boss_->GetHandController();
	if (hands) {
		static_cast<IGameObject*>(hands->GetHand(HandSide::kLeft))->SetActive(isActive);
		static_cast<IGameObject*>(hands->GetHand(HandSide::kRight))->SetActive(isActive);
		// 止めている間は、弾を受ける当たり判定も切る
		hands->GetHand(HandSide::kLeft)->SetBodyColliderActive(isActive);
		hands->GetHand(HandSide::kRight)->SetBodyColliderActive(isActive);
	}
}

void GameScene::UpdateBgm() {
	std::string bgm = "";
	float fade = 0.0f;

	if (flowState_ == FlowState::kTitle) {
		// タイトル。スタートを選んだら暗転と一緒に小さくする
		bgm = "titleBGM";
		fade = titleUI_->GetBlackAlpha();
	} else if (flowState_ == FlowState::kTutorial) {
		// チュートリアルの間は、BGMを鳴らさない
		bgm = "";
	} else if (resultState_ == ResultState::kShowing || resultState_ == ResultState::kFadeOut || resultState_ == ResultState::kHide) {
		// 結果の画面。選んだら暗転と一緒に小さくする
		bgm = (resultType_ == ResultUI::Type::kClear) ? "clearBGM" : "defeatBGM";
		if (resultState_ == ResultState::kFadeOut) {
			fade = (resultFadeTime_ > 0.0f) ? (std::min)(resultTimer_ / resultFadeTime_, 1.0f) : 1.0f;
		} else if (resultState_ == ResultState::kHide) {
			fade = 1.0f;
		}
	} else if (isBgmSilent_) {
		// 死亡ムービーに切り替えた後は、爆発の音だけにする
		bgm = "";
	} else {
		// 戦闘中。ボスの暗転と一緒に小さくする
		bgm = isSecondPhaseBgm_ ? "secondPhaseBGM" : "firstPhaseBGM";
		fade = boss_->GetScreenFadeRate();
		// 負けた時のスローの間も、だんだん小さくする
		if (resultState_ == ResultState::kSlowing) {
			float rate = (resultSlowTime_ > 0.0f) ? (std::min)(resultTimer_ / resultSlowTime_, 1.0f) : 1.0f;
			fade = (std::max)(fade, rate);
		}
	}

	GameSound::PlayBGM(bgm);
	GameSound::SetBGMFade(fade);
}

void GameScene::PlaceTutorialPillars() {
	// 封印石を中心に、等間隔で立てる
	Vector3 center = sealStone_->GetRushPosition();
	for (int32_t i = 0; i < tutorialPillarCount_; i++) {
		float angle = 6.2831853f * static_cast<float>(i) / static_cast<float>((std::max)(tutorialPillarCount_, 1)) + 1.5707963f;
		Vector3 pos = { center.x + std::cos(angle) * tutorialPillarRadius_, 0.0f, center.z + std::sin(angle) * tutorialPillarRadius_ };
		pillarManager_->PlaceStanding(pos);
	}
}

void GameScene::StartTutorial() {
	// プレイヤーだけ出す（ボスと手は、封印石を砕くまで隠したまま）
	player_->SetActive(true);
	player_->ResetToStart();
	player_->SetExtraRushTarget(sealStone_);
	UpdateFollowCamera();

	// ボスの体力は、本番まで出さない
	bossHud_->SetActive(false);

	// タイトルの暗転から、結果画面の暗転に持ち替えて明るくしていく
	titleUI_->Hide();
	result_->SetBlackAlpha(1.0f);
	tutorialStep_ = TutorialStep::kFadeIn;
	tutorialTimer_ = 0.0f;
}

void GameScene::UpdateTutorial() {
	tutorialParame_.ApplyIfDirty();

	// スローでも同じ速さで進むように実時間で数える
	tutorialTimer_ += FpsCounter::GetDeltaTime();

	// カメラはプレイヤーに付いていく
	UpdateFollowCamera();

	switch (tutorialStep_) {
	case TutorialStep::kFadeIn:
	{
		// 暗転から明るくして、HUDも一緒に出す
		float rate = (tutorialFadeInTime_ > 0.0f) ? (std::min)(tutorialTimer_ / tutorialFadeInTime_, 1.0f) : 1.0f;
		result_->SetBlackAlpha(1.0f - rate);
		UiFade::SetAlpha(rate);
		player_->SetCanControl(true);
		if (rate >= 1.0f) {
			tutorialStep_ = TutorialStep::kPlay;
			tutorialTimer_ = 0.0f;
		}
		break;
	}

	case TutorialStep::kPlay:
		UiFade::SetAlpha(1.0f);
		player_->SetCanControl(true);

		// 封印石を砕いたらスローにする
		if (sealStone_->IsBroken()) {
			tutorialStep_ = TutorialStep::kSlow;
			tutorialTimer_ = 0.0f;
		}
		break;

	case TutorialStep::kSlow:
		// ほかの処理が時間の速さを戻しても、スローのままにする
		UiFade::SetAlpha(1.0f);
		FpsCounter::SetTimeScale(tutorialSlowScale_);
		if (tutorialTimer_ >= tutorialSlowTime_) {
			tutorialStep_ = TutorialStep::kFadeOut;
			tutorialTimer_ = 0.0f;
		}
		break;

	case TutorialStep::kFadeOut:
	{
		// スローのまま暗転する
		FpsCounter::SetTimeScale(tutorialSlowScale_);
		float rate = (tutorialFadeOutTime_ > 0.0f) ? (std::min)(tutorialTimer_ / tutorialFadeOutTime_, 1.0f) : 1.0f;
		result_->SetBlackAlpha(rate);
		UiFade::SetAlpha(1.0f - rate);

		// 真っ暗になったら、片付けて本番を始める
		if (rate >= 1.0f) {
			FpsCounter::SetTimeScale(1.0f);
			MovieCleanup::Request();
			pillarManager_->ClearAll();
			sealStone_->SetVisible(false);
			player_->SetExtraRushTarget(nullptr);
			bossHud_->SetActive(true);
			StartBattle();
			flowState_ = FlowState::kStartBattle;
		}
		break;
	}

	default:
		break;
	}
}
