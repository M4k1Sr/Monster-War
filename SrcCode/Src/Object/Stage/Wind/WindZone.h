#pragma once
#include "../../../Object/Common/ActorBase/ActorBase.h"

struct WindZoneParam {
	Vector3 startPos;
	Vector3 endPos;
	float radius;
	float power;
	float maxRiseSpeed;
	float lifeTime = -1.0f;
};

class WindZone
	: public ActorBase
{
public:
	WindZone(const WindZoneParam& param);
	~WindZone()override = default;

	// 読み込み処理
	void Load(void)override;

	// 指定座標で受ける風
	Vector3 GetWindForce(const Vector3& pos) const;

private:

	WindZoneParam param;

	// 更新
	void SubUpdate(void)override;

	// 解放
	void SubRelease(void)override;
};
