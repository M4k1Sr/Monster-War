#include "GameClearScene.h"

#include <cmath>
#include <cstring>

#include "../../Utility/Utility.h"

#include "../../Application/Application.h"

#include "../../Manager/Input/InputManager.h"
#include "../../Manager/Sound/SoundManager.h"
#include "../../Manager/Font/FontManager.h"

#include "../SceneManager.h"

GameClearScene::GameClearScene() : SceneBase(),
	phase(PHASE::Title),
	phaseFrame(0),
	totalFrame(0),
	titleFont(-1),
	messageFont(-1),
	snows()
{
}

void GameClearScene::SubPostLoad(void)
{
	// 音楽のシーン切り替え
	Snd::GetIns().ChangeScene("GameClear");

	// 「GAME CLEAR」用の大きいフォントを作る（縁取り付き）
	titleFont = CreateFontToHandle(nullptr, TITLE_FONT_SIZE, 6, DX_FONTTYPE_ANTIALIASING_EDGE_8X8, -1, 3);

	// その他の文字は既存のフォントを使う
	messageFont = Font::GetIns().GetFont(FontKinds::Marumiya40);

	// 雪を画面全体にばらまいておく（最初から降っている状態にする）
	snows.resize(SNOW_NUM);
	for (Snow& snow : snows) { ResetSnow(snow, true); }
}

void GameClearScene::SubPostUpdate(void)
{
	phaseFrame++;
	totalFrame++;

	UpdateSnow();

	const bool enter = Input::GetIns().GetInfo(KEY_TYPE::Enter).down;

	switch (phase) {

	case PHASE::Title: {
		// 演出中に決定キーを押したら、演出を飛ばす
		if (enter) { ChangePhase(PHASE::Wait); break; }
		if (phaseFrame >= TITLE_FRAME) { ChangePhase(PHASE::Message); }
		break;
	}

	case PHASE::Message: {
		if (enter) { ChangePhase(PHASE::Wait); break; }
		if (phaseFrame >= MESSAGE_FRAME) { ChangePhase(PHASE::Wait); }
		break;
	}

	case PHASE::Wait: {
		const bool end = Input::GetIns().GetInfo(KEY_TYPE::End).down;

		// フェード中などで遷移を受け付けない間は待つ
		if ((enter || end) && !SceneManager::GetIns().IsTransition()) {
			SceneManager::GetIns().ChangeSceneFade(SCENE_ID::Title);
			ChangePhase(PHASE::Decided);
		}
		break;
	}

	case PHASE::Decided:
	default: { break; }
	}
}

void GameClearScene::SubUiDraw(void)
{
	const int centerY = App::SCREEN_SIZE_Y_HALF;

	// 背景（氷のボスに合わせた、暗い青）
	DrawBox(0, 0, App::SCREEN_SIZE_X, App::SCREEN_SIZE_Y, GetColor(10, 20, 45), true);

	// 雪
	DrawSnow();

#pragma region 文字

	// 段階ごとに、それぞれの文字がどこまで出ているか（0.0〜1.0）を決める
	float titleRate = 1.0f;
	float messageRate = 1.0f;
	bool isShowPress = true;

	switch (phase) {

	case PHASE::Title: {
		titleRate = Rate(phaseFrame, TITLE_FRAME);
		messageRate = 0.0f;
		isShowPress = false;
		break;
	}

	case PHASE::Message: {
		messageRate = Rate(phaseFrame, MESSAGE_FRAME);
		isShowPress = false;
		break;
	}

	default: { break; }
	}

	DrawRiseText(centerY + TITLE_OFFSET_Y, titleRate, "GAME CLEAR", GetColor(255, 215, 90), titleFont);
	DrawRiseText(centerY + MESSAGE_OFFSET_Y, messageRate, "THANK YOU FOR PLAYING", GetColor(230, 240, 255), messageFont);

	if (isShowPress) {

		// sinで明るさを揺らして点滅させる（決定後は点きっぱなし）
		const float wave = std::sin(totalFrame * DX_PI_F * 2.0f / BLINK_PERIOD);
		const int alpha = (phase == PHASE::Decided) ? 255 : (int)(150 + 105 * wave);

		SetDrawBlendMode(DX_BLENDMODE_ALPHA, alpha);
		DrawStringCenter(centerY + PRESS_OFFSET_Y, "PRESS ENTER", GetColor(255, 255, 255), messageFont);
	}

#pragma endregion

	// ブレンドモードを必ず元に戻す
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

void GameClearScene::SubPostRelease(void)
{
	// 自分で作ったフォントだけ消す（messageFontはFontManagerの物なので消さない）
	if (titleFont >= 0) {
		DeleteFontToHandle(titleFont);
		titleFont = -1;
	}

	snows.clear();
}

void GameClearScene::ChangePhase(PHASE next)
{
	phase = next;
	phaseFrame = 0;
}

#pragma region 雪

void GameClearScene::ResetSnow(Snow& snow, bool isRandomY)
{
	snow.x = (float)GetRand(App::SCREEN_SIZE_X);

	// 最初は画面全体に、それ以降は画面の少し上から出す
	snow.y = isRandomY ? (float)GetRand(App::SCREEN_SIZE_Y) : -10.0f;

	// 大きい粒ほど速く落ちるようにすると、奥行きっぽく見える
	snow.radius = 1.5f + (float)GetRand(30) / 10.0f;	// 1.5〜4.5
	snow.speed = 0.4f + snow.radius * 0.35f;

	snow.swayPhase = (float)GetRand(628) / 100.0f;		// 0〜2π
}

void GameClearScene::UpdateSnow(void)
{
	for (Snow& snow : snows) {

		snow.y += snow.speed;

		// sinで少し左右に揺らす
		snow.x += std::sin(totalFrame * 0.02f + snow.swayPhase) * 0.3f;

		// 画面の下まで落ちたら、上から降らせ直す
		if (snow.y > App::SCREEN_SIZE_Y + 10.0f) { ResetSnow(snow, false); }
	}
}

void GameClearScene::DrawSnow(void)
{
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 180);

	for (const Snow& snow : snows) {
		DrawCircleAA(snow.x, snow.y, snow.radius, 16, GetColor(255, 255, 255), true);
	}

	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
}

#pragma endregion

void GameClearScene::DrawRiseText(int baseY, float rate, const char* str, unsigned int color, int fontHandle)
{
	// まだ出ていない文字は描かない
	if (rate <= 0.0f) { return; }

	// 最初は速く、最後はゆっくり止まる動き（EaseOutCubic）
	const float ease = 1.0f - std::pow(1.0f - rate, 3.0f);

	// 下から浮き上がりながら濃くなる
	const int y = baseY + (int)(TEXT_RISE * (1.0f - ease));

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, (int)(255 * ease));
	DrawStringCenter(y, str, color, fontHandle);
}

void GameClearScene::DrawStringCenter(int y, const char* str, unsigned int color, int fontHandle, unsigned int edgeColor)
{
	// 文字列の横幅を測って、画面中央に置く
	const int width = GetDrawStringWidthToHandle(str, (int)std::strlen(str), fontHandle);

	DrawStringToHandle(App::SCREEN_SIZE_X_HALF - width / 2, y, str, color, fontHandle, edgeColor);
}

float GameClearScene::Rate(int frame, int max)const
{
	if (max <= 0) { return 1.0f; }

	float rate = (float)frame / (float)max;

	if (rate < 0.0f) { rate = 0.0f; }
	if (rate > 1.0f) { rate = 1.0f; }

	return rate;
}
