#include "StaminaUi.h"

#include <DxLib.h>
#include <algorithm>
#include <cmath>

#include "../../Player/Player.h"

StaminaUi::StaminaUi(const Player& player) :
	UiBase(),
	player(&player),
	ratio(1.0f),
	reservedRatio(1.0f), 
	fullCounter(0),
	isTired(false),
	screenPos(),
	isOnScreen(false)
{
}

void StaminaUi::SubInit(void)
{
	ratio = 1.0f;
	reservedRatio = 1.0f;
	fullCounter = 0;
	isTired = false;
	isOnScreen = false;

	// 開始時は満タンなので隠しておく
	SetAlphaImmediate(0);
}

void StaminaUi::SubUpdate(void)
{
	if (player == nullptr) { return; }

	// スタミナの割合
	UpdateRatio();

	// 描画位置
	UpdateScreenPos();

	// 表示・非表示
	UpdateVisible();
}

void StaminaUi::SubDraw(void)
{
	// 透明、またはカメラの後ろなら描かない
	if (!IsVisible() || !isOnScreen) { return; }

	BeginBlend();

	// 空っぽの部分（一周分）
	DrawArc(1.0f, COLOR_BACK);

	// 予約分（ピンク）：残り＋予約の長さで描く
	DrawArc(reservedRatio, COLOR_RESERVED);

	// 残りのスタミナ（緑）：ピンクの上に重ねる
	DrawArc(ratio, isTired ? COLOR_TIRED : COLOR_NORMAL);

	EndBlend();
}

void StaminaUi::UpdateRatio(void)
{
	const float max = player->GetStaminaMax();

	// 0 除算防止
	if (max <= 0.0f) {
		ratio = reservedRatio = 0.0f;
		isTired = player->IsTired();
		return;
	}

	const float stamina = player->GetStamina();
	const float reserved = player->GetReservedStamina();

	// 残り（緑）
	ratio = std::clamp(stamina / max, 0.0f, 1.0f);

	// 残り＋予約分（ピンク）
	reservedRatio = std::clamp((stamina + reserved) / max, 0.0f, 1.0f);

	isTired = player->IsTired();
}

void StaminaUi::UpdateScreenPos(void)
{
	// プレイヤーの頭あたりをスクリーン座標に変換
	const Vector3 worldPos = player->GetTrans().pos + HEAD_OFFSET;

	isOnScreen = WorldToScreen(worldPos, screenPos);

	// 画面上で横にずらす
	if (isOnScreen) { screenPos += SCREEN_OFFSET; }
}

void StaminaUi::UpdateVisible(void)
{
	// 満タンで息切れもしていない状態が続いたら隠す
	if (ratio >= 1.0f && !isTired) {
		if (++fullCounter >= HIDE_WAIT_FRAME) {
			fullCounter = HIDE_WAIT_FRAME;
			Hide();
		}
		return;
	}

	// 減っている間は表示
	fullCounter = 0;
	Show();
}

void StaminaUi::DrawArc(float rate, unsigned int color)const
{
	if (rate <= 0.0f) { return; }
	rate = (std::min)(rate, 1.0f);

	// 線の内側と外側の半径
	const float inner = RADIUS - THICKNESS * 0.5f;
	const float outer = RADIUS + THICKNESS * 0.5f;

	// 真上から時計回り（スクリーン座標は y が下向きなので、角度を増やすと時計回りになる）
	const float start = -DX_PI_F * 0.5f;
	const float end = start + DX_TWO_PI_F * rate;
	const float step = DX_TWO_PI_F / DIVISION;

	for (float a0 = start; a0 < end; a0 += step) {

		// 最後の1区間は end で止める
		const float a1 = (std::min)(a0 + step, end);

		const float c0 = cosf(a0), s0 = sinf(a0);
		const float c1 = cosf(a1), s1 = sinf(a1);

		// 外側2点・内側2点で四角形を作って塗る
		DrawQuadrangleAA(
			screenPos.x + c0 * outer, screenPos.y + s0 * outer,
			screenPos.x + c1 * outer, screenPos.y + s1 * outer,
			screenPos.x + c1 * inner, screenPos.y + s1 * inner,
			screenPos.x + c0 * inner, screenPos.y + s0 * inner,
			color, TRUE
		);
	}
}
