#pragma once
#include <Engine.h>
#include "ModelComponent.h"

/// <summary>
/// 攻撃範囲の表示（地面に薄い円か矩形を出して、予兆の進み具合で中身が溜まっていく）
/// </summary>
class AttackRangeIndicator {
public:
	AttackRangeIndicator(GameEngine::Model* circleModel, GameEngine::Model* rectModel);
	~AttackRangeIndicator() = default;

	/// <summary>
	/// 円の範囲を設定
	/// </summary>
	void SetCircle(const Vector3& center, float radius);

	/// <summary>
	/// 矩形の範囲を設定（startからdirectionの方向にlengthだけ伸びる）
	/// </summary>
	void SetRect(const Vector3& start, const Vector3& direction, float length, float width);

	/// <summary>
	/// 予兆の進み具合(0~1)
	/// </summary>
	void SetProgress(float progress) { progress_ = progress; }

	// 表示する
	void Show() { isVisible_ = true; }
	// 隠す
	void Hide() { isVisible_ = false; }
	// 表示中か
	bool IsVisible() const { return isVisible_; }

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update();

	/// <summary>
	/// 描画処理
	/// </summary>
	void Draw(GameEngine::RenderQueue* renderQueue);

public:
	// 範囲の色
	Vector4 areaColor_ = { 1.0f,0.24f,0.94f,0.35f };
	// 溜まっていく部分の色
	Vector4 fillColor_ = { 1.0f,0.55f,0.97f,0.7f };
	// 地面の高さ
	float groundHeight_ = 0.0f;
	// 地面から浮かせる量（地面とのちらつき防止）
	float height_ = 0.02f;
	// 厚み
	float thickness_ = 0.01f;
	// 円モデルの半径（使うモデルに合わせる）
	float circleModelRadius_ = 1.0f;
	// 矩形モデルの半分の大きさ（使うモデルに合わせる）
	float rectModelHalfSize_ = 1.0f;

private:
	// 形
	enum class Shape {
		kCircle,
		kRect,
	};

	// 今の形
	Shape shape_ = Shape::kCircle;
	// 表示するか
	bool isVisible_ = false;
	// 予兆の進み具合
	float progress_ = 0.0f;

	// -- 円 --
	Vector3 center_ = { 0.0f,0.0f,0.0f };
	float radius_ = 1.0f;

	// -- 矩形 --
	Vector3 start_ = { 0.0f,0.0f,0.0f };
	Vector3 direction_ = { 0.0f,0.0f,1.0f };
	float length_ = 1.0f;
	float width_ = 1.0f;

	// モデル（範囲と溜まる部分）
	GameEngine::ModelComponent circleArea_;
	GameEngine::ModelComponent circleFill_;
	GameEngine::ModelComponent rectArea_;
	GameEngine::ModelComponent rectFill_;

private:

	// 円の見た目を更新
	void UpdateCircle();
	// 矩形の見た目を更新
	void UpdateRect();
};
