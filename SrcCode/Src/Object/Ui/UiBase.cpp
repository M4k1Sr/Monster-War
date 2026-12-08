#include "UiBase.h"

#include <DxLib.h>
#include <algorithm>

#include "../../Common/Vector2.h"
#include "../../Common/Vector3.h"

UiBase::UiBase(void) :
	ActorBase(),
	alpha(ALPHA_MAX),
	targetAlpha(ALPHA_MAX),
	fadeSpeed(DEFAULT_FADE_SPEED)
{
	// UI描画として扱う（最初の Update までの分。以降は DefaultDrawType() で維持される）
	SetDrawType(ACTOR_DRAW_TYPE::Ui);
}

UiBase::UiBase(const std::string& parameterPath) :
	ActorBase(parameterPath),
	alpha(ALPHA_MAX),
	targetAlpha(ALPHA_MAX),
	fadeSpeed(DEFAULT_FADE_SPEED)
{
	// UI描画として扱う（最初の Update までの分。以降は DefaultDrawType() で維持される）
	SetDrawType(ACTOR_DRAW_TYPE::Ui);
}

void UiBase::SetAlphaImmediate(int value)
{
	alpha = targetAlpha = std::clamp(value, 0, ALPHA_MAX);
}

void UiBase::SetTargetAlpha(int value)
{
	targetAlpha = std::clamp(value, 0, ALPHA_MAX);
}

void UiBase::SetFadeSpeed(int speed)
{
	fadeSpeed = (std::max)(speed, 1);
}

void UiBase::BeginBlend(void)const
{
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
}

void UiBase::EndBlend(void)const
{
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

bool UiBase::WorldToScreen(const Vector3& worldPos, Vector2& outScreenPos)const
{
	const VECTOR screen = ConvWorldPosToScreenPos(worldPos.ToVECTOR());

	// z が 0.0〜1.0 の範囲外 = カメラの後ろ、または描画範囲外
	if (screen.z <= 0.0f || screen.z >= 1.0f) { return false; }

	outScreenPos.x = screen.x;
	outScreenPos.y = screen.y;
	return true;
}

void UiBase::BaseUpdate(void)
{
	// ※ ヒットストップ中もUIが止まらないように、タイムスケールは掛けない

	// 目標の透明度に向かってフェード
	if (alpha < targetAlpha) {
		alpha = (std::min)(alpha + fadeSpeed, targetAlpha);
	}
	else if (alpha > targetAlpha) {
		alpha = (std::max)(alpha - fadeSpeed, targetAlpha);
	}
}
