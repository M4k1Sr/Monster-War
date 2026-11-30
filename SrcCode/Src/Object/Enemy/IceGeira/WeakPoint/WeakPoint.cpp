#include "WeakPoint.h"

#include "../../../Common/Collider/SphereCollider.h"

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
	hitCooldown(0.0f),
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
	hitCooldown = 0.0f;

	UpdateJudge();

	// 最初のフレームから正しい位置にいるように
	SubUpdate();
}

void WeakPoint::SubUpdate(void)
{
	// 連続ヒット防止のカウントを減らす（スロー中はゆっくり）
	if (hitCooldown > 0.0f) { hitCooldown -= GetTimeScale(); }

	// ボーンが見つからなければ動かさない
	if (frameA < 0 || frameB < 0) { return; }

	// ボーン2本のワールド座標の中点に置く
	const Vector3 posA = MV1GetFramePosition(ownerTrans.model, frameA);
	const Vector3 posB = MV1GetFramePosition(ownerTrans.model, frameB);

	trans.pos = (posA + posB) * 0.5f;
}

void WeakPoint::OnCollision(COLLIDER_TAG ownTag, const ColliderBase& other, const CollisionResult& result)
{
	// 無効中・壊れた後は何もしない
	if (!isActive || isBroken) { return; }

	// 矢以外は無視
	if (other.GetTag() != COLLIDER_TAG::PlayerBow) { return; }

	// 同じ矢が数フレーム続けて当たっても1回分にする
	if (hitCooldown > 0.0f) { return; }
	hitCooldown = HIT_COOLDOWN_FRAME;

	hp--;

	// ボスにヒットを知らせる（ひるみ・HP表示用）
	if (onHit) { onHit(); }

	// 壊れた
	if (hp <= 0)
	{
		isBroken = true;
		UpdateJudge();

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
	hitCooldown = 0.0f;
	UpdateJudge();
}

void WeakPoint::UpdateJudge(void)
{
	// 見えていて、壊れていないときだけ当たる
	SetJudgeFlg(isActive && !isBroken);
}

void WeakPoint::SubDraw(void)
{
	// ===== デバッグ：弱点の可視化 =====
	if (isBroken || !isActive) { return; }

	// 残りHPで色を変える（満タン：水色、残り1：赤）
	const unsigned int color = (hp >= MAX_HP)
		? GetColor(0, 255, 255)
		: GetColor(255, 60, 60);

	DrawSphere3D(trans.pos.ToVECTOR(), RADIUS, 12, color, color, FALSE);
}