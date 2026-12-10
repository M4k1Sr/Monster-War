#include "HintUi.h"

#include <DxLib.h>
#include <algorithm>
#include <initializer_list>

#include "../../../Application/Application.h"
#include "../../../Manager/Pause/PauseState.h"

#include "ButtonIcon.h"

HintUi::HintUi(std::shared_ptr<ButtonIcon> buttonIcon) :
	UiBase(),
	buttonIcon(buttonIcon),
	hints(),
	current(-1),
	isOpen(false),
	page(0),
	openFrame(0),
	slide(0.0f),
	isPauseRequested(false),
	titleFont(-1),
	bodyFont(-1),
	footerFont(-1)
{
	titleFont = CreateFontToHandle(FONT_NAME, TITLE_SIZE, -1, DX_FONTTYPE_ANTIALIASING_4X4);
	bodyFont = CreateFontToHandle(FONT_NAME, BODY_SIZE, -1, DX_FONTTYPE_ANTIALIASING_EDGE_4X4, -1, 1);
	footerFont = CreateFontToHandle(FONT_NAME, FOOTER_SIZE, -1, DX_FONTTYPE_ANTIALIASING_EDGE_4X4, -1, 1);
}

void HintUi::AddHint(HINT_ID id, const std::string& title, const std::vector<PAGE>& pages, std::function<bool()> condition)
{
	HINT hint;
	hint.id = id;
	hint.title = title;
	hint.pages = pages;
	hint.condition = condition;

	// 画像はここでまとめて読み込む
	for (const PAGE& p : pages) {
		hint.images.push_back(p.imagePath.empty() ? -1 : LoadGraph(p.imagePath.c_str()));
	}

	hints.push_back(hint);
}

void HintUi::SubInit(void)
{
	current = -1;
	isOpen = false;
	page = 0;
	openFrame = 0;
	slide = 0.0f;

	// 前のシーンでポーズが残っていたら困るので、念のため解除
	ReleasePause();

	SetAlphaImmediate(0);
}

void HintUi::SubUpdate(void)
{
	// 下から上がってくる動き
	slide += (0.0f - slide) * SLIDE_RATE;

	if (IsOpen()) {
		openFrame++;
		UpdateInput();
		return;
	}

	CheckOpen();
}

void HintUi::SubDraw(void)
{
	if (!IsVisible() || current < 0) { return; }

	const HINT& hint = hints[current];
	const PAGE& pageData = hint.pages[page];

	// ===== 背景を暗くする =====
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, GetAlpha() * DIM_ALPHA / ALPHA_MAX);
	DrawBox(0, 0, Application::SCREEN_SIZE_X, Application::SCREEN_SIZE_Y, 0x000000, TRUE);

	// ウィンドウの左上（画面の中央に置く）
	const float left = Application::SCREEN_SIZE_X_HALF - PANEL_W * 0.5f;
	const float top = Application::SCREEN_SIZE_Y_HALF - PANEL_H * 0.5f + slide;

	DrawPanel(left, top);

	BeginBlend();

	DrawTitle(left, top, hint.title);
	DrawBody(left, top, pageData);
	DrawImage(left, top, hint.images[page]);
	DrawFooter(left, top, static_cast<int>(hint.pages.size()));

	EndBlend();
}

void HintUi::SubRelease(void)
{
	ReleasePause();

	for (HINT& hint : hints) {
		for (int& image : hint.images) {
			if (image != -1) { DeleteGraph(image); image = -1; }
		}
	}

	if (titleFont != -1) { DeleteFontToHandle(titleFont); titleFont = -1; }
	if (bodyFont != -1) { DeleteFontToHandle(bodyFont); bodyFont = -1; }
	if (footerFont != -1) { DeleteFontToHandle(footerFont); footerFont = -1; }
}

void HintUi::CheckOpen(void)
{
	for (int i = 0; i < static_cast<int>(hints.size()); i++) {

		HINT& hint = hints[i];

		// 見たことがあるものは出さない
		if (IsSeen(hint.id)) { continue; }

		// 条件を満たしたら開く（登録順に優先）
		if (hint.condition && hint.condition()) {
			Open(i);
			return;
		}
	}
}

void HintUi::UpdateInput(void)
{
	// 開いた直後は受け付けない（開くきっかけになったボタンで閉じないように）
	if (openFrame < INPUT_WAIT_FRAME) { return; }

	InputManager& input = Input::GetIns();
	const int pageNum = static_cast<int>(hints[current].pages.size());

	// キャンセル：すぐ閉じる
	if (input.GetInfo(KEY_TYPE::Cancel).down) {
		Close();
		return;
	}

	// 決定：次のページへ。最後のページなら閉じる
	if (input.GetInfo(KEY_TYPE::Enter).down) {
		if (page + 1 < pageNum) { page++; }
		else { Close(); }
		return;
	}

	// 左右でページをめくる
	if (input.GetInfo(KEY_TYPE::Left).down && page > 0) { page--; }
	if (input.GetInfo(KEY_TYPE::Right).down && page + 1 < pageNum) { page++; }
}

void HintUi::Open(int index)
{
	current = index;
	isOpen = true;
	page = 0;
	openFrame = 0;
	slide = SLIDE_DIST;

	// 見たことにする（途中で閉じても、もう出さない）
	isSeen[static_cast<int>(hints[index].id)] = true;

	RequestPause();
	Show();
}

void HintUi::Close(void)
{
	// フェードアウト中も中身を描きたいので current は残しておき、isOpen だけ下ろす
	isOpen = false;

	Hide();
	ReleasePause();
}

void HintUi::RequestPause(void)
{
	if (isPauseRequested) { return; }
	PauseState::Request();
	isPauseRequested = true;
}

void HintUi::ReleasePause(void)
{
	if (!isPauseRequested) { return; }
	PauseState::Release();
	isPauseRequested = false;
}

#pragma region 描画の部品

void HintUi::DrawPanel(float left, float top)const
{
	const float right = left + PANEL_W;
	const float bottom = top + PANEL_H;

	// 背景（少し透ける）
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, GetAlpha() * PANEL_ALPHA / ALPHA_MAX);
	DrawBoxAA(left, top, right, bottom, COLOR_PANEL, TRUE);

	BeginBlend();

	// 外枠と内枠（二重線）
	DrawBoxAA(left, top, right, bottom, COLOR_FRAME_OUT, FALSE, 2.0f);
	DrawBoxAA(left + 6.0f, top + 6.0f, right - 6.0f, bottom - 6.0f, COLOR_FRAME_IN, FALSE, 1.0f);

	// 四隅の飾り（L字）
	const float c = 14.0f;
	const float corners[4][4] = {
		{ left,  top,     1.0f,  1.0f },
		{ right, top,    -1.0f,  1.0f },
		{ left,  bottom,  1.0f, -1.0f },
		{ right, bottom, -1.0f, -1.0f },
	};
	for (const auto& k : corners) {
		DrawLineAA(k[0], k[1], k[0] + c * k[2], k[1], COLOR_TITLE_FRAME, 3.0f);
		DrawLineAA(k[0], k[1], k[0], k[1] + c * k[3], COLOR_TITLE_FRAME, 3.0f);
	}
}

void HintUi::DrawTitle(float left, float top, const std::string& title)const
{
	// タイトルの帯（ウィンドウの上の辺にまたがる）
	const float cx = left + PANEL_W * 0.5f;
	const float x1 = cx - TITLE_W * 0.5f;
	const float x2 = cx + TITLE_W * 0.5f;
	const float y1 = top - TITLE_H * 0.5f;
	const float y2 = top + TITLE_H * 0.5f;

	DrawBoxAA(x1, y1, x2, y2, COLOR_TITLE_BACK, TRUE);
	DrawBoxAA(x1, y1, x2, y2, COLOR_TITLE_FRAME, FALSE, 2.0f);

	// 両端のひし形の飾り
	const float d = TITLE_H * 0.35f;
	for (float x : { x1, x2 }) {
		DrawQuadrangleAA(x, top - d, x + d, top, x, top + d, x - d, top, COLOR_TITLE_FRAME, TRUE);
	}

	// 文字（中央ぞろえ）
	if (titleFont != -1) {
		const float w = TextWidth(title, titleFont);
		DrawStringFToHandle(cx - w * 0.5f, top - TITLE_SIZE * 0.5f, title.c_str(), COLOR_TEXT, titleFont);
	}
}

void HintUi::DrawBody(float left, float top, const PAGE& pageData)const
{
	const float x = left + TEXT_X;
	float y = top + TEXT_Y;

	for (const std::string& line : pageData.lines) {

		// 文字（行の高さの中で上下中央）
		if (!line.empty()) {
			DrawLineWithHighlight(x, y + (LINE_H - BODY_SIZE) * 0.5f, line);
		}

		// 行の区切り線（点線）
		const float lineY = y + LINE_H;
		for (float dx = 0.0f; dx < TEXT_W; dx += 6.0f) {
			DrawLineAA(x + dx, lineY, x + (std::min)(dx + 3.0f, TEXT_W), lineY, COLOR_LINE, 1.0f);
		}

		y += LINE_H;
	}

	// 操作の説明（[ボタン] 説明）
	if (pageData.key != KEY_TYPE::None) {

		const float keyY = y + LINE_H * 0.5f + 10.0f;
		const float buttonW = buttonIcon->Draw(
			pageData.key,
			x + buttonIcon->GetWidth(pageData.key, KEY_BUTTON_SIZE) * 0.5f,
			keyY, KEY_BUTTON_SIZE
		);

		if (bodyFont != -1 && !pageData.keyText.empty()) {
			DrawStringFToHandle(
				x + buttonW + 10.0f, keyY - BODY_SIZE * 0.5f,
				pageData.keyText.c_str(), COLOR_EMPHASIS, bodyFont, COLOR_TEXT_EDGE
			);
		}
	}
}

void HintUi::DrawImage(float left, float top, int image)const
{
	const float x1 = left + IMAGE_X;
	const float y1 = top + IMAGE_Y;
	const float x2 = x1 + IMAGE_W;
	const float y2 = y1 + IMAGE_H;

	// 背景
	DrawBoxAA(x1, y1, x2, y2, COLOR_IMAGE_BACK, TRUE);

	if (image != -1) {

		// 縦横比を保ったまま枠に収める
		int w = 0, h = 0;
		GetGraphSize(image, &w, &h);

		if (w > 0 && h > 0) {
			const float scale = (std::min)(IMAGE_W / w, IMAGE_H / h);
			const float dw = w * scale;
			const float dh = h * scale;
			const float cx = (x1 + x2) * 0.5f;
			const float cy = (y1 + y2) * 0.5f;

			DrawExtendGraphF(cx - dw * 0.5f, cy - dh * 0.5f, cx + dw * 0.5f, cy + dh * 0.5f, image, TRUE);
		}
	}
	else if (footerFont != -1) {
		// 画像がないときの仮表示
		const std::string noImage = "NO IMAGE";
		const float w = TextWidth(noImage, footerFont);
		DrawStringFToHandle((x1 + x2) * 0.5f - w * 0.5f, (y1 + y2) * 0.5f - FOOTER_SIZE * 0.5f,
			noImage.c_str(), COLOR_ARROW_OFF, footerFont);
	}

	// 枠
	DrawBoxAA(x1, y1, x2, y2, COLOR_IMAGE_FRAME, FALSE, 2.0f);
}

void HintUi::DrawFooter(float left, float top, int pageNum)const
{
	const float cy = top + PANEL_H - FOOTER_SPACE;
	const float cx = left + PANEL_W * 0.5f;

	// ===== ページ番号（◀ 1 / 2 ▶） =====
	if (footerFont != -1) {

		const std::string num = std::to_string(page + 1) + " / " + std::to_string(pageNum);
		const float w = TextWidth(num, footerFont);
		DrawStringFToHandle(cx - w * 0.5f, cy - FOOTER_SIZE * 0.5f, num.c_str(), COLOR_TEXT, footerFont, COLOR_TEXT_EDGE);

		// 左右の三角（めくれる方向だけ明るく）
		const float ax = w * 0.5f + 18.0f;
		const float s = 8.0f;
		const unsigned int leftColor = (page > 0) ? COLOR_ARROW_ON : COLOR_ARROW_OFF;
		const unsigned int rightColor = (page + 1 < pageNum) ? COLOR_ARROW_ON : COLOR_ARROW_OFF;

		DrawTriangleAA(cx - ax - s, cy, cx - ax + s, cy - s, cx - ax + s, cy + s, leftColor, TRUE);
		DrawTriangleAA(cx + ax + s, cy, cx + ax - s, cy - s, cx + ax - s, cy + s, rightColor, TRUE);
	}

	// ===== 右下のボタン（[決定] 次へ / 閉じる　[キャンセル] 閉じる） =====
	if (footerFont != -1) {

		const bool isLast = (page + 1 >= pageNum);
		const std::string enterText = isLast ? "閉じる" : "次へ";
		const std::string cancelText = "閉じる";

		// 右端から左へ並べる
		float x = left + PANEL_W - 40.0f;

		// 最後のページは決定で閉じるので、キャンセルの表示は省く
		if (!isLast) {
			x -= TextWidth(cancelText, footerFont);
			DrawStringFToHandle(x, cy - FOOTER_SIZE * 0.5f, cancelText.c_str(), COLOR_TEXT, footerFont, COLOR_TEXT_EDGE);
			const float bw = buttonIcon->GetWidth(KEY_TYPE::Cancel, BUTTON_SIZE);
			x -= 6.0f + bw;
			buttonIcon->Draw(KEY_TYPE::Cancel, x + bw * 0.5f, cy, BUTTON_SIZE);
			x -= 24.0f;
		}

		x -= TextWidth(enterText, footerFont);
		DrawStringFToHandle(x, cy - FOOTER_SIZE * 0.5f, enterText.c_str(), COLOR_TEXT, footerFont, COLOR_TEXT_EDGE);
		const float bw = buttonIcon->GetWidth(KEY_TYPE::Enter, BUTTON_SIZE);
		x -= 6.0f + bw;
		buttonIcon->Draw(KEY_TYPE::Enter, x + bw * 0.5f, cy, BUTTON_SIZE);
	}
}

void HintUi::DrawLineWithHighlight(float x, float y, const std::string& line)const
{
	if (bodyFont == -1) { return; }

	// * で区切って、交互に通常色・強調色で描く
	bool isHighlight = false;
	std::string part;

	auto flush = [&]() {
		if (part.empty()) { return; }
		DrawStringFToHandle(x, y, part.c_str(), isHighlight ? COLOR_EMPHASIS : COLOR_TEXT, bodyFont, COLOR_TEXT_EDGE);
		x += TextWidth(part, bodyFont);
		part.clear();
	};

	for (char ch : line) {
		if (ch == HIGHLIGHT_MARK) {
			flush();
			isHighlight = !isHighlight;
			continue;
		}
		part += ch;
	}
	flush();
}

float HintUi::TextWidth(const std::string& text, int font)const
{
	if (font == -1 || text.empty()) { return 0.0f; }
	return static_cast<float>(GetDrawStringWidthToHandle(text.c_str(), static_cast<int>(text.size()), font));
}

#pragma endregion
