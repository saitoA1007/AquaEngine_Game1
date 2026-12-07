#pragma once
#include <map>
#include <memory>
#include <string>
#include <Engine.h>
#include "DebugParameter.h"

/// <summary>
/// 効果音とBGMを、どこからでも鳴らせるようにする窓口
/// 音は Resources/Sounds に置いた mp3 を名前（拡張子なし）で鳴らす
/// 音ごとの音量は、エディタの Sound で調整する
/// </summary>
class GameSound {
public:
	/// <summary>
	/// 音量の調整値と、音量グループ（SE・BGM）を用意する（シーンの最初に1回）
	/// </summary>
	static void Initialize();

	/// <summary>
	/// 毎フレームの更新（調整値と、BGMのフェードを反映する）
	/// </summary>
	static void Update();

	/// <summary>
	/// 効果音を鳴らす
	/// </summary>
	/// <param name="name">音の名前（拡張子なし）</param>
	static void Play(const std::string& name);

	/// <summary>
	/// BGMを鳴らす（今と同じ曲なら何もしない。違う曲なら今の曲を止めて切り替える）
	/// </summary>
	/// <param name="name">曲の名前（拡張子なし。空なら止める）</param>
	static void PlayBGM(const std::string& name);

	/// <summary>
	/// BGMを止める
	/// </summary>
	static void StopBGM();

	/// <summary>
	/// BGMのフェードの濃さを設定する（0で普通、1で聞こえない。暗転の濃さをそのまま渡す）
	/// </summary>
	static void SetBGMFade(float rate) { bgmFade_ = rate; }

private:
	// 音のハンドルを名前から取る
	static uint32_t GetHandle(const std::string& name);

	// 音ごとの音量を取る（登録していない音は1）
	static float GetVolume(const std::string& name);

private:
	// パラメータ機能
	static std::unique_ptr<GameEngine::DebugParameter> debugParame_;
	// 音ごとの音量
	static std::map<std::string, float> volumes_;
	// 最後に鳴らした時間（同じ音が一度に何個も重なりすぎないように）
	static std::map<std::string, float> lastPlayTimes_;
	// 起動してからの時間
	static float time_;

	// 効果音全体の音量
	static float seVolume_;
	// BGM全体の音量
	static float bgmVolume_;
	// 同じ効果音を、続けて鳴らせるまでの最短の間隔(秒)
	static float minInterval_;

	// BGMのフェードの濃さ
	static float bgmFade_;
	// 今鳴らしているBGMの名前（空なら鳴らしていない）
	static std::string currentBgm_;
	// 今鳴らしているBGMのハンドル
	static uint32_t currentBgmHandle_;
};
