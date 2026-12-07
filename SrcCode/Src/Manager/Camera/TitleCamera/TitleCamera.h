#pragma once

// Manager/Camera/Title/ に置く前提のパス
#include "../CameraBase.h"

// タイトル画面用のカメラ
//
// ・入力は一切受け付けない
// ・注視点は「プレイヤーの揺れの中心(basePos)」＋「画面上のズラし」
//   → プレイヤーが揺れてもカメラは揺れない
// ・カメラ自体はゆっくり回り込み＆上下して、静止画っぽさを消す
class TitleCamera : public CameraBase
{
public:

	/// <param name="target">追う点（TitlePlayer::GetBasePos() のアドレス）</param>
	/// <param name="viewYaw">どの方向から撮るか（ラジアン。カメラが向くY軸角度）</param>
	/// <param name="distance">注視点からカメラまでの距離</param>
	/// <param name="height">注視点からのカメラの高さ</param>
	TitleCamera(const Vector3* target, float viewYaw, float distance, float height);
	~TitleCamera()override = default;

	void Init(void)override;

	/// <summary>
	/// 画面上でプレイヤーをどっちに寄せるか
	/// </summary>
	/// <param name="right">マイナスでプレイヤーが画面の右に寄る</param>
	/// <param name="up">プラスでプレイヤーが画面の下に寄る</param>
	void SetScreenOffset(float right, float up) { offsetRight = right; offsetUp = up; }

	// 回り込みの幅（ラジアン）と速さ（1フレームあたりのラジアン）
	void SetSway(float amplitude, float speed) { swayAmp = amplitude; swaySpeed = speed; }

	// 上下のゆらぎの幅と速さ
	void SetBob(float amplitude, float speed) { bobAmp = amplitude; bobSpeed = speed; }

private:

	// 通常の更新
	void NormalUpdate(void)override;

	// 位置と角度を計算する
	void Calc(void);

	// 追う点
	const Vector3* target;

	// 撮る方向・距離・高さ
	float viewYaw;
	float distance;
	float height;

	// 画面上のズラし
	float offsetRight;
	float offsetUp;

	// 回り込み
	float swayAmp;
	float swaySpeed;

	// 上下のゆらぎ
	float bobAmp;
	float bobSpeed;

	// 経過フレーム
	float time;
};
