#pragma once
#include <string>
#include "DebugParameter.h"

/// <summary>
/// 凍結ゲージ（手とボス本体で使い回す）
/// 弾が当たると溜まり、しばらく当たらないと減っていく
/// </summary>
class FreezeGauge {
public:
	// 調整用の値（持ち主側で持ってエディタに登録する）
	struct Param {
		// ゲージの最大値
		float max = 100.0f;
		// 弾1発で溜まる量
		float hitAmount = 5.0f;
		// 最後に当たってから減り始めるまでの時間(秒)
		float decayDelay = 2.5f;
		// 1秒で減る量
		float decaySpeed = 20.0f;
		// 1段階目になる割合
		float stage1Ratio = 0.33f;
		// 2段階目になる割合（3段階目は満タン）
		float stage2Ratio = 0.66f;
	};

	/// <summary>
	/// パラメータをエディタに登録
	/// </summary>
	static void RegisterParam(GameEngine::DebugParameter& debugParame, Param& param, const std::string& subGroup);

	/// <summary>
	/// 使うパラメータを設定
	/// </summary>
	void SetParam(const Param* param) { param_ = param; }

	/// <summary>
	/// 更新処理（凍結中は呼ばない）
	/// </summary>
	void Update(float deltaTime);

	/// <summary>
	/// 弾が当たった
	/// </summary>
	void AddHit();

	/// <summary>
	/// 好きな量を足す
	/// </summary>
	void Add(float amount);

	/// <summary>
	/// 空にする
	/// </summary>
	void Reset();

	// 満タンか
	bool IsFull() const;
	// 溜まっている割合(0~1)
	float GetRatio() const;
	// 段階（0:凍ってない 1,2:途中 3:満タン）
	int GetStage() const;
	// 今の値
	float GetValue() const { return value_; }

private:
	// パラメータ
	const Param* param_ = nullptr;
	// 今の値
	float value_ = 0.0f;
	// 最後に当たってからの時間
	float noHitTimer_ = 0.0f;
};
