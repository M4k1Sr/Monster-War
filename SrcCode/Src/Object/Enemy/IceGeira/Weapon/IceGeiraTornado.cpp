#include "IceGeiraTornado.h"

#include <algorithm>
#include <cmath>

#include "../../../Common/Collider/CapsuleCollider.h"

#include "../../../../Manager/Effect/Effect.h"

IceGeiraTornado::IceGeiraTornado(float radius, float height) :
	ActorBase(),
	RADIUS(radius),
	HEIGHT(height),
	state(STATE::Inactive),
	center(),
	target(),
	appearFrame(1.0f),
	spreadFrame(1.0f),
	shrinkFrame(1.0f),
	timer(0.0f),
	drawRate(0.0f),
	shrinkStartRate(1.0f),
	spin(0.0f)
{
}

void IceGeiraTornado::Load(void)
{
	// 動くオブジェクトとして扱う（物理挙動は付けない。座標は自分で直接動かす）
	SetColliderMobility(COLLIDER_MOBILITY::Movable);

	// 当たっても押し出さない（すり抜けて判定だけ）
	SetContactResponseEnabled(false);

	// 足元から真上に伸びる縦長のカプセル
	AddCollider(
		new CapsuleCollider(
			COLLIDER_TAG::EnemyTornado,
			Vector3(0.0f, 0.0f, 0.0f),
			Vector3(0.0f, HEIGHT, 0.0f),
			RADIUS
		)
	);
}

void IceGeiraTornado::SubInit(void)
{
	ForceDeactivate();
}

void IceGeiraTornado::Spawn(const Vector3& center, const Vector3& target, float appearFrame, float spreadFrame)
{
	this->center = center;
	this->target = target;
	this->appearFrame = (appearFrame > 0.0f) ? appearFrame : 1.0f;
	this->spreadFrame = (spreadFrame > 0.0f) ? spreadFrame : 1.0f;

	trans.pos = center;
	trans.prevPos = center;

	timer = 0.0f;
	drawRate = 0.0f;

	// 出現中はまだ当たらない
	SetJudgeFlg(false);
	SetIsDraw(true);

	state = STATE::Appear;
}

void IceGeiraTornado::Vanish(float shrinkFrame)
{
	// 使っていない・もう消えかけているなら何もしない
	if (state == STATE::Inactive || state == STATE::Shrink) { return; }

	this->shrinkFrame = (shrinkFrame > 0.0f) ? shrinkFrame : 1.0f;

	// 今の太さから縮める
	shrinkStartRate = drawRate;

	// 散らばる雪煙
	Effect::TornadoVanish(trans.pos, RADIUS * drawRate, HEIGHT);
	timer = 0.0f;

	// 消え始めたら当たらない
	SetJudgeFlg(false);

	state = STATE::Shrink;
}

void IceGeiraTornado::ForceDeactivate(void)
{
	state = STATE::Inactive;
	timer = 0.0f;
	drawRate = 0.0f;

	SetJudgeFlg(false);
	SetIsDraw(false);
}

void IceGeiraTornado::SubUpdate(void)
{
	if (state == STATE::Inactive) { return; }

	// Enemyグループのスローがそのまま効く
	const float timeScale = GetTimeScale();

	// 見た目の螺旋を回す
	spin += SPIN_SPEED * timeScale;
	if (spin > DX_TWO_PI_F) { spin -= DX_TWO_PI_F; }

	timer += timeScale;

	// 竜巻のまわりを舞う雪（出きってから）
	if (state == STATE::Spread || state == STATE::Stay) {
		Effect::TornadoBody(trans.pos, RADIUS * drawRate, HEIGHT);
	}

	switch (state) {

	case STATE::Appear:
	{
		// 中心でだんだん太くなる
		const float t = std::clamp(timer / appearFrame, 0.0f, 1.0f);
		drawRate = 1.0f - (1.0f - t) * (1.0f - t);

		// 予兆：足元の渦（まだ当たらない）
		Effect::TornadoAppear(trans.pos, RADIUS, t);

		if (timer >= appearFrame) {
			drawRate = 1.0f;
			timer = 0.0f;

			// 広がり始めたら当たる
			SetJudgeFlg(true);
			state = STATE::Spread;
		}
		break;
	}

	case STATE::Spread:
	{
		// 中心から目標地点へ（動き始めと終わりがゆっくり）
		const float t = std::clamp(timer / spreadFrame, 0.0f, 1.0f);
		const float ease = t * t * (3.0f - 2.0f * t);

		trans.pos = center + (target - center) * ease;

		if (timer >= spreadFrame) {
			trans.pos = target;
			timer = 0.0f;
			state = STATE::Stay;
		}
		break;
	}

	case STATE::Stay:
		// その場に常駐（ボスが被弾するまで）
		break;

	case STATE::Shrink:
	{
		// だんだん細くなって消える
		const float t = std::clamp(timer / shrinkFrame, 0.0f, 1.0f);
		drawRate = shrinkStartRate * (1.0f - t);

		if (timer >= shrinkFrame) { ForceDeactivate(); }
		break;
	}

	default:
		break;
	}
}

void IceGeiraTornado::SubDraw(void)
{
	if (state == STATE::Inactive) { return; }

	const float r = RADIUS * drawRate;
	if (r <= 1.0f) { return; }

	const Vector3 bottom = trans.pos;
	const Vector3 top = trans.pos + Vector3::Yonly(HEIGHT);

	// ===== 本体：半透明のカプセル =====
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, BODY_ALPHA);
	DrawCapsule3D(bottom.ToVECTOR(), top.ToVECTOR(), r, 16, GetColor(170, 220, 255), GetColor(170, 220, 255), TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	// デバッグ：本当の当たり判定を赤で表示（判定ONのときだけ）
	for (ColliderBase* collider : GetColliders())
	{
		if (collider->GetJudgeFlg()) { collider->DrawDebug(GetColor(255, 0, 0)); }
	}

	// ===== 風の流れ：回る螺旋の線 =====
	const unsigned int lineColor = GetColor(230, 245, 255);

	for (int s = 0; s < SPIRAL_NUM; s++)
	{
		const float baseAngle = spin + DX_TWO_PI_F * s / SPIRAL_NUM;

		Vector3 prev;
		for (int i = 0; i <= SPIRAL_DIV; i++)
		{
			const float rate = (float)i / SPIRAL_DIV;
			const float angle = baseAngle + DX_TWO_PI_F * SPIRAL_TURN * rate;

			// 下ほど細く、上ほど太く（竜巻っぽく）
			const float lineR = r * (0.6f + 0.5f * rate);

			const Vector3 now = bottom + Vector3(
				std::sin(angle) * lineR,
				HEIGHT * rate,
				std::cos(angle) * lineR
			);

			if (i > 0) { DrawLine3D(prev.ToVECTOR(), now.ToVECTOR(), lineColor); }
			prev = now;
		}
	}
}
