#include "GameOverScene.h"

#include <cmath>
#include <cstring>

#include "../../Utility/Utility.h"

#include "../../Application/Application.h"

#include "../../Manager/Input/InputManager.h"
#include "../../Manager/Sound/SoundManager.h"
#include "../../Manager/Font/FontManager.h"

#include "../SceneManager.h"

namespace
{
	// 選択肢の文字（文字化け防止のため英語にしている）
	const char* MENU_TEXT[] =
	{
		"CONTINUE",
		"TITLE",
	};
}

GameOverScene::GameOverScene() : SceneBase(),
	phase(PHASE::Darken),
	phaseFrame(0),
	totalFrame(0),
	selectIndex(0),
	titleFont(-1),
	menuFont(-1)
{
}

void GameOverScene::SubPostLoad(void)
{
	// 音楽のシーン切り替え
	Snd::GetIns().ChangeScene("GameOver");

	// 「GAME OVER」用の大きいフォントを作る（縁取り付き）
	titleFont = CreateFontToHandle(nullptr, TITLE_FONT_SIZE, 6, DX_FONTTYPE_ANTIALIASING_EDGE_8X8, -1, 3);

	// 選択肢は既存のフォントを使う
	menuFont = Font::GetIns().GetFont(FontKinds::Marumiya40);
}

void GameOverScene::SubPostUpdate(void)
{
	phaseFrame++;
	totalFrame++;

	// 演出中に決定キーを押したら、演出を飛ばして選択肢を出す
	const bool skip = Input::GetIns().GetInfo(KEY_TYPE::Enter).down;

	switch (phase) {

	case PHASE::Darken: {
		if (skip) { ChangePhase(PHASE::Select); break; }
		if (phaseFrame >= DARKEN_FRAME) { ChangePhase(PHASE::Text); }
		break;
	}

	case PHASE::Text: {
		if (skip) { ChangePhase(PHASE::Select); break; }
		if (phaseFrame >= TEXT_FRAME) { ChangePhase(PHASE::Select); }
		break;
	}

	case PHASE::Select: { UpdateSelect(); break; }

	case PHASE::Decided:
	default: { break; }
	}
}

void GameOverScene::SubUiDraw(void)
{
	const int centerY = App::SCREEN_SIZE_Y_HALF;

#pragma region 暗幕

	// Darken中はだんだん濃く、それ以降は最大の濃さのまま
	const float darkRate = (phase == PHASE::Darken) ? Rate(phaseFrame, DARKEN_FRAME) : 1.0f;

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, (int)(DARKEN_ALPHA_MAX * darkRate));
	DrawBox(0, 0, App::SCREEN_SIZE_X, App::SCREEN_SIZE_Y, GetColor(0, 0, 0), true);

#pragma endregion

#pragma region GAME OVER の文字

	if (phase != PHASE::Darken) {

		// Text中は0→1、それ以降は1のまま
		const float textRate = (phase == PHASE::Text) ? Rate(phaseFrame, TEXT_FRAME) : 1.0f;

		// 最初は速く、最後はゆっくり止まる動き（EaseOutCubic）
		const float ease = 1.0f - std::pow(1.0f - textRate, 3.0f);

		// 下から浮き上がりながら濃くなる
		const int y = centerY + TITLE_OFFSET_Y + (int)(TEXT_RISE * (1.0f - ease));

		SetDrawBlendMode(DX_BLENDMODE_ALPHA, (int)(255 * ease));
		DrawStringCenter(y, "GAME OVER", GetColor(210, 40, 40), titleFont);
	}

#pragma endregion

#pragma region 選択肢

	if (phase == PHASE::Select || phase == PHASE::Decided) {

		for (int i = 0; i < (int)MENU::Max; i++) {

			const int y = centerY + MENU_OFFSET_Y + MENU_SPACE_Y * i;

			if (i == selectIndex) {

				// 選択中はsinで明るさを揺らす（105〜255）
				const float wave = std::sin(totalFrame * DX_PI_F * 2.0f / BLINK_PERIOD);
				const int alpha = (phase == PHASE::Decided) ? 255 : (int)(180 + 75 * wave);

				SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);

				// カーソル付きで描く
				char buf[64];
				sprintf_s(buf, "> %s <", MENU_TEXT[i]);
				DrawStringCenter(y, buf, GetColor(255, 255, 255), menuFont);
			}
			else {
				SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
				DrawStringCenter(y, MENU_TEXT[i], GetColor(120, 120, 120), menuFont);
			}
		}
	}

#pragma endregion

	// ブレンドモードを必ず元に戻す
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void GameOverScene::SubPostRelease(void)
{
	// 自分で作ったフォントだけ消す（menuFontはFontManagerの物なので消さない）
	if (titleFont >= 0) {
		DeleteFontToHandle(titleFont);
		titleFont = -1;
	}
}

void GameOverScene::ChangePhase(PHASE next)
{
	phase = next;
	phaseFrame = 0;
}

void GameOverScene::UpdateSelect(void)
{
	InputManager& input = Input::GetIns();

	const int max = (int)MENU::Max;

	// 上下で選択（端まで行ったら反対側にループ）
	if (input.GetInfo(KEY_TYPE::Up).down) { selectIndex = (selectIndex + max - 1) % max; }
	if (input.GetInfo(KEY_TYPE::Down).down) { selectIndex = (selectIndex + 1) % max; }

	// 決定
	if (input.GetInfo(KEY_TYPE::Enter).down) { Decide(); }
}

void GameOverScene::Decide(void)
{
	SceneManager& sceneMng = SceneManager::GetIns();

	// フェード中などで遷移を受け付けない間は、決定しないで待つ
	if (sceneMng.IsTransition()) { return; }

	switch ((MENU)selectIndex) {

		// ゲームシーンを作り直して最初から（スタックごと捨てる）
	case MENU::Continue: { sceneMng.JumpSceneFade(SCENE_ID::Game); break; }

		// タイトルへ（スタックごと捨てる）
	case MENU::Title: { sceneMng.JumpSceneFade(SCENE_ID::Title); break; }

	default: { return; }
	}

	ChangePhase(PHASE::Decided);
}

void GameOverScene::DrawStringCenter(int y, const char* str, unsigned int color, int fontHandle, unsigned int edgeColor)
{
	// 文字列の横幅を測って、画面中央に置く
	const int width = GetDrawStringWidthToHandle(str, (int)std::strlen(str), fontHandle);

	DrawStringToHandle(App::SCREEN_SIZE_X_HALF - width / 2, y, str, color, fontHandle, edgeColor);
}

float GameOverScene::Rate(int frame, int max)const
{
	if (max <= 0) { return 1.0f; }

	float rate = (float)frame / (float)max;

	if (rate < 0.0f) { rate = 0.0f; }
	if (rate > 1.0f) { rate = 1.0f; }

	return rate;
}
