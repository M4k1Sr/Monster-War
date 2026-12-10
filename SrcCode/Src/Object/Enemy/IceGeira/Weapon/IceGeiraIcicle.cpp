#include "IceGeiraIcicle.h"

#include <algorithm>
#include <cmath>

#include "../../../Common/Collider/SphereCollider.h"

#include "../../../../Manager/Effect/Effect.h"

IceGeiraIcicle::IceGeiraIcicle(const std::string& modelPath, float radius, const Vector3& baseScale, int baseModel) :
	ActorBase(),
	modelPath(modelPath),
	baseModel(baseModel),
	radius(radius),
	baseScale(baseScale),
	state(STATE::Inactive),
	target(nullptr),
	dir(),
	startRot(),
	speed(0.0f),
	growFrame(1.0f),
	aimFrame(1.0f),
	lifeFrame(0.0f),
	timer(0.0f)
{
}

void IceGeiraIcicle::Load(void)
{
	// 動くオブジェクトとして扱う（物理挙動は付けない＝重力なし。座標は自分で直接動かす）
	SetColliderMobility(COLLIDER_MOBILITY::Movable);

	// 当たっても押し出さない（すり抜けて OnCollision だけ受け取る）
	SetContactResponseEnabled(false);

	// モデル読み込み（複製元があれば複製、なければパスから読み込む）
	if (baseModel >= 0) { ModelDuplicate(baseModel); }
	else { trans.LoadModel(modelPath); }

	trans.scale = baseScale;

	// モデルの角度のズレの補正（先端が+Yなので、+Zへ寝かせる）
	// これで「+Zが先端」として回転を扱える
	trans.SetLocalAngleDeg(Vector3(90.0f, 0.0f, 0.0f));

	// 当たり判定（球）
	AddCollider(new SphereCollider(COLLIDER_TAG::EnemyIcicle, radius));
}

void IceGeiraIcicle::SubInit(void)
{
	// 最初はプールで待機
	Deactivate();
}

void IceGeiraIcicle::Spawn(const Vector3& pos, const Vector3* target, float growFrame, float aimFrame, float speed, float lifeFrame)
{
	this->target = target;
	this->growFrame = (growFrame > 0.0f) ? growFrame : 1.0f;
	this->aimFrame = (aimFrame > 0.0f) ? aimFrame : 1.0f;
	this->speed = speed;
	this->lifeFrame = lifeFrame;

	trans.pos = pos;
	trans.prevPos = pos;
	trans.scale = baseScale * MIN_SCALE_RATE;

	timer = 0.0f;

	// 出てくるときは上向き
	// 左右だけプレイヤー側にしておくと、照準で倒れる向きが自然になる
	const Vector3 toTarget = (target != nullptr) ? (*target - trans.pos) : Vector3::Zonly(1.0f);
	trans.SetRotation(MakeUprightRotation(toTarget));

	// 発射前は当たらない（予兆として見せるだけ）
	SetJudgeFlg(false);
	SetIsDraw(true);

	state = STATE::Grow;
}

void IceGeiraIcicle::CancelIfAiming(void)
{
	if (state == STATE::Grow || state == STATE::Aim) { Deactivate(); }
}

void IceGeiraIcicle::SubUpdate(void)
{
	if (state == STATE::Inactive) { return; }

	// Enemyグループのスローがそのまま効く
	const float timeScale = GetTimeScale();

	switch (state) {
	case STATE::Grow: { UpdateGrow(timeScale); break; }
	case STATE::Aim: { UpdateAim(timeScale);  break; }
	case STATE::Fly: { UpdateFly(timeScale);  break; }
	default: break;
	}
}

void IceGeiraIcicle::UpdateGrow(float timeScale)
{
	timer += timeScale;

	// 上向きのままニョキッと伸びる（イーズアウト）
	const float t = std::clamp(timer / growFrame, 0.0f, 1.0f);
	const float ease = 1.0f - (1.0f - t) * (1.0f - t);
	trans.scale = baseScale * (std::max)(ease, MIN_SCALE_RATE);

	// 生えている途中の冷気
	Effect::IcicleGrow(trans.pos);

	// 伸びきったら照準へ
	if (timer >= growFrame) {
		trans.scale = baseScale;

		// 今の向き（上向き）から補間を始める
		startRot = trans.rotation;

		timer = 0.0f;
		state = STATE::Aim;
	}
}

void IceGeiraIcicle::UpdateAim(float timeScale)
{
	timer += timeScale;

	// プレイヤーへの向き（毎フレーム追いかける）
	Vector3 toTarget = (target != nullptr) ? (*target - trans.pos) : trans.VTrans(Vector3::Zonly(1.0f));
	if (toTarget.LengthSq() <= 0.0f) { toTarget = trans.VTrans(Vector3::Zonly(1.0f)); }

	const Quaternion targetRot = MakeLookRotation(toTarget);

	// 照準時間の前半で上向き → プレイヤー向きへゆっくり回す（スムーズステップ）
	// 後半は t = 1 になるので、プレイヤーにピタッと合わせて構えている状態になる
	const float t = std::clamp(timer / (aimFrame * AIM_TURN_RATE), 0.0f, 1.0f);
	const float ease = t * t * (3.0f - 2.0f * t);

	trans.SetRotation(Quaternion::Slerp(startRot, targetRot, ease));

	// 予兆：狙っている場所へのライン（発射が近づくほど太く・点滅）
	if (target != nullptr) {
		Effect::IcicleAimLine(trans.pos, *target, std::clamp(timer / aimFrame, 0.0f, 1.0f));
	}

	// 照準時間が終わったら、その瞬間の方向で固定して発射
	if (timer >= aimFrame) {

		dir = toTarget.Normalized();
		trans.SetRotation(MakeLookRotation(dir));

		timer = 0.0f;
		SetJudgeFlg(true);
		state = STATE::Fly;
	}
}

void IceGeiraIcicle::UpdateFly(float timeScale)
{
	// 直進（座標を直接動かす）
	trans.pos += dir * (speed * timeScale);

	// 冷気の尾
	Effect::IcicleTrail(trans.pos, dir * speed);

	// 寿命
	timer += timeScale;
	if (timer >= lifeFrame) { Deactivate(); }
}

void IceGeiraIcicle::OnCollision(COLLIDER_TAG ownTag, const ColliderBase& other, const CollisionResult& result)
{
	// 発射前は判定しない
	if (state != STATE::Fly) { return; }

	const COLLIDER_TAG otherTag = other.GetTag();

	// プレイヤー or ステージに当たったら砕ける
	// （プレイヤー側のダメージ処理は Player::OnCollision で EnemyIcicle タグを見て行う）
	if (otherTag == COLLIDER_TAG::Player || otherTag == COLLIDER_TAG::Stage) {

		// 砕けるエフェクト
		Effect::IcicleBreak(trans.pos);

		Deactivate();
	}
}

void IceGeiraIcicle::Deactivate(void)
{
	state = STATE::Inactive;
	target = nullptr;
	timer = 0.0f;

	SetJudgeFlg(false);
	SetIsDraw(false);
}

Quaternion IceGeiraIcicle::MakeLookRotation(const Vector3& dirVec)
{
	const Vector3 d = dirVec.Normalized();

	// Y軸回転（左右）
	const float yaw = atan2f(d.x, d.z);
	// X軸回転（上下）：DxLibは左手系なので上を向くときはマイナス
	const float pitch = -asinf(std::clamp(d.y, -1.0f, 1.0f));

	// ボスと同じく X（傾き）→ Y（向き）の順に回す
	return Quaternion::FromEulerXZY(Vector3(pitch, yaw, 0.0f));
}

Quaternion IceGeiraIcicle::MakeUprightRotation(const Vector3& toTarget)
{
	// 左右の向きだけプレイヤー側
	const float yaw = (toTarget.x * toTarget.x + toTarget.z * toTarget.z > 0.0001f)
		? atan2f(toTarget.x, toTarget.z)
		: 0.0f;

	// 先端（+Z）を真上へ
	const float pitch = -DX_PI_F * 0.5f;

	return Quaternion::FromEulerXZY(Vector3(pitch, yaw, 0.0f));
}
