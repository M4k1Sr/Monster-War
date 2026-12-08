#include "StaminaUi.h"

#include <DxLib.h>

#include "../../Player/Player.h"

StaminaUi::StaminaUi(const Player& player) :
	UiBase(),
	player(&player),
	ratio(1.0f),
	displayRatio(1.0f),
	fullCounter(0),
	isTired(false),
	screenPos(),
	isOnScreen(false)
{
}

void StaminaUi::SubInit(void)
{
}

void StaminaUi::SubUpdate(void)
{
}

void StaminaUi::SubDraw(void)
{
}

void StaminaUi::UpdateRatio(void)
{
}

void StaminaUi::UpdateScreenPos(void)
{
}

void StaminaUi::UpdateVisible(void)
{
}

void StaminaUi::DrawArc(float rate, unsigned int color)const
{
}
