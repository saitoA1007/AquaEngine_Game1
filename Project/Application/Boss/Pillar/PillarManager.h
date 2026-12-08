#pragma once
#include <Engine.h>
#include <vector>
#include <random>
#include "DebugParameter.h"
#include "GameObjectManager.h"

#include "Application/Boss/Pillar/IcePillar.h"

class Player;
class Boss;

/// <summary>
/// 柱をまとめて管理する（落とす・数を制限する・近い凍った柱を探す）
/// </summary>
class PillarManager {
public:
	PillarManager(GameEngine::GameObjectManager* gameObjectManager, GameEngine::Model* pillarModel,
		GameEngine::Model* circleModel, GameEngine::Model* rectModel, const Player* player);
	~PillarManager() = default;

	/// <summary>
	/// 更新処理
	/// </summary>
	void Update();

	/// <summary>
	/// ボスを設定（柱を落とす時にボスと手の位置を避ける）
	/// </summary>
	void SetBoss(Boss* boss) { boss_ = boss; }

	/// <summary>
	/// 柱をステージのランダムな位置に一斉に落とす（落としている途中なら何もしない）
	/// </summary>
	void StartRain();

	/// <summary>
	/// 立っている柱も落ちている途中の柱も全部砕く
	/// </summary>
	void BreakAll();

	/// <summary>
	/// 落とさずに、最初から刺さった状態の柱を1本置く（チュートリアル用）
	/// </summary>
	/// <param name="pos">置く地面の位置</param>
	void PlaceStanding(const Vector3& pos);

	/// <summary>
	/// 全部の柱をすぐに消す（ムービーに入る時）
	/// </summary>
	void ClearAll();

	// 落としている途中の柱があるか
	bool IsRaining() const;

	// ボスが引き抜ける柱（立っていて凍っていない）の数
	int32_t CountPullable() const;

	/// <summary>
	/// ボスが引き抜く柱を、近い順に選ぶ（凍っている柱は選ばない）
	/// </summary>
	/// <param name="count">選ぶ本数</param>
	/// <param name="nearPos">この位置に近い柱から選ぶ</param>
	/// <param name="outPillars">選んだ柱</param>
	void SelectPullPillars(int32_t count, const Vector3& nearPos, std::vector<IcePillar*>& outPillars) const;

	/// <summary>
	/// 一番近い凍った柱を探す（無ければnullptr）
	/// </summary>
	/// <param name="pos">探す位置</param>
	/// <param name="maxDistance">これより遠い柱は探さない</param>
	IcePillar* FindNearestFrozen(const Vector3& pos, float maxDistance) const;

	// 柱の一覧（表示用）
	const std::vector<IcePillar*>& GetPillars() const { return pillars_; }
	// 柱の調整用の値
	const PillarParam& GetParam() const { return param_; }

private:
	// 使える柱を探す（全部使われていたら一番古い柱）
	IcePillar* FindFreePillar() const;
	// 落とす位置を1つ選ぶ（候補を何個か出して、周りが一番空いている所にする）
	Vector3 ChooseRainPos(const std::vector<Vector3>& placed, const std::vector<Vector3>& avoidPoints);
	// ステージの中のランダムな位置
	Vector3 RandomPosInArena();

private:
	// プレイヤー（避ける位置）
	const Player* player_ = nullptr;
	// ボス（避ける位置）
	Boss* boss_ = nullptr;
	// 乱数
	std::mt19937 randomEngine_;
	// パラメータ機能
	GameEngine::DebugParameter debugParame_{ "IcePillar" };
	// 柱の調整用の値（全部の柱で共有）
	PillarParam param_;
	// 柱（最初に最大数だけ作って使い回す）
	std::vector<IcePillar*> pillars_;

	// -- 落とす --
	// 柱の最大数（ゲーム開始時の値で作る）
	int32_t maxCount_ = 20;
	// 一度に落とす本数
	int32_t rainCount_ = 20;
	// 1本ごとに出す候補の数（多いほど均等、少ないほどばらばら）
	int32_t candidateCount_ = 10;
	// プレイヤー・ボス・手の周りで、柱を落としにくくする距離
	float avoidRadius_ = 6.0f;
	// 落ちるタイミングのばらつき（0で全部同時）
	float delaySpread_ = 0.0f;
	// 落とした数（古い柱を探す用）
	uint32_t spawnCount_ = 0;
	// ステージ（円）の中心
	Vector3 arenaCenter_ = { 0.0f,0.0f,0.0f };
	// 柱を落とせる範囲の半径
	float arenaRadius_ = 50.0f;
};
