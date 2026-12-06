#include "pch.h"
#include "CameraShake.h"
#include <random>

float CameraShake::strength_ = 0.0f;
float CameraShake::time_ = 0.0f;
float CameraShake::timer_ = 0.0f;

void CameraShake::Add(float strength, float time) {
	if (time <= 0.0f || strength <= 0.0f) { return; }

	// 今の揺れの強さ（だんだん弱くなっている分を含める）
	float currentStrength = (time_ > 0.0f) ? strength_ * (timer_ / time_) : 0.0f;

	// 新しい揺れの方が強ければ、そっちにする
	if (strength >= currentStrength) {
		strength_ = strength;
		time_ = time;
		timer_ = time;
	}
}

Vector3 CameraShake::Update(float deltaTime) {
	if (timer_ <= 0.0f) { return { 0.0f,0.0f,0.0f }; }

	timer_ -= deltaTime;
	if (timer_ <= 0.0f) {
		timer_ = 0.0f;
		return { 0.0f,0.0f,0.0f };
	}

	// 残りの時間に合わせてだんだん弱くする
	float amount = strength_ * (timer_ / time_);

	// ランダムな方向にずらす
	static std::mt19937 randomEngine{ std::random_device{}() };
	std::uniform_real_distribution<float> dist(-1.0f, 1.0f);
	return { dist(randomEngine) * amount, dist(randomEngine) * amount, dist(randomEngine) * amount };
}

void CameraShake::Clear() {
	strength_ = 0.0f;
	time_ = 0.0f;
	timer_ = 0.0f;
}
