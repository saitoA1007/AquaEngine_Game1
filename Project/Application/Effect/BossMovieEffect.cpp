#include "pch.h"
#include "BossMovieEffect.h"
#include "Application/Boss/Boss.h"

using namespace GameEngine;

BossMovieEffect::BossMovieEffect(const Boss* boss, GameEngine::GameObjectManager* gameObjectManager, GameEngine::TextureManager* textureManager, GameEngine::Model* particleModel) {
	boss_ = boss;

	// 調整用の値を登録
	int index = 0;
	debugParame_.Register("EmitRoarThreshold", emitRoarThreshold_, index++);
	debugParame_.Register("EmitHeight", emitHeight_, index++);
	debugParame_.Apply();

	// パーティクルを作る（見た目は Resources/Json/GameData の同じ名前のjsonで決まる）
	purpleMist_ = gameObjectManager->AddObject<ParticleBehavior>("MovieMistPurple", maxParticleCount_, textureManager, particleModel);
	cyanMist_ = gameObjectManager->AddObject<ParticleBehavior>("MovieMistCyan", maxParticleCount_, textureManager, particleModel);

	// 演出が始まるまでは出さない
	purpleMist_->SetEmitting(false);
	cyanMist_->SetEmitting(false);
}

void BossMovieEffect::Update() {
	debugParame_.ApplyIfDirty();
	if (!boss_ || !purpleMist_ || !cyanMist_) { return; }

	// 雄たけびの間だけ出す
	bool isEmit = boss_->GetRoarRate() > emitRoarThreshold_;
	purpleMist_->SetEmitting(isEmit);
	cyanMist_->SetEmitting(isEmit);
	if (!isEmit) { return; }

	// 見ている相手（手の真ん中かボス）の足元から出す
	Vector3 target = boss_->GetMovieLookTarget();
	Vector3 emitPos = { target.x, boss_->GetGroundHeight() + emitHeight_, target.z };
	purpleMist_->SetEmitterPos(emitPos);
	cyanMist_->SetEmitterPos(emitPos);
}
