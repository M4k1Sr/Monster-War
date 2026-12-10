#include "PlayerHpUi.h"

#include <DxLib.h>
#include <algorithm>

#include "../../Player/Player.h"

PlayerHpUi::PlayerHpUi(const Player& player) :
	UiBase(),
	player(&player),
	image(-1),
	imageW(0),
	imageH(0),
	hp(0),
	flashFromHp(0),
	flashCounter(0)
{
	image = LoadGraph(IMAGE_PATH);
	if (image != -1) { GetGraphSize(image, &imageW, &imageH); }
}

void PlayerHpUi::SubInit(void)
{
	hp = player->GetHp();
	flashFromHp = hp;
	flashCounter = 0;

	// HPは常に表示
	SetAlphaImmediate(ALPHA_MAX);
}

void PlayerHpUi::SubUpdate(void)
{
	if (player == nullptr) { return; }

	const int nowHp = player->GetHp();

	// 減ったら、減る前のHPから点滅させる
	if (nowHp < hp) {
		// 点滅中にさらに減ったときは、最初の上端を残す
		if (flashCounter <= 0) { flashFromHp = hp; }
		flashCounter = FLASH_FRAME;
	}
	// 回復したら点滅は終わり
	else if (nowHp > hp) {
		flashCounter = 0;
	}

	hp = nowHp;

	if (flashCounter > 0) { flashCounter--; }
}

void PlayerHpUi::SubDraw(void)
{
	if (!IsVisible() || image == -1 || imageW <= 0) { return; }

	BeginBlend();

	// ハートの数（端数があれば1つ増やす）
	const int heartNum = (player->GetHpMax() + HP_PER_HEART - 1) / HP_PER_HEART;

	// 点滅中で、今は光らせるタイミングか
	const bool isFlashOn = (flashCounter > 0) && ((flashCounter / FLASH_INTERVAL) % 2 == 0);

	for (int i = 0; i < heartNum; i++) {

		// 並べる位置
		const int col = i % HEARTS_PER_ROW;
		const int row = i / HEARTS_PER_ROW;
		const float x = START_POS.x + col * (HEART_SIZE + HEART_SPACE);
		const float y = START_POS.y + row * (HEART_SIZE + HEART_SPACE);

		// 空のハート（暗くして一周分）
		SetDrawBright(EMPTY_BRIGHT, EMPTY_BRIGHT, EMPTY_BRIGHT);
		DrawHeartPart(x, y, 0.0f, 1.0f);
		SetDrawBright(255, 255, 255);

		// 残っている部分
		const float rate = HeartRate(hp, i);
		DrawHeartPart(x, y, 0.0f, rate);

		// 減った部分（点滅）
		if (isFlashOn) {
			const float fromRate = HeartRate(flashFromHp, i);
			if (fromRate > rate) {
				// 加算で白っぽく光らせる
				SetDrawBlendMode(DX_BLENDMODE_ADD, GetAlpha());
				DrawHeartPart(x, y, rate, fromRate);
				BeginBlend();
			}
		}
	}

	EndBlend();
}

void PlayerHpUi::SubRelease(void)
{
	if (image != -1) {
		DeleteGraph(image);
		image = -1;
	}
}

void PlayerHpUi::DrawHeartPart(float x, float y, float fromRate, float toRate)const
{
	fromRate = std::clamp(fromRate, 0.0f, 1.0f);
	toRate = std::clamp(toRate, 0.0f, 1.0f);
	if (toRate <= fromRate) { return; }

	// 元画像の切り出し範囲
	const int srcX = static_cast<int>(imageW * fromRate);
	const int srcW = static_cast<int>(imageW * toRate) - srcX;
	if (srcW <= 0) { return; }

	// 描く範囲
	const float x1 = x + HEART_SIZE * fromRate;
	const float x2 = x + HEART_SIZE * toRate;

	DrawRectExtendGraphF(x1, y, x2, y + HEART_SIZE, srcX, 0, srcW, imageH, image, TRUE);
}

float PlayerHpUi::HeartRate(int value, int index)const
{
	// このハートが受け持つHPの範囲：index * HP_PER_HEART 〜 (index + 1) * HP_PER_HEART
	const float rate = static_cast<float>(value - index * HP_PER_HEART) / HP_PER_HEART;
	return std::clamp(rate, 0.0f, 1.0f);
}
