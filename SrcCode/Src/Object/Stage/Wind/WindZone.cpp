#include "WindZone.h"

#include <algorithm>
#include <cmath>

#include "../../../Utility/Utility.h"

WindZone::WindZone(const WindZoneParam& param)
	: ActorBase()
	, param(param)
	, isActive(true)
	, lifeTimer(param.lifeTime)
	, spin(0.0f)
{
	trans.pos = param.pos;
}

void WindZone::Load(void)
{
	// 動かない静的オブジェクトとして扱う
	SetColliderMobility(COLLIDER_MOBILITY::Static);

	// 当たっても押し出さない（そもそもコライダーは持たない）
	SetContactResponseEnabled(false);
}

Vector3 WindZone::GetWindForce(const Vector3& pos) const
{
	// 止まっている・高さが0なら風はない
	if (!isActive || param.height <= 0.0f) { return Vector3(); }

	// 足元からどれだけ上にいるか
	const float t = pos.y - param.pos.y;
	if (t < 0.0f || t > param.height) { return Vector3(); }

	// 気流の中心軸からの横方向の距離（XZ平面で比べる）
	const float dx = pos.x - param.pos.x;
	const float dz = pos.z - param.pos.z;
	if (dx * dx + dz * dz > param.radius * param.radius) { return Vector3(); }

	// てっぺんに近づくほど弱くする（てっぺんで0）
	// 2乗にして、途中まではしっかり押し上げ、上のほうでふわっと止まるようにする
	const float rate = std::clamp(t / param.height, 0.0f, 1.0f);
	const float power = param.power * (1.0f - rate * rate);

	return Vector3::Yonly(power);
}

bool WindZone::IsInside(const Vector3& pos) const
{
	if (!isActive) { return false; }

	const float t = pos.y - param.pos.y;
	if (t < 0.0f || t > param.height) { return false; }

	const float dx = pos.x - param.pos.x;
	const float dz = pos.z - param.pos.z;
	return dx * dx + dz * dz <= param.radius * param.radius;
}

void WindZone::Activate(void)
{
	isActive = true;
	lifeTimer = param.lifeTime;
	SetIsDraw(true);
}

void WindZone::Deactivate(void)
{
	isActive = false;
	SetIsDraw(false);
}

void WindZone::SubUpdate(void)
{
	if (!isActive) { return; }

	const float timeScale = GetTimeScale();

	// 見た目の螺旋を回す
	spin += SPIN_SPEED * timeScale;
	if (spin > DX_TWO_PI_F) { spin -= DX_TWO_PI_F; }

	// 寿命があるなら減らして、0になったら止める
	if (param.lifeTime > 0.0f)
	{
		lifeTimer -= timeScale;
		if (lifeTimer <= 0.0f) { Deactivate(); }
	}
}

void WindZone::SubDraw(void)
{
	if (!isActive) { return; }

	const Vector3 bottom = param.pos;
	const Vector3 top = param.pos + Vector3::Yonly(param.height);

	// ===== 本体：うっすら見える半透明のカプセル =====
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, BODY_ALPHA);
	DrawCapsule3D(bottom.ToVECTOR(), top.ToVECTOR(), param.radius, 16,
		GetColor(200, 255, 220), GetColor(200, 255, 220), TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	// ===== 風の流れ：ゆっくり回る螺旋の線 =====
	const unsigned int lineColor = GetColor(230, 255, 240);

	for (int s = 0; s < SPIRAL_NUM; s++)
	{
		const float baseAngle = spin + DX_TWO_PI_F * s / SPIRAL_NUM;

		Vector3 prev;
		for (int i = 0; i <= SPIRAL_DIV; i++)
		{
			const float rate = (float)i / SPIRAL_DIV;
			const float angle = baseAngle + DX_TWO_PI_F * SPIRAL_TURN * rate;

			// 竜巻と違って太さは一定（まっすぐ立ち上る柱）
			const float lineR = param.radius * 0.8f;

			const Vector3 now = bottom + Vector3(
				std::sin(angle) * lineR,
				param.height * rate,
				std::cos(angle) * lineR
			);

			if (i > 0) { DrawLine3D(prev.ToVECTOR(), now.ToVECTOR(), lineColor); }
			prev = now;
		}
	}
}
