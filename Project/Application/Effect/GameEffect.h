#pragma once
#include <string>
#include <Engine.h>
#include "EffectsManager.h"

/// <summary>
/// エンジンのエフェクト（EffectsManager）を、どこからでも呼べるようにする窓口
/// エフェクトの読み込み・更新・描画はエンジンがやる。ここは呼び出しを中継するだけ
/// エフェクトの中身は Resources/Json/Effects と エフェクトエディタで作る
/// </summary>
class GameEffect {
public:
	/// <summary>
	/// エンジンのエフェクト管理を登録（シーンの最初に1回）
	/// </summary>
	static void SetManager(GameEngine::EffectsManager* effectsManager) { effectsManager_ = effectsManager; }

	/// <summary>
	/// 一瞬のエフェクトを出す（出しっぱなしでよいもの）
	/// </summary>
	/// <param name="name">エフェクトの名前（Resources/Json/Effects のファイル名）</param>
	/// <param name="pos">出す位置</param>
	static void Play(const std::string& name, const Vector3& pos);

	/// <summary>
	/// 続くエフェクトを、必要な時だけ出し続ける（毎フレーム呼ぶ）
	/// 出し始めと位置合わせと止めるのを、ここでまとめてやる
	/// </summary>
	/// <param name="effect">続けているエフェクト（出していない時はnullptr。止めたらnullptrに戻る）</param>
	/// <param name="name">エフェクトの名前（ループ再生のもの）</param>
	/// <param name="isActive">今出すか</param>
	/// <param name="pos">出す位置</param>
	static void UpdateLoop(GameEngine::EffectObject*& effect, const std::string& name, bool isActive, const Vector3& pos);

	/// <summary>
	/// 続くエフェクトを止める（出ている粒は自然に消える）
	/// </summary>
	/// <param name="effect">止めるエフェクト（nullptrに戻る）</param>
	static void Stop(GameEngine::EffectObject*& effect);

	/// <summary>
	/// 親の行列にくっついて、粒ごと一緒に動くエフェクトを出す
	/// 粒は親の行列から見た位置で動くので、エフェクト自体は原点で出す
	/// </summary>
	/// <param name="name">エフェクトの名前（ループ再生のもの）</param>
	/// <param name="parentMatrix">くっつく先の行列（エフェクトを止めるまで消さないこと）</param>
	/// <returns>出したエフェクト（出せなかったらnullptr）</returns>
	static GameEngine::EffectObject* PlayFollow(const std::string& name, const Matrix4x4* parentMatrix);

	/// <summary>
	/// くっついて動くエフェクトを止める（粒もすぐ消して、親を外す）
	/// </summary>
	/// <param name="effect">止めるエフェクト（nullptrに戻る）</param>
	static void StopFollow(GameEngine::EffectObject*& effect);

	/// <summary>
	/// 全部のエフェクトをすぐに消す（シーンを抜ける時）
	/// </summary>
	static void StopAll();

private:
	// エンジンのエフェクト管理
	static GameEngine::EffectsManager* effectsManager_;
};
