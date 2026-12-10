#include "BottomGuideUi.h"

#include <DxLib.h>
#include <cstring>

#include "../../../Application/Application.h"
#include "../../Player/Player.h"

#include "ButtonIcon.h"

BottomGuideUi::BottomGuideUi(const Player& player, std::shared_ptr<ButtonIcon> buttonIcon) :
	UiBase(),
	player(&player),
	buttonIcon(buttonIcon),
	font(-1),
	items()
{
	// FontManager で登録済みのフォントを使う
	font = CreateFontToHandle("DelaSukoGothicOne", FONT_SIZE, -1, DX_FONTTYPE_ANTIALIASING_EDGE_4X4, -1, 2);

	// 滑空中のガイド（増やすときはここに足す）
	items.push_back({ KEY_TYPE::PlayerBow, "弓を構える" });
	items.push_back({ KEY_TYPE::PlayerSkyRise, "パラセールを閉じる" });
}

void BottomGuideUi::SubInit(void)
{
	// 最初は隠しておく
	SetAlphaImmediate(0);
}

void BottomGuideUi::SubUpdate(void)
{
	if (player == nullptr) { return; }

	// 滑空中だけ出す
	if (player->IsGliding()) { Show(); }
	else { Hide(); }
}

void BottomGuideUi::SubDraw(void)
{
	if (!IsVisible() || items.empty()) { return; }

	const float centerY = Application::SCREEN_SIZE_Y - BOTTOM_SPACE;

	// ===== 全体の幅を求める（帯の長さに使う） =====
	float totalW = 0.0f;
	for (size_t i = 0; i < items.size(); i++) {
		totalW += TextWidth(items[i].text) + TEXT_GAP + buttonIcon->GetWidth(items[i].key, BUTTON_SIZE);
		if (i + 1 < items.size()) { totalW += ITEM_GAP; }
	}

	// ===== 帯 =====
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, GetAlpha() * BAND_ALPHA / ALPHA_MAX);
	DrawBoxAA(
		START_X - BAND_PADDING, centerY - BAND_HEIGHT * 0.5f,
		START_X + totalW + BAND_PADDING, centerY + BAND_HEIGHT * 0.5f,
		COLOR_BAND, TRUE
	);

	BeginBlend();

	// ===== テキスト → ボタン の順に並べる =====
	float x = START_X;
	for (const ITEM& item : items) {

		// テキスト
		if (font != -1) {
			DrawStringFToHandle(x, centerY - FONT_SIZE * 0.5f, item.text, COLOR_TEXT, font, COLOR_TEXT_EDGE);
		}
		x += TextWidth(item.text) + TEXT_GAP;

		// ボタン
		const float buttonW = buttonIcon->GetWidth(item.key, BUTTON_SIZE);
		buttonIcon->Draw(item.key, x + buttonW * 0.5f, centerY, BUTTON_SIZE);
		x += buttonW + ITEM_GAP;
	}

	EndBlend();
}

void BottomGuideUi::SubRelease(void)
{
	if (font != -1) {
		DeleteFontToHandle(font);
		font = -1;
	}
}

float BottomGuideUi::TextWidth(const char* text)const
{
	if (font == -1) { return 0.0f; }
	return static_cast<float>(GetDrawStringWidthToHandle(text, static_cast<int>(std::strlen(text)), font));
}
