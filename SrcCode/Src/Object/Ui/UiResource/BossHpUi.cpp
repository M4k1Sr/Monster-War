#include "BossHpUi.h"

#include <DxLib.h>
#include <algorithm>
#include <cstring>

#include "../../../Application/Application.h"
#include "../../Enemy/IceGeira/IceGeira.h"

BossHpUi::BossHpUi(const IceGeira& boss) :
	UiBase(),
	boss(&boss),
	font(-1),
	ratio(1.0f),
	lagRatio(1.0f),
	lagWait(0)
{
	// FontManager で登録済みのフォントを使う
	font = CreateFontToHandle("DelaSukoGothicOne", NAME_SIZE, -1, DX_FONTTYPE_ANTIALIASING_EDGE_4X4, -1, 2);
}

void BossHpUi::SubInit(void)
{
	ratio = 1.0f;
	lagRatio = 1.0f;
	lagWait = 0;

	SetAlphaImmediate(ALPHA_MAX);
}

void BossHpUi::SubUpdate(void)
{
	if (boss == nullptr) { return; }

	const int maxHp = boss->GetMaxHp();
	const float nowRatio = (maxHp > 0)
		? std::clamp(static_cast<float>(boss->GetHp()) / maxHp, 0.0f, 1.0f)
		: 0.0f;

	// 減った瞬間は、残像をしばらく止めておく
	if (nowRatio < ratio) { lagWait = LAG_WAIT_FRAME; }

	ratio = nowRatio;

	// 残像を残りHPまで減らす
	if (lagRatio > ratio) {
		if (lagWait > 0) { lagWait--; }
		else { lagRatio = (std::max)(ratio, lagRatio - LAG_SPEED); }
	}
	else {
		// 回復したときなどは合わせる
		lagRatio = ratio;
	}

	// 倒して残像も消えきったら隠す
	if (ratio <= 0.0f && lagRatio <= 0.0f) { Hide(); }
	else { Show(); }
}

void BossHpUi::SubDraw(void)
{
	if (!IsVisible()) { return; }

	BeginBlend();

	// バーの左上（画面の中央に置く）
	const float left = Application::SCREEN_SIZE_X_HALF - BAR_WIDTH * 0.5f;
	const float top = BAR_Y;
	const float right = left + BAR_WIDTH;
	const float bottom = top + BAR_HEIGHT;

	// 名前（バーの上に中央ぞろえ）
	if (font != -1) {
		const int nameW = GetDrawStringWidthToHandle(BOSS_NAME, static_cast<int>(std::strlen(BOSS_NAME)), font);
		DrawStringFToHandle(
			Application::SCREEN_SIZE_X_HALF - nameW * 0.5f,
			top - NAME_SPACE - NAME_SIZE,
			BOSS_NAME, COLOR_NAME, font, COLOR_NAME_EDGE
		);
	}

	// 枠
	DrawBoxAA(left - FRAME, top - FRAME, right + FRAME, bottom + FRAME, COLOR_FRAME, TRUE);

	// 空の部分
	DrawBoxAA(left, top, right, bottom, COLOR_BACK, TRUE);

	// 残像
	if (lagRatio > 0.0f) {
		DrawBoxAA(left, top, left + BAR_WIDTH * lagRatio, bottom, COLOR_LAG, TRUE);
	}

	// 残りHP
	if (ratio > 0.0f) {
		DrawBoxAA(left, top, left + BAR_WIDTH * ratio, bottom, COLOR_HP, TRUE);
	}

	// フェーズの区切り線
	for (int i = 1; i < PHASE_NUM; i++) {
		const float x = left + BAR_WIDTH * (static_cast<float>(i) / PHASE_NUM);
		DrawLineAA(x, top, x, bottom, COLOR_LINE, 2.0f);
	}

	EndBlend();
}

void BossHpUi::SubRelease(void)
{
	if (font != -1) {
		DeleteFontToHandle(font);
		font = -1;
	}
}
