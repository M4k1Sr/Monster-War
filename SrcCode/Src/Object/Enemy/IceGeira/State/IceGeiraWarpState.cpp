#include "IceGeiraWarpState.h"

#include <algorithm>

#include "../../../../Common/Vector3.h"

IceGeiraWarpState::IceGeiraWarpState(
	float WARP_DEPTH,
	float WARP_MIN_HEIGHT,
	int ENTER_FRAME,
	int VANISH_FRAME,
	int OMEN_FRAME,
	float RISE_OVERSHOOT,
	Vector3& pos,
	const Vector3* const& playerPos,
	Vector3& warpPos,
	bool& isOmen,
	const WARP_PURPOSE& warpPurpose,
	float& riseTargetY,
	std::function<void(bool)> setVisible,
	std::function<void(void)> playAnimeSwim,
	std::function<void(void)> onWarpEnd,
	std::function<float(void)> getTimeScale
) :
	WARP_DEPTH(WARP_DEPTH),
	WARP_MIN_HEIGHT(WARP_MIN_HEIGHT),
	ENTER_FRAME(ENTER_FRAME),
	VANISH_FRAME(VANISH_FRAME),
	OMEN_FRAME(OMEN_FRAME),
	RISE_OVERSHOOT(RISE_OVERSHOOT),
	pos(pos),
	playerPos(playerPos),
	warpPos(warpPos),
	isOmen(isOmen),
	warpPurpose(warpPurpose),
	riseTargetY(riseTargetY),
	setVisible(setVisible), playAnimeSwim(playAnimeSwim),
	onWarpEnd(onWarpEnd),
	getTimeScale(getTimeScale),
	step(STEP::Enter),
	stepTimer(0.0f)
{
}

void IceGeiraWarpState::Enter(void)
{
	step = STEP::Enter;

	stepTimer = 0.0f;

	isOmen = false;

	playAnimeSwim();

}

void IceGeiraWarpState::Update(void)
{
	stepTimer += getTimeScale();

	switch (step)
	{
	case STEP::Enter:	UpdateEnter();	break;
	case STEP::Vanish:	UpdateVanish();	break;
	case STEP::Exit:	UpdateExit();	break;
	}
}

void IceGeiraWarpState::Exit(void)
{
	// 途中で抜けても消えたまま・予兆が出たままにならないように
	isOmen = false;
	setVisible(true);
}

Vector3 IceGeiraWarpState::CalcWarpPos(void) const
{
	if (warpPurpose == WARP_PURPOSE::ToRise) {
		// プレイヤーがいなければ今の位置のまま
		if (playerPos == nullptr) { return pos; }

		const Vector3& player = *playerPos;

		// プレイヤーの真下、WARP_DEPTH だけ下。ただし最低の高さより下にはしない
		const float y = (std::max)(player.y - WARP_DEPTH, WARP_MIN_HEIGHT);

		// y値のみ高さが変わる。他はプレイヤー座標参照
		return Vector3(player.x, y, player.z);
	}
	else {
		return warpPos;
	}
}

void IceGeiraWarpState::UpdateEnter(void)
{
	// ホールに入りきったら消える
	if (stepTimer < ENTER_FRAME) { return; }

	setVisible(false);

	step = STEP::Vanish;
	stepTimer = 0.0f;
}

void IceGeiraWarpState::UpdateVanish(void)
{
	if (stepTimer < VANISH_FRAME) { return; }

	// この瞬間のプレイヤー位置で出現位置を確定（以降は動かさない）
	warpPos = CalcWarpPos();

	if (warpPurpose == WARP_PURPOSE::ToRise)
	{
		isOmen = true;

		// 上昇先もこの瞬間のプレイヤーの高さで確定
		riseTargetY = (playerPos != nullptr)
			? playerPos->y + RISE_OVERSHOOT
			: pos.y + RISE_OVERSHOOT;
	}

	step = STEP::Exit;
	stepTimer = 0.0f;
}

void IceGeiraWarpState::UpdateExit(void)
{
	// 突き上げのときだけ、予兆の間プレイヤーが避ける時間を待つ
	const bool isWaitOmen = (warpPurpose == WARP_PURPOSE::ToRise);
	if (isWaitOmen && stepTimer < OMEN_FRAME) { return; }

	isOmen = false;

	// 出現位置へ移動して姿を見せる
	pos = warpPos;
	setVisible(true);

	// ここから先（上昇・周回）はIceGeiraに任せる
	onWarpEnd();
}
