#include "pch.h"
#include "BossMovieEffect.h"
#include "Application/Boss/Boss.h"
#include "Application/Effect/GameEffect.h"

using namespace GameEngine;

BossMovieEffect::BossMovieEffect(const Boss* boss) {
	boss_ = boss;

	// 調整用の値を登録
	int index = 0;
	debugParame_.Register("EmitRoarThreshold", emitRoarThreshold_, index++);
	debugParame_.Register("EmitHeight", emitHeight_, index++);
	debugParame_.Apply();
}

void BossMovieEffect::Update() {
	debugParame_.ApplyIfDirty();
	if (!boss_) { return; }

	// 見ている相手（手の真ん中かボス）の足元から出す
	Vector3 target = boss_->GetMovieLookTarget();
	Vector3 emitPos = { target.x, boss_->GetGroundHeight() + emitHeight_, target.z };

	// 雄たけびの間だけ出す
	bool isEmit = boss_->GetRoarRate() > emitRoarThreshold_;
	GameEffect::UpdateLoop(mistEffect_, "BossMovieMist", isEmit, emitPos);
}
