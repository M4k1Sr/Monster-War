#pragma once

#include "../../../Common/Vector3.h"

// ある座標で受けている上昇気流の情報
// GameScene が全部の気流（WindZone）に問い合わせてまとめ、プレイヤーに渡す。
// プレイヤー側はこれだけ知っていればよく、WindZone を知らなくて済む。
struct WindInfo
{
	// 受けている風の力の合計（1フレームあたりに足す速度）
	Vector3 force = Vector3();

	// 入っている気流の中で一番大きい上昇速度の上限
	float maxRiseSpeed = 0.0f;

	// どれか1つでも気流の中にいるか
	bool isInside = false;
};
