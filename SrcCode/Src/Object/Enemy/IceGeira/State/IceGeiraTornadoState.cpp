#include "IceGeiraTornadoState.h"

IceGeiraTornadoState::IceGeiraTornadoState(
	int CHARGE_FRAME,
	int RECOVERY_FRAME,
	std::function<float(void)> getTimeScale,
	std::function<void(void)> faceFront,
	std::function<void(void)> spawnTornado,
	std::function<void(void)> playAnimeIdle,
	std::function<void(void)> changeStateAttack
) :
	CHARGE_FRAME(CHARGE_FRAME),
	RECOVERY_FRAME(RECOVERY_FRAME),
	getTimeScale(getTimeScale),
	faceFront(faceFront),
	spawnTornado(spawnTornado),
	playAnimeIdle(playAnimeIdle),
	changeStateAttack(changeStateAttack),
	step(STEP::Charge),
	stepTimer(0.0f)
{
}

void IceGeiraTornadoState::Enter(void)
{
	step = STEP::Charge;
	stepTimer = 0.0f;

	playAnimeIdle();

	// 正面を向き始める（回転は IceGeira の UpdateRotation でなめらかに）
	faceFront();
}

void IceGeiraTornadoState::Update(void)
{
	const float timeScale = getTimeScale();

	// 竜巻を出している間はずっと正面
	faceFront();

	switch (step) {

	case STEP::Charge:
		// 溜め（この間に正面を向ききる）
		stepTimer += timeScale;
		if (stepTimer >= (float)CHARGE_FRAME) {
			step = STEP::Spawn;
		}
		break;

	case STEP::Spawn:
		// 竜巻を出す（1回だけ）
		spawnTornado();
		step = STEP::Recovery;
		stepTimer = 0.0f;
		break;

	case STEP::Recovery:
		// 後隙が終わったら氷柱攻撃へ
		stepTimer += timeScale;
		if (stepTimer >= (float)RECOVERY_FRAME) {
			changeStateAttack();
		}
		break;
	}
}

void IceGeiraTornadoState::Exit(void)
{
}
