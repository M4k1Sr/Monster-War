#include "IceGeiraAttackState.h"

#include "../../../../Common/Vector3.h"

IceGeiraAttackState::IceGeiraAttackState(
	int SHOT_NUM,
	int SHOT_INTERVAL,
	int WINDUP_FRAME,
	int RECOVERY_FRAME,
	float ATTACK_RANGE,
	const Vector3& pos,
	const Vector3* const& playerPos,
	std::function<bool(void)> canStart,
	std::function<float(void)> getTimeScale,
	std::function<void(const Vector3&)> lookDir,
	std::function<bool(void)> shotIcePillar,
	std::function<void(void)> playAnimeIdle,
	std::function<void(void)> onExit,
	std::function<void(void)> onEnd
) :
	SHOT_NUM(SHOT_NUM),
	SHOT_INTERVAL(SHOT_INTERVAL),
	WINDUP_FRAME(WINDUP_FRAME),
	RECOVERY_FRAME(RECOVERY_FRAME),
	ATTACK_RANGE(ATTACK_RANGE),
	pos(pos),
	playerPos(playerPos),
	canStart(canStart),
	getTimeScale(getTimeScale),
	lookDir(lookDir),
	shotIcePillar(shotIcePillar),
	playAnimeIdle(playAnimeIdle),
	onExit(onExit),
	onEnd(onEnd),
	step(STEP::Windup),
	stepTimer(0.0f),
	shotCount(0)
{
}

void IceGeiraAttackState::OwnStateConditionUpdate(void)
{
	// 周回中 ＆ IndexPointを1つ進めた後でないと攻撃しない（即ループ防止）
	if (!canStart()) { return; }
	if (playerPos == nullptr) { return; }

	// 攻撃範囲に入ったら攻撃開始
	if ((*playerPos - pos).LengthSq() <= ATTACK_RANGE * ATTACK_RANGE) {
		OwnChangeState();
	}
}

void IceGeiraAttackState::Enter(void)
{
	step = STEP::Windup;
	stepTimer = 0.0f;
	shotCount = 0;

	playAnimeIdle();

	FacePlayer();
}

void IceGeiraAttackState::Update(void)
{
	const float timeScale = getTimeScale();

	switch (step) {
	case STEP::Windup:	 { UpdateWindup(timeScale);   break; }
	case STEP::Shot:	 { UpdateShot(timeScale);     break; }
	case STEP::Recovery: { UpdateRecovery(timeScale); break; }
	}
}

void IceGeiraAttackState::Exit(void)
{
	onExit();
}

void IceGeiraAttackState::UpdateWindup(float timeScale)
{
	stepTimer += timeScale;

	if (stepTimer >= (float)WINDUP_FRAME) {
		step = STEP::Shot;

		// ずっとプレイヤーの方向を向き続けると不自然なので
		// 初弾のうちにプレイヤーの方向を向いておく。
		FacePlayer();

		// 1本目は発射段階に入った瞬間に出す
		stepTimer = (float)SHOT_INTERVAL;
	}
}

void IceGeiraAttackState::UpdateShot(float timeScale)
{
	stepTimer += timeScale;

	if (stepTimer >= (float)SHOT_INTERVAL) {

		// プールが空いていなければ次のフレームでもう一度試す
		if (shotIcePillar()) {
			stepTimer -= (float)SHOT_INTERVAL;
			shotCount++;
		}
	}

	// 撃ち終わったら後隙へ
	if (shotCount >= SHOT_NUM) {
		step = STEP::Recovery;
		stepTimer = 0.0f;
	}
}

void IceGeiraAttackState::UpdateRecovery(float timeScale)
{
	stepTimer += timeScale;

	if (stepTimer >= (float)RECOVERY_FRAME) {
		onEnd();
	}
}

void IceGeiraAttackState::FacePlayer(void)
{
	if (playerPos == nullptr) { return; }
	lookDir(*playerPos - pos);
}
