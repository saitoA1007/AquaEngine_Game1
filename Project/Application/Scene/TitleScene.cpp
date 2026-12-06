#include "pch.h"
#include "TitleScene.h"
#include "FPSCounter.h"

#include <cmath>

using namespace GameEngine;

TitleScene::~TitleScene() {}

TitleScene::TitleScene() {
	// 決定ボタン（Space / ゲームパッドのA）
	inputCommand_->RegisterCommand("Decision", { KeyBinding{ DIK_SPACE, PressType::kTrigger },PadButtonBinding{ XINPUT_GAMEPAD_A, PressType::kTrigger } });

	// 調整用の値
	int index = 0;
	debugParame_.Register("TitlePos", titlePos_, index++);
	debugParame_.Register("TitleSize", titleSize_, index++);
	debugParame_.Register("GuidePos", guidePos_, index++);
	debugParame_.Register("GuideSize", guideSize_, index++);
	debugParame_.Register("BlinkSpeed", blinkSpeed_, index++);
	debugParame_.Apply();

	// メインカメラ（描画にカメラが要るので置いておく）
	mainCamera_ = std::make_unique<Camera>();
	mainCamera_->Initialize({ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,0.0f,-10.0f} }, 1280, 720);
	mainCamera_->Update();
	renderQueue_->SetCamera(mainCamera_.get());

	// 背景はゲームと同じ夜空
	uint32_t skyboxGH = textureManager_->GetHandleByName("night_sky_1k.dds");
	renderQueue_->SetSkyboxTexture(skyboxGH);

	// 文字（真ん中を基準にする）
	const Font* font = fontManager_->GetFont("源直ゴシック EMG 2 - Medium");
	titleText_ = std::make_unique<Text>(font, "タイトル（仮）");
	titleText_->anchorPoint_ = { 0.5f,0.5f };
	guideText_ = std::make_unique<Text>(font, "Spaceでスタート");
	guideText_->anchorPoint_ = { 0.5f,0.5f };
}

void TitleScene::Initialize() {

}

void TitleScene::Update() {
	debugParame_.ApplyIfDirty();

	// 決定ボタンでGameシーンへ（1回だけ）
	if (!isFinished_ && inputCommand_->IsCommandActive("Decision")) {
		isFinished_ = true;
	}

	// 文字の位置と大きさ
	titleText_->position_ = titlePos_;
	titleText_->scale_ = { titleSize_, titleSize_ };
	titleText_->Update();

	// 案内の文字はゆっくり点滅させる
	blinkTimer_ += FpsCounter::GetDeltaTime();
	float alpha = 0.5f + 0.5f * std::sin(blinkTimer_ * blinkSpeed_ * 3.14159265f);
	guideText_->position_ = guidePos_;
	guideText_->scale_ = { guideSize_, guideSize_ };
	guideText_->color_ = { 1.0f,1.0f,1.0f,alpha };
	guideText_->Update();

	mainCamera_->Update();
}

void TitleScene::DebugUpdate() {

}

void TitleScene::Draw() {
	renderQueue_->SubmitText(titleText_.get());
	renderQueue_->SubmitText(guideText_.get());
}
