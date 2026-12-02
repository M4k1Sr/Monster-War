#include "WindZone.h"

#include "../../../Utility/Utility.h"

WindZone::WindZone(const WindZoneParam& param)
{
	trans.pos = param.startPos;
}

void WindZone::Load(void)
{
#pragma region オブジェクト設定

	// 静的オブジェクトとしての処理を有効にする
	SetColliderMobility(COLLIDER_MOBILITY::Static);

	// 当たり判定による押し出しを無効にする
	SetContactResponseEnabled(false);

#pragma endregion

#pragma region モデル設定

	// モデルのスケール設定
	trans.scale.x = 1.0f;
	trans.scale.y = 1.0f;
	trans.scale.z = 1.0f;

	// モデルの中心点のズレの補正
	trans.centerDiff = Vector3(0.0f, -100.0f, 0.0f) * trans.scale;

	// モデルの角度のズレの補正
	trans.SetLocalRotation(Quaternion::FromRotationY(Deg2Rad(0.0f)));

#pragma endregion

}

// 指定座標で受ける風
Vector3 WindZone::GetWindForce(const Vector3& pos) const
{
	Vector3 axis = param.endPos - param.startPos;
	float len = axis.Length();
	Vector3 dir = axis / len;
	
	// 軸上のどこにいるか
	float t = (pos - param.startPos).Dot(dir);
	if (t < 0.0f || t > len) { return Vector3(); }

	// 軸からの距離
	Vector3 closest = param.startPos + dir * t;
	if ((pos - closest).Length() > param.radius) { return Vector3(); }

	// 上に行くほど弱くする
	float rate = 1.0f - (t / len);
	return dir * (param.power * rate);

}

void WindZone::SubUpdate(void)
{
}

void WindZone::SubRelease(void)
{
}
