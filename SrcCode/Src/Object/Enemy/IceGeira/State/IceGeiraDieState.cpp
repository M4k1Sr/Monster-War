#include "IceGeiraDieState.h"

IceGeiraDieState::IceGeiraDieState(
	const bool& isDie,
	bool& isFlyEnd,
	const bool& isGround,
	std::function<void(bool)> setGravityEnabled,
	std::function<void(void)> playAnimeDeath,
	std::function<bool(void)> isAnimeEnd
) :
	isDie(isDie),
	isFlyEnd(isFlyEnd),
	isGround(isGround),
	setGravityEnabled(setGravityEnabled),
	playAnimeDeath(playAnimeDeath),
	isAnimeEnd(isAnimeEnd)
{
}

void IceGeiraDieState::OwnStateConditionUpdate(void)
{
	// 死亡したら、どのStateからでも割り込んで死亡状態へ
	if (isDie) {
		OwnChangeState();
	}
}

void IceGeiraDieState::Enter(void)
{
	// 墜落させるために重力を付ける
	setGravityEnabled(true);

	// やられアニメ
	playAnimeDeath();
}

void IceGeiraDieState::Update(void)
{
	// すでに墜落し終わっていれば何もしない
	if (isFlyEnd) { return; }

	// 地面に着いたら墜落終了（ここでGameClearへの合図になる）
	if (isGround) {
		isFlyEnd = true;
	}
}

void IceGeiraDieState::Exit(void)
{
	// 死亡状態から抜けることはないので何もしない
}