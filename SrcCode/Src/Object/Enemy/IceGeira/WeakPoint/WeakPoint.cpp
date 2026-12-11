#include "WeakPoint.h"

#include <cmath>

#include "../../../Common/Collider/ColliderBase.h"
#include "../../../Common/Collider/SphereCollider.h"

#include "../../../../Application/Application.h"
#include "../../../../Manager/Effect/Effect.h"

WeakPoint::WeakPoint(
	const Transform& ownerTrans,
	const std::string& frameNameA,
	const std::string& frameNameB,
	float radius,
	int maxHp,
	std::function<void(void)> onHit,
	std::function<void(void)> onBroken
) :
	FRAME_NAME_A(frameNameA),
	FRAME_NAME_B(frameNameB),
	RADIUS(radius),
	MAX_HP(maxHp),
	ownerTrans(ownerTrans),
	onHit(onHit),
	onBroken(onBroken),
	frameA(-1),
	frameB(-1),
	hp(maxHp),
	isBroken(false),
	isActive(true),
	lastHitArrow(nullptr),
	lastHitTimer(0), 
	collider(nullptr)
{
}

void WeakPoint::Load(void)
{
	// 動くオブジェクトとして扱う
	SetColliderMobility(COLLIDER_MOBILITY::Movable);

	// 押し出しはしない（判定だけ）
	SetContactResponseEnabled(false);

	// 弱点の当たり判定（位置は trans.pos そのもの）
	collider = new SphereCollider(COLLIDER_TAG::EnemyWeak, RADIUS);
	AddCollider(collider);
}

void WeakPoint::SubInit(void)
{
	// ボスのモデルが読み込まれた後なので、ここで名前からボーン番号を取る
	frameA = MV1SearchFrame(ownerTrans.model, FRAME_NAME_A.c_str());
	frameB = MV1SearchFrame(ownerTrans.model, FRAME_NAME_B.c_str());

	hp = MAX_HP;
	isBroken = false;
	isActive = true;
	lastHitArrow = nullptr;
	lastHitTimer = 0;

	UpdateJudge();

	// 最初のフレームから正しい位置にいるように
	SubUpdate();
}

void WeakPoint::SubUpdate(void)
{
	// 同じ矢を無視する時間を減らす
	if (lastHitTimer > 0) { lastHitTimer--; }
	else { lastHitArrow = nullptr; }

	// ボーンが見つからなければ動かさない
	if (frameA < 0 || frameB < 0) { return; }

	// ボーン2本のワールド座標の中点に置く
	const Vector3 posA = MV1GetFramePosition(ownerTrans.model, frameA);
	const Vector3 posB = MV1GetFramePosition(ownerTrans.model, frameB);

	trans.pos = (posA + posB) * 0.5f;

	// 弱点の光（見えていて壊れていないときだけ）
	// カメラから見て穴の正面なら強く光らせる（矢はほぼカメラの向きに飛ぶため）
	if (isActive && !isBroken) {
		Effect::WeakPointGlow(trans.pos, RADIUS, GetHoleDir(), IsAimableFrom(GetCameraPosition()));
	}
}

bool WeakPoint::IsAimableFrom(const Vector3& from) const
{
	Vector3 dir = trans.pos - from;
	const float lenSq = dir.LengthSq();
	if (lenSq < 0.0001f) { return false; }
	dir = dir / std::sqrt(lenSq);

	const Vector3 holeDir = GetHoleDir();
	if (holeDir.LengthSq() < 0.0001f) { return false; }

	// IsHitThroughHole と同じ基準（表からでも裏からでも）
	return std::fabs(dir.Dot(holeDir)) >= HIT_COS;
}

void WeakPoint::OnCollision(COLLIDER_TAG ownTag, const ColliderBase& other, const CollisionResult& result)
{
	// 無効中・壊れた後は何もしない
	if (!isActive || isBroken) { return; }

	// 矢以外は無視
	if (other.GetTag() != COLLIDER_TAG::PlayerBow) { return; }

	// 穴を通ってきた矢だけ当たり（横から肉を撃っても効かない）
	if (!IsHitThroughHole(other)) { return; }

	// 同じ矢が数フレーム続けて当たっても1回分にする
	const ActorBase* arrow = other.GetActor();
	if (arrow != nullptr && arrow == lastHitArrow && lastHitTimer > 0) { return; }
	lastHitArrow = arrow;
	lastHitTimer = SAME_ARROW_IGNORE_FRAME;

	hp--;

	// 当たったエフェクト
	Effect::WeakPointHit(trans.pos, RADIUS);

	// ボスにヒットを知らせる（ひるみ・HP表示用）
	if (onHit) { onHit(); }

	// 壊れた
	if (hp <= 0)
	{
		isBroken = true;
		UpdateJudge();

		// 壊れたエフェクト
		Effect::WeakPointBreak(trans.pos, RADIUS);

		if (onBroken) { onBroken(); }
	}
}

void WeakPoint::SetActive(bool active)
{
	isActive = active;
	UpdateJudge();
}

void WeakPoint::Revive(void)
{
	hp = MAX_HP;
	isBroken = false;
	lastHitArrow = nullptr;
	lastHitTimer = 0;
	UpdateJudge();
}

void WeakPoint::UpdateJudge(void)
{
	// 見えていて、壊れていないときだけ当たる
	SetJudgeFlg(isActive && !isBroken);
}

Vector3 WeakPoint::GetFrameAxis(const Vector3& localAxis) const
{
	// ボス本体の回転（向き・傾き）で軸を回す
	// ボーンの向きはモデル次第で穴とずれることがあるので、本体の向きを使う
	const Vector3 dir = ownerTrans.VTrans(localAxis);

	const float lenSq = dir.LengthSq();
	if (lenSq < 0.0001f) { return Vector3(); }

	return dir / std::sqrt(lenSq);
}

bool WeakPoint::IsHitThroughHole(const ColliderBase& other) const
{
	// 矢がこのフレームで進んだ向き（今の位置 − 1フレーム前の位置）
	Vector3 arrowDir = other.GetPos() - other.GetPrevPos();

	// ほぼ止まっていて向きが分からないときは、当たりにしておく（判定できずに無敵になるよりまし）
	const float arrowLenSq = arrowDir.LengthSq();
	if (arrowLenSq < 0.0001f) { return true; }

	arrowDir = arrowDir / std::sqrt(arrowLenSq);

	// 穴の向き（取れなければ当たりにしておく）
	const Vector3 holeDir = GetFrameAxis(HOLE_LOCAL_AXIS);
	if (holeDir.LengthSq() < 0.0001f) { return true; }

	// 向きの近さ（1で同じ向き、0で直角、-1で逆向き）
	const float dot = arrowDir.x * holeDir.x + arrowDir.y * holeDir.y + arrowDir.z * holeDir.z;

	// デバッグ表示用に記録
	debugDot = dot;

	// 表からでも裏からでも、穴に沿って入ってきたら当たり
	return std::fabs(dot) >= HIT_COS;
}
void WeakPoint::SubDraw(void)
{
	// ===== デバッグ：弱点の可視化（見た目はエフェクトで出すので、デバッグ表示のときだけ） =====
	if (!App::GetIns().IsDrawDebug()) { return; }
	if (isBroken || !isActive) { return; }

	// 残りHPで色を変える（満タン：水色、残り1：赤）
	const unsigned int color = (hp >= MAX_HP)
		? GetColor(0, 255, 255)
		: GetColor(255, 60, 60);

	DrawSphere3D(trans.pos.ToVECTOR(), RADIUS, 12, color, color, FALSE);

	//// ===== デバッグ：ボーンの軸（穴の向きを決める用）=====
	//if (DEBUG_DRAW_AXIS)
	//{
	//	const float AXIS_LENGTH = 300.0f;
	//	const VECTOR center = trans.pos.ToVECTOR();

	//	const Vector3 axisX = GetFrameAxis(Vector3(1.0f, 0.0f, 0.0f)) * AXIS_LENGTH;
	//	const Vector3 axisY = GetFrameAxis(Vector3(0.0f, 1.0f, 0.0f)) * AXIS_LENGTH;
	//	const Vector3 axisZ = GetFrameAxis(Vector3(0.0f, 0.0f, 1.0f)) * AXIS_LENGTH;

	//	DrawLine3D(center, (trans.pos + axisX).ToVECTOR(), GetColor(255, 0, 0));	// X：赤
	//	DrawLine3D(center, (trans.pos + axisY).ToVECTOR(), GetColor(0, 255, 0));	// Y：緑
	//	DrawLine3D(center, (trans.pos + axisZ).ToVECTOR(), GetColor(0, 0, 255));	// Z：青
	//}

	//// 最後に当たった矢の内積を、弱点の位置に表示
	//const VECTOR screen = ConvWorldPosToScreenPos(trans.pos.ToVECTOR());
	//if (screen.z > 0.0f && screen.z < 1.0f)
	//{
	//	DrawFormatString((int)screen.x, (int)screen.y, 0xffffff, "dot:%.2f", debugDot);
	//}
}