#include "WindZone.h"

#include <algorithm>
#include <cmath>

#include "../../../Application/Application.h"

#include "../../../Utility/Utility.h"

WindZone::WindZone(const WindZoneParam& param)
	: ActorBase()
	, param(param)
	, isActive(true)
	, lifeTimer(param.lifeTime)
	, spin(0.0f)
{
	trans.pos = param.pos;

	// 風の向きを正規化（長さ0なら真上にしておく）
	const float dirLen = this->param.direction.Length();
	if (dirLen > 0.0001f) { this->param.direction = this->param.direction / dirLen; }
	else { this->param.direction = Vector3(0.0f, 1.0f, 0.0f); }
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
	// 気流の外なら風はない
	float t = 0.0f;
	if (!CalcAxisT(pos, t)) { return Vector3(); }

	// 先端に近づくほど弱くする（先端で0）
	// 2乗にして、途中まではしっかり押し上げ、上のほうでふわっと止まるようにする
	const float rate = std::clamp(t / param.height, 0.0f, 1.0f);
	const float power = param.power * (1.0f - rate * rate);

	return param.direction * power;
}

bool WindZone::IsInside(const Vector3& pos) const
{
	float t = 0.0f;
	return CalcAxisT(pos, t);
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

void WindZone::Spawn(const Vector3& pos, const Vector3& direction)
{
	// 風向きを正規化
	if (direction.LengthSq() > 0.0001f) { param.direction = direction.Normalized(); }
	else { param.direction = Vector3(0.0f, 1.0f, 0.0f); }

	// 座標の更新
	param.pos = pos;
	trans.pos = pos;
	Activate();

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

	const Vector3& dir = param.direction;

	const Vector3 bottom = param.pos;
	const Vector3 top = param.pos + dir * param.height;

	// ===== 気流の向きに垂直な2本の軸を作る =====
	// 基準ベクトル：普段は真上。気流がほぼ真上・真下を向いているときは
	// 外積が0になってしまうので、真横を基準にする
	const Vector3 ref = (std::fabs(dir.y) > 0.99f)
		? Vector3(1.0f, 0.0f, 0.0f)
		: Vector3(0.0f, 1.0f, 0.0f);

	// 1本目：気流の向きと基準の両方に垂直な軸
	const Vector3 right = dir.Cross(ref).Normalized();

	// 2本目：気流の向きと1本目の両方に垂直な軸（どちらも長さ1なので正規化不要）
	const Vector3 up2 = right.Cross(dir);

	// ===== 本体：うっすら見える半透明のカプセル =====
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, BODY_ALPHA);
	DrawCapsule3D(bottom.ToVECTOR(), top.ToVECTOR(), param.radius, 16,
		GetColor(200, 255, 220), GetColor(200, 255, 220), TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	// ===== 風の流れ：ゆっくり回る螺旋の線 =====
	const unsigned int lineColor = GetColor(230, 255, 240);

	// 竜巻と違って太さは一定（まっすぐ伸びる柱）
	const float lineR = param.radius * 0.8f;

	for (int s = 0; s < SPIRAL_NUM; s++)
	{
		const float baseAngle = spin + DX_TWO_PI_F * s / SPIRAL_NUM;

		Vector3 prev;
		for (int i = 0; i <= SPIRAL_DIV; i++)
		{
			const float rate = (float)i / SPIRAL_DIV;
			const float angle = baseAngle + DX_TWO_PI_F * SPIRAL_TURN * rate;

			// 気流の向きに進みながら、垂直な2本の軸で円を描く
			const Vector3 now = bottom
				+ dir * (param.height * rate)
				+ right * (std::sin(angle) * lineR)
				+ up2 * (std::cos(angle) * lineR);

			if (i > 0) { DrawLine3D(prev.ToVECTOR(), now.ToVECTOR(), lineColor); }
			prev = now;
		}
	}

	// ===== デバッグ：気流の向きを矢印っぽく表示 =====
	if (App::GetIns().IsDrawDebug())
	{
		// 足元から向きに沿って赤い線
		const Vector3 arrowEnd = bottom + dir * (param.radius * 2.0f);
		DrawLine3D(bottom.ToVECTOR(), arrowEnd.ToVECTOR(), GetColor(255, 0, 0));
		DrawSphere3D(arrowEnd.ToVECTOR(), 30.0f, 8, GetColor(255, 0, 0), GetColor(255, 0, 0), TRUE);
	}

	if (App::GetIns().IsDrawDebug())
	{
		const unsigned int startColor = GetColor(255, 0, 0);	// 出発点：赤
		const unsigned int endColor = GetColor(0, 120, 255);	// 終点：青

		// 出発点（足元）
		DrawSphere3D(bottom.ToVECTOR(), 40.0f, 8, startColor, startColor, TRUE);

		// 終点（先端）
		DrawSphere3D(top.ToVECTOR(), 40.0f, 8, endColor, endColor, TRUE);

		// 足元から向きに沿って赤い線（向きの確認用）
		const Vector3 arrowEnd = bottom + dir * (param.radius * 2.0f);
		DrawLine3D(bottom.ToVECTOR(), arrowEnd.ToVECTOR(), startColor);
	}
}

bool WindZone::CalcAxisT(const Vector3& pos, float& outT) const
{
	// 止まっている・長さが0なら気流はない
	if (!isActive || param.height <= 0.0f) { return false; }

	// 足元から軸に沿ってどれだけ進んだ位置か
	const float t = (pos - param.pos).Dot(param.direction);
	if (t < 0.0f || t > param.height) { return false; }

	// 軸上で一番近い点
	const Vector3 closest = param.pos + param.direction * t;

	// 軸からのズレ（軸に垂直な成分）
	const Vector3 offset = pos - closest;

	// 軸からの距離を2乗同士で比べる
	if (offset.Dot(offset) > param.radius * param.radius) { return false; }

	outT = t;
	return true;
}