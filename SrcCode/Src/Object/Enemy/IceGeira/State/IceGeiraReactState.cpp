#include "IceGeiraReactState.h"

IceGeiraReactState::IceGeiraReactState(
	bool& hitReact,
	const bool& isDie,
	std::function<void(void)> playAnimeDamage,
	std::function<bool(void)> isAnimeEnd,
	std::function<void(void)> onReactEnd
) :
	hitReact(hitReact),
	isDie(isDie),
	playAnimeDamage(playAnimeDamage),
	isAnimeEnd(isAnimeEnd),
	onReactEnd(onReactEnd)
{
}

void IceGeiraReactState::OwnStateConditionUpdate(void)
{
	if (hitReact && !isDie) {
		OwnChangeState();
	}
}

void IceGeiraReactState::Enter(void)
{
	hitReact = false;

	playAnimeDamage();
}

void IceGeiraReactState::Update(void)
{
	if (isAnimeEnd()) {
		onReactEnd();
	}
}

void IceGeiraReactState::Exit(void)
{
	hitReact = false;
}
