#include "TitleCamera.h"

#include <cmath>

#include "../../TimeScale/TimeScale.h"

namespace
{
	// デフォルトの画面上のズラし
	constexpr float DEF_OFFSET_RIGHT = -150.0f;     // プレイヤーを画面の右寄りに
	constexpr float DEF_OFFSET_UP = 60.0f;          // プレイヤーを画面の少し下に

	// デフォルトの回り込み（約8度を、約26秒で1往復）
	constexpr float DEF_SWAY_AMP = 0.14f;
	constexpr float DEF_SWAY_SPEED = 0.004f;

	// デフォルトの上下のゆらぎ（周期は回り込みとずらす）
	constexpr float DEF_BOB_AMP = 30.0f;
	constexpr float DEF_BOB_SPEED = 0.006f;

	// 時間の折り返し（floatの精度落ち対策）
	constexpr float TIME_WRAP = DX_TWO_PI_F * 10000.0f;
}

TitleCamera::TitleCamera(const Vector3* target, float viewYaw, float distance, float height)
	:
	CameraBase(),
	target(target),
	viewYaw(viewYaw),
	distance(distance),
	height(height),
	offsetRight(DEF_OFFSET_RIGHT),
	offsetUp(DEF_OFFSET_UP),
	swayAmp(DEF_SWAY_AMP),
	swaySpeed(DEF_SWAY_SPEED),
	bobAmp(DEF_BOB_AMP),
	bobSpeed(DEF_BOB_SPEED),
	time(0.0f)
{
}

void TitleCamera::Init(void)
{
	time = 0.0f;

	// 1フレーム目から正しい位置にいるように計算しておく
	Calc();
}

void TitleCamera::NormalUpdate(void)
{
	time += TimeScale::Get();
	if (time > TIME_WRAP) { time -= TIME_WRAP; }

	Calc();
}

void TitleCamera::Calc(void)
{
	// 追う点がなければ何もしない
	if (target == nullptr) { return; }

	// 今フレームの撮る方向（ゆっくり往復で回り込む）
	const float yaw = viewYaw + std::sinf(time * swaySpeed) * swayAmp;

	// カメラの前方向と右方向（Y軸回転だけで考える）
	const Vector3 forward(std::sinf(yaw), 0.0f, std::cosf(yaw));
	const Vector3 right(std::cosf(yaw), 0.0f, -std::sinf(yaw));

	// 注視点：追う点を、画面上の左右・上下にズラす
	// （右にズラすとプレイヤーは左に、上にズラすとプレイヤーは下に映る）
	const Vector3 lookAt = *target + right * offsetRight + Vector3::Yonly(offsetUp);

	// カメラ位置：注視点から後ろに下がって、高さを足す
	const float bob = std::sinf(time * bobSpeed) * bobAmp;
	pos = lookAt - forward * distance + Vector3::Yonly(height + bob);

	// 位置と注視点から角度を出す
	angle = CalcCameraAngle(pos, lookAt);
}
