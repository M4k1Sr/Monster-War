#include "SkillPromptUi.h"

#include <DxLib.h>
#include <algorithm>
#include <cmath>
#include <cstring>

#include "../../../Application/Application.h"
#include "../../Player/Player.h"

#include "ButtonIcon.h"

SkillPromptUi::SkillPromptUi(const Player& player, std::shared_ptr<ButtonIcon> buttonIcon) :
	UiBase(),
	player(&player),
	buttonIcon(buttonIcon),
	iconImage(-1),
	font(-1),
	mode(MODE::None),
	drawMode(MODE::None),
	coolRate(0.0f),
	slide(0.0f),
	screenPos(),
	isOnScreen(false)
{
	iconImage = LoadGraph(ICON_PATH);

	// FontManager で登録済みのフォントを使う
	font = CreateFontToHandle("DelaSukoGothicOne", FONT_SIZE, -1, DX_FONTTYPE_ANTIALIASING_EDGE_4X4, -1, 2);
}

void SkillPromptUi::SubInit(void)
{
	mode = MODE::None;
	drawMode = MODE::None;
	coolRate = 0.0f;
	slide = 0.0f;
	isOnScreen = false;

	// 最初は隠しておく
	SetAlphaImmediate(0);
}

void SkillPromptUi::SubUpdate(void)
{
	if (player == nullptr) { return; }

	UpdateMode();

	UpdateScreenPos();

	// スライドを 0 に近づける
	slide += (0.0f - slide) * SLIDE_RATE;
}

void SkillPromptUi::SubDraw(void)
{
	if (!IsVisible() || !isOnScreen || drawMode == MODE::None) { return; }

	const KEY_TYPE key = (drawMode == MODE::Storm) ? KEY_TYPE::PlayerStorm : KEY_TYPE::PlayerSkyRise;
	const char* text = (drawMode == MODE::Storm) ? TEXT_STORM : TEXT_SKYRISE;
	const bool isCool = coolRate > 0.0f;

	// ===== 並べる位置を決める =====
	const float textW = (font != -1)
		? static_cast<float>(GetDrawStringWidthToHandle(text, static_cast<int>(std::strlen(text)), font))
			: 0.0f;

	// ボタンの実際の幅（Space のような横長キーもあるので画像から取る）
	const float buttonW = buttonIcon->GetWidth(key, BUTTON_SIZE);

	float left = screenPos.x + slide;
	const float centerY = screenPos.y;

	// 全体の幅（アイコンの右端まで）
	const float totalW = PADDING + buttonW + TEXT_GAP + textW + TEXT_GAP + ICON_SIZE;

	// 画面の右端からはみ出すなら左に寄せる
	const float overRight = (left + totalW) - (Application::SCREEN_SIZE_X - SCREEN_MARGIN);
	if (overRight > 0.0f) { left -= overRight; }

	const Vector2 buttonPos(left + PADDING + buttonW * 0.5f, centerY);
	const float textX = left + PADDING + buttonW + TEXT_GAP;
	const float iconX = textX + textW + TEXT_GAP + ICON_SIZE * 0.5f;

	// 帯の右端（アイコンの中心から PILL_RIGHT だけずらす。マイナスで短くなる）
	const float pillRight = iconX + PILL_RIGHT;
	// ===== 帯 =====
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, GetAlpha() * PILL_ALPHA / ALPHA_MAX);
	const int r = static_cast<int>(PILL_HEIGHT * 0.5f);
	DrawRoundRect(
		static_cast<int>(left), static_cast<int>(centerY - PILL_HEIGHT * 0.5f),
		static_cast<int>(pillRight), static_cast<int>(centerY + PILL_HEIGHT * 0.5f),
		r, r, COLOR_PILL, TRUE
	);

	BeginBlend();

	// ===== ボタン =====
	if (isCool) {
		// 回復ゲージ（空の部分 → 溜まった部分）
		const float ringR = BUTTON_SIZE * 0.5f + COOL_RING_SPACE + COOL_THICKNESS * 0.5f;
		DrawRing(buttonPos, ringR, 1.0f, COLOR_COOL_BACK);
		DrawRing(buttonPos, ringR, 1.0f - coolRate, COLOR_COOL);

		// ボタンは暗くする
		SetDrawBright(COOL_BRIGHT, COOL_BRIGHT, COOL_BRIGHT);
	}
	buttonIcon->Draw(key, buttonPos.x, buttonPos.y, BUTTON_SIZE);
	SetDrawBright(255, 255, 255);

	// ===== テキスト =====
	if (font != -1) {
		DrawStringFToHandle(
			textX, centerY - FONT_SIZE * 0.5f,
			text, isCool ? COLOR_TEXT_COOL : COLOR_TEXT, font, COLOR_TEXT_EDGE
		);
	}

	// ===== プレイヤーアイコン =====
	if (iconImage != -1) {
		const float half = ICON_SIZE * 0.5f;
		DrawExtendGraphF(iconX - half, centerY - half, iconX + half, centerY + half, iconImage, TRUE);
	}

	EndBlend();
}

void SkillPromptUi::SubRelease(void)
{
	if (iconImage != -1) {
		DeleteGraph(iconImage);
		iconImage = -1;
	}
	if (font != -1) {
		DeleteFontToHandle(font);
		font = -1;
	}
}

void SkillPromptUi::UpdateMode(void)
{
	const MODE prevMode = mode;

	if (player->IsGliding()) {
		// 空中：ストーム
		mode = MODE::Storm;
		coolRate = std::clamp(player->GetStormCoolRate(), 0.0f, 1.0f);
	}
	else if (player->IsGroundFree()) {
		// 地上：スカイライズ
		mode = MODE::SkyRise;
		coolRate = player->IsSkyRiseReady() ? 0.0f : 1.0f - player->GetSkyRiseChargeRate();
	}
	else {
		mode = MODE::None;
	}

	if (mode == MODE::None) {
		Hide();
		return;
	}

	// 別のプロンプトに切り替わった、または出てきた瞬間は横からスライドさせる
	if (mode != prevMode) { slide = SLIDE_DIST; }

	drawMode = mode;
	Show();
}

void SkillPromptUi::UpdateScreenPos(void)
{
	// プレイヤーの頭あたりをスクリーン座標に変換
	const Vector3 worldPos = player->GetTrans().pos + HEAD_OFFSET;

	isOnScreen = WorldToScreen(worldPos, screenPos);

	// 画面上で横にずらす
	if (isOnScreen) { screenPos += SCREEN_OFFSET; }
}

void SkillPromptUi::DrawRing(const Vector2& center, float radius, float rate, unsigned int color)const
{
	if (rate <= 0.0f) { return; }
	rate = (std::min)(rate, 1.0f);

	const float inner = radius - COOL_THICKNESS * 0.5f;
	const float outer = radius + COOL_THICKNESS * 0.5f;

	// 真上から時計回り
	const float start = -DX_PI_F * 0.5f;
	const float end = start + DX_TWO_PI_F * rate;
	const float step = DX_TWO_PI_F / DIVISION;

	for (float a0 = start; a0 < end; a0 += step) {

		const float a1 = (std::min)(a0 + step, end);

		const float c0 = cosf(a0), s0 = sinf(a0);
		const float c1 = cosf(a1), s1 = sinf(a1);

		DrawQuadrangleAA(
			center.x + c0 * outer, center.y + s0 * outer,
			center.x + c1 * outer, center.y + s1 * outer,
			center.x + c1 * inner, center.y + s1 * inner,
			center.x + c0 * inner, center.y + s0 * inner,
			color, TRUE
		);
	}
}
