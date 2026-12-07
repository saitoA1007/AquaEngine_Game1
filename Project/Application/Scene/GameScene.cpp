#include "pch.h"
#include "GameScene.h"
#include "ImguiManager.h"
using namespace GameEngine;

#include "PostProcess/PostEffectData.h"
#include "Application/Common/GamePause.h"
#include "Application/Effect/GameEffect.h"
#include "Application/Camera/CameraShake.h"
#include "Application/Common/UiFade.h"
#include "ParticleBehavior.h"

#include <cmath>
#include <algorithm>

GameScene::~GameScene() {
	// 出ているエフェクトを全部消す（エフェクトの管理はシーンをまたいで残るため）
	GameEffect::StopAll();
	// カメラの揺れも止める
	CameraShake::Clear();
	// UIは見える状態に戻す（シーンをまたいで残るため）
	UiFade::SetAlpha(1.0f);
}

GameScene::GameScene() {
	// 入力コマンド設定s
	InputRegisterCommand();

	// エフェクトをどこからでも出せるようにする
	GameEffect::SetManager(effectsManager_);

	// やり直しで第2フェーズからと頼まれていたら、最初の更新で始める（次からはまた第1フェーズから）
	isStartSecondPhase_ = (startPhase_ == 2);
	startPhase_ = 1;

	// 背景を設定
	uint32_t skyboxGH = textureManager_->GetHandleByName("night_sky_1k.dds");
	renderQueue_->SetSkyboxTexture(skyboxGH);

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
	auto* bulletModel = modelManager_->GetNameByModel("sphere.obj");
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
	bossModels.bullet = modelManager_->GetNameByModel("sphere.obj");
	bossModels.sphere = modelManager_->GetNameByModel("sphere.obj");
	bossModels.mine = modelManager_->GetNameByModel("cube.obj");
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

	// ムービーで出す名前（暗転より下に出すので、閃光より先に作る）
	movieName_ = gameObjectManager_->AddObject<MovieNameUI>(boss_, textureManager_->GetHandleByName("Name_RaiLef_Reveal.png"), textureManager_->GetHandleByName("Name_Sen_Reveal.png"));

	// ボスの死亡演出の閃光（UIより上に出すので最後に作る）
	screenFlash_ = gameObjectManager_->AddObject<ScreenFlashUI>(boss_, whiteGH);

	// ムービーをスキップする長押しの溜まり具合（暗転より上に出す）
	skipGauge_ = gameObjectManager_->AddObject<SkipGaugeUI>(textureManager_->GetHandleByName("PillarRingGauge.png"));

	// ムービー中のUIの調整値
	uiFadeParame_.Register("FadeInTime", uiFadeInTime_, 0);
	uiFadeParame_.Register("SkipHoldTime", skipHoldTime_, 1);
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
}

void GameScene::Initialize() {

	
}

void GameScene::Update() {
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
	// 暗転してムービーに切り替えた瞬間に、柱を消して、プレイヤーを最初の位置に戻す
	if (boss_->ConsumeMovieCut()) {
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
	// エフェクトを進める（一時停止中は止める）
	if (!GamePause::IsPaused()) {
		effectsManager_->Update();
	}

	// 演出中はプレイヤーを動かさない
	// 突進のカメラ演出が戻りきるまでも動かさない
	player_->SetCanControl(!boss_->IsMovie() && !cameraDirector_->IsRushCameraActive());

	// ムービー中はUIを消す
	UpdateUiFade();
	// 長押しでムービーをスキップ
	UpdateSkip();

	// プレイヤーのHPをUIに渡す
	if (player_ && playerHp_) {
		playerHp_->SetCurrentHp(player_->GetHp());
	}

	mainCamera_->Update();
}

void GameScene::Draw() {
	// エフェクト
	effectsManager_->Draw();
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

void GameScene::UpdateSkip() {
	// スキップできない時は溜まりを戻す（押しっぱなしで入ってきた時は、一度離すまで数えない）
	if (!boss_->CanSkipMovie()) {
		skipHoldTimer_ = 0.0f;
		isSkipReady_ = false;
		skipGauge_->SetRate(0.0f);
		return;
	}

	// どのボタンでも、長押しすればスキップ
	bool isHold = IsAnyButtonHeld();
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

bool GameScene::IsAnyButtonHeld() const {
	// キーボード
	for (int key = 0; key < 256; key++) {
		if (input_->PushKey(static_cast<BYTE>(key))) { return true; }
	}
	// マウス
	for (int button = 0; button < 8; button++) {
		if (input_->PushMouse(button)) { return true; }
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