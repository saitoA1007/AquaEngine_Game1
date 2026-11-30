#pragma once
#include <Engine.h>
#include <cmath>
#include <algorithm>

// ボス周りで使う計算のまとめ
namespace BossUtility {

	// 円周率
	inline float Pi() { return 3.14159265f; }

	// 0~1に収める
	inline float Clamp01(float t) { return (std::clamp)(t, 0.0f, 1.0f); }

	// 線形補間
	inline float Lerp(float a, float b, float t) { return a + (b - a) * t; }
	inline Vector3 Lerp(const Vector3& a, const Vector3& b, float t) {
		return { Lerp(a.x, b.x, t), Lerp(a.y, b.y, t), Lerp(a.z, b.z, t) };
	}
	inline Vector4 Lerp(const Vector4& a, const Vector4& b, float t) {
		return { Lerp(a.x, b.x, t), Lerp(a.y, b.y, t), Lerp(a.z, b.z, t), Lerp(a.w, b.w, t) };
	}

	// だんだんゆっくりになる
	inline float EaseOutCubic(float t) {
		float inv = 1.0f - Clamp01(t);
		return 1.0f - inv * inv * inv;
	}
	// ゆっくりから速くなる
	inline float EaseInCubic(float t) {
		float c = Clamp01(t);
		return c * c * c;
	}
	// 最初に一気に進んで、最後はゆっくり止まる
	inline float EaseOutExpo(float t) {
		float c = Clamp01(t);
		if (c >= 1.0f) { return 1.0f; }
		return 1.0f - std::pow(2.0f, -10.0f * c);
	}

	// XZ平面での長さ
	inline float LengthXZ(const Vector3& v) { return std::sqrt(v.x * v.x + v.z * v.z); }

	// XZ平面でfromからtoへの向き（重なっている時はfallbackを返す）
	inline Vector3 DirectionXZ(const Vector3& from, const Vector3& to, const Vector3& fallback = { 0.0f,0.0f,1.0f }) {
		Vector3 diff = { to.x - from.x, 0.0f, to.z - from.z };
		float length = LengthXZ(diff);
		if (length <= 0.0001f) { return fallback; }
		return { diff.x / length, 0.0f, diff.z / length };
	}

	// XZ平面での距離
	inline float DistanceXZ(const Vector3& a, const Vector3& b) {
		return LengthXZ({ b.x - a.x, 0.0f, b.z - a.z });
	}

	// 向きからY軸の回転を求める
	inline float DirectionToRotateY(const Vector3& dir) { return std::atan2(dir.x, dir.z); }

	// 角度の差を -π ~ π に収める
	inline float WrapAngle(float angle) {
		angle = std::fmod(angle + Pi(), Pi() * 2.0f);
		if (angle < 0.0f) { angle += Pi() * 2.0f; }
		return angle - Pi();
	}

	// 今の向きを目標の向きへ最大maxAngleだけ回す（XZ平面）
	inline Vector3 RotateTowardsXZ(const Vector3& current, const Vector3& target, float maxAngle) {
		float currentAngle = std::atan2(current.x, current.z);
		float targetAngle = std::atan2(target.x, target.z);
		float diff = WrapAngle(targetAngle - currentAngle);
		diff = (std::clamp)(diff, -maxAngle, maxAngle);
		float angle = currentAngle + diff;
		return { std::sin(angle), 0.0f, std::cos(angle) };
	}
}
