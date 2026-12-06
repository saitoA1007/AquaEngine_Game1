#pragma once
#include <Engine.h>

/// <summary>
/// カメラの揺れ（どこからでも1行で揺らせる窓口）
/// 揺れはCameraDirectorがカメラに足す
/// </summary>
class CameraShake {
public:
	/// <summary>
	/// 揺らす（今の揺れより強ければ上書きする）
	/// </summary>
	/// <param name="strength">揺れ幅</param>
	/// <param name="time">揺れる時間（だんだん弱くなって止まる）</param>
	static void Add(float strength, float time);

	/// <summary>
	/// 時間を進めて、今のフレームのずれを返す（CameraDirectorが呼ぶ）
	/// </summary>
	static Vector3 Update(float deltaTime);

	/// <summary>
	/// 揺れを止める
	/// </summary>
	static void Clear();

private:
	// 揺れ幅
	static float strength_;
	// 揺れる時間
	static float time_;
	// 残りの時間
	static float timer_;
};
