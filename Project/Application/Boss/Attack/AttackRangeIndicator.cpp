#include "pch.h"
#include "AttackRangeIndicator.h"
#include "Application/Boss/BossUtility.h"

using namespace GameEngine;

AttackRangeIndicator::AttackRangeIndicator(GameEngine::Model* circleModel, GameEngine::Model* rectModel) :
	circleArea_(circleModel), circleFill_(circleModel), rectArea_(rectModel), rectFill_(rectModel) {
}

void AttackRangeIndicator::SetCircle(const Vector3& center, float radius) {
	shape_ = Shape::kCircle;
	center_ = center;
	radius_ = radius;
}

void AttackRangeIndicator::SetRect(const Vector3& start, const Vector3& direction, float length, float width) {
	shape_ = Shape::kRect;
	start_ = start;
	direction_ = direction;
	length_ = length;
	width_ = width;
}

void AttackRangeIndicator::Update() {
	if (!isVisible_) { return; }

	if (shape_ == Shape::kCircle) {
		UpdateCircle();
	} else {
		UpdateRect();
	}
}

void AttackRangeIndicator::Draw(GameEngine::RenderQueue* renderQueue) {
	if (!isVisible_) { return; }

	if (shape_ == Shape::kCircle) {
		circleArea_.DrawRaytracing(renderQueue);
		// まだ溜まってなければ中身は出さない
		if (progress_ > 0.0f) { circleFill_.DrawRaytracing(renderQueue); }
	} else {
		rectArea_.DrawRaytracing(renderQueue);
		if (progress_ > 0.0f) { rectFill_.DrawRaytracing(renderQueue); }
	}
}

void AttackRangeIndicator::UpdateCircle() {
	float t = BossUtility::Clamp01(progress_);
	float scale = radius_ / circleModelRadius_;
	float thickness = thickness_ / circleModelRadius_;

	// 範囲
	circleArea_.worldTransform_.transform_.scale = { scale, thickness, scale };
	circleArea_.worldTransform_.transform_.translate = { center_.x, groundHeight_ + height_, center_.z };
	circleArea_.materialData_->color = areaColor_;
	circleArea_.Update();

	// 中心から溜まっていく（範囲より少し上に置いて重ならないように）
	circleFill_.worldTransform_.transform_.scale = { scale * t, thickness, scale * t };
	circleFill_.worldTransform_.transform_.translate = { center_.x, groundHeight_ + height_ + thickness_ * 2.0f, center_.z };
	circleFill_.materialData_->color = fillColor_;
	circleFill_.Update();
}

void AttackRangeIndicator::UpdateRect() {
	float t = BossUtility::Clamp01(progress_);
	float rotateY = BossUtility::DirectionToRotateY(direction_);
	float halfWidth = width_ * 0.5f / rectModelHalfSize_;
	float thickness = thickness_ / rectModelHalfSize_;

	// 範囲（始点から長さの半分だけ進んだ所が中心）
	Vector3 center = start_ + direction_ * (length_ * 0.5f);
	rectArea_.worldTransform_.transform_.scale = { halfWidth, thickness, length_ * 0.5f / rectModelHalfSize_ };
	rectArea_.worldTransform_.transform_.rotate = { 0.0f, rotateY, 0.0f };
	rectArea_.worldTransform_.transform_.translate = { center.x, groundHeight_ + height_, center.z };
	rectArea_.materialData_->color = areaColor_;
	rectArea_.Update();

	// 始点から伸びていく
	float fillLength = length_ * t;
	Vector3 fillCenter = start_ + direction_ * (fillLength * 0.5f);
	rectFill_.worldTransform_.transform_.scale = { halfWidth, thickness, fillLength * 0.5f / rectModelHalfSize_ };
	rectFill_.worldTransform_.transform_.rotate = { 0.0f, rotateY, 0.0f };
	rectFill_.worldTransform_.transform_.translate = { fillCenter.x, groundHeight_ + height_ + thickness_ * 2.0f, fillCenter.z };
	rectFill_.materialData_->color = fillColor_;
	rectFill_.Update();
}
