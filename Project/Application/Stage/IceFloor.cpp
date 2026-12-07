#include "pch.h"
#include "IceFloor.h"

using namespace GameEngine;

IceFloor::IceFloor(GameEngine::Model* model) : modelComponent_(model) {

	// 位置・回転・大きさ
	modelComponent_.worldTransform_.Initialize({ {1.0f,1.0f,1.0f},{0.0f,0.0f,0.0f},{0.0f,height_,0.0f} });

	// 床用の最初の値（つるつるで、映り込みが出やすいように）
	iceMaterial_.materialData_->color = { 0.8f,0.93f,1.0f,1.0f };
	iceMaterial_.materialData_->roughness = 0.15f;
	iceMaterial_.materialData_->dissolveThreshold = 0.0f;

	std::string subGroup = "";
	int index = 0;

	// パラメータ機能
	debugParame_ = std::make_unique<DebugParameter>("IceFloor");
	debugParame_->Register("Height", height_, index++, subGroup);
	debugParame_->Register("IceColor", iceMaterial_.materialData_->color, index++, subGroup);
	debugParame_->Register("IceRoughness", iceMaterial_.materialData_->roughness, index++, subGroup);
	debugParame_->Register("IceIor", iceMaterial_.materialData_->ior, index++, subGroup);

	// 表面の欠け
	subGroup = "Surface";
	index = 0;
	debugParame_->Register("IceChipScale", iceMaterial_.materialData_->chipScale, index++, subGroup);
	debugParame_->Register("IceChipStrength", iceMaterial_.materialData_->chipStrength, index++, subGroup);
	debugParame_->Register("IceEdgeWidth", iceMaterial_.materialData_->edgeWidth, index++, subGroup);
	debugParame_->Register("IceEdgeStrength", iceMaterial_.materialData_->edgeStrength, index++, subGroup);
	debugParame_->Register("IceMicroScale", iceMaterial_.materialData_->microScale, index++, subGroup);
	debugParame_->Register("IceMicroStrength", iceMaterial_.materialData_->microStrength, index++, subGroup);
	debugParame_->Register("IceDissolveThreshold", iceMaterial_.materialData_->dissolveThreshold, index++, subGroup);

	// 中の気泡
	subGroup = "Bubble";
	index = 0;
	debugParame_->Register("bubbleScale", iceMaterial_.materialData_->bubbleScale, index++, subGroup);
	debugParame_->Register("bubbleMaxDepth", iceMaterial_.materialData_->bubbleMaxDepth, index++, subGroup);
	debugParame_->Register("bubbleDensity", iceMaterial_.materialData_->bubbleDensity, index++, subGroup);
	debugParame_->Register("bubbleJitter", iceMaterial_.materialData_->bubbleJitter, index++, subGroup);
	debugParame_->Register("bubbleHighlight", iceMaterial_.materialData_->bubbleHighlight, index++, subGroup);
	debugParame_->Apply();

	// 氷のマテリアルでレイトレ描画する
	modelComponent_.SetBufferMaterial(0, iceMaterial_.GetMaterialSrvIndex());
	modelComponent_.SetHitGroup(1);
	modelComponent_.SetInstanceMask(static_cast<uint32_t>(RayInstanceMask::kRayMaskIce));
}

void IceFloor::Initialize() {

}

void IceFloor::Update() {
	debugParame_->ApplyIfDirty();

	// 高さを合わせる
	modelComponent_.worldTransform_.transform_.translate.y = height_;

	// 更新処理
	modelComponent_.Update();
}

void IceFloor::DebugUpdate() {
	Update();
}

void IceFloor::Draw() {
	modelComponent_.DrawRaytracing(renderQueue_);
}
