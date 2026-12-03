#include "WindMill.h"

#include "../../../Utility/Utility.h"

#include "../../Common/Collider/BoxCollider.h"

#include "WindZone.h"

namespace
{
	// 羽の回転速度のデフォルト値（ラジアン/フレーム）
	constexpr float DEFAULT_SPIN_SPEED = 0.15f;

	// 上昇気流の強さ（足元で1フレームあたりに足す上向きの速度）
	constexpr float WIND_POWER = 3.0f;

	// 気流の中で出せる上昇速度の上限
	constexpr float WIND_MAX_RISE_SPEED = 20.0f;
}

// 複製元モデルと使用台数の実体（全風車で共有）
int WindMill::originModel = -1;
int WindMill::modelCount = 0;

WindMill::WindMill(const WindMillParam& param)
	: param(param)
	, spinAngle(0.0f)
	, baseQuaternion()
	, windZone(nullptr)
{
	trans.pos = param.pos;
}

void WindMill::Load(void)
{
#pragma region オブジェクト設定

	// 動かない静的オブジェクトとして扱う
	SetColliderMobility(COLLIDER_MOBILITY::Static);

	// 当たり判定による押し出しを有効にする
	SetContactResponseEnabled(true);

#pragma endregion


#pragma region モデル設定

	// 複製元モデルがまだなければ1回だけ読み込む
	if (originModel == -1) {
		trans.LoadModel("Stage/WindMill");
		originModel = trans.model;
	}

	// 複製元モデルを使う台数を1台増やす
	modelCount++;

	// 複製元モデルから自分用のモデルを複製する
	trans.Duplicate(originModel);

	// モデルのスケール設定
	trans.scale.x = 0.1f;
	trans.scale.y = 0.5f;
	trans.scale.z = 0.1f;

	// モデルの中心点のズレを補正
	trans.centerDiff = Vector3(0.0f, -100.0f, 0.0f) * trans.scale;

	// 設置角度（度数法→ラジアン）から基準の回転を作る
	baseQuaternion = Quaternion::FromEulerXZY(Vector3(
		Deg2Rad(param.angleDeg.x),
		Deg2Rad(param.angleDeg.y),
		Deg2Rad(param.angleDeg.z)));

	// 初期姿勢を反映
	trans.SetLocalRotation(baseQuaternion);
	trans.Attach();

#pragma endregion


#pragma region コライダーの生成

	// 風車本体の当たり判定
	AddCollider(new BoxCollider(
		COLLIDER_TAG::WindMill,
		Vector3(450.0f, 50.0f, 450.0f))
	);

#pragma endregion


#pragma region 上昇気流の生成

	// 風車と同じ場所から真上に伸びる気流
	WindZoneParam windParam;
	windParam.pos = param.pos;
	windParam.direction = baseQuaternion.Rotate(Vector3(0.0f, 1.0f, 0.0f));
	windParam.height = param.windHeight;
	windParam.radius = param.windRadius;
	windParam.power = WIND_POWER;
	windParam.maxRiseSpeed = WIND_MAX_RISE_SPEED;
	windParam.lifeTime = -1.0f;		// 風車がある間はずっと出し続ける

	windZone = new WindZone(windParam);

	// 子アクターにして、更新・描画・解放を風車に任せる
	AddChildActor(windZone);

#pragma endregion
}

void WindMill::SubUpdate(void)
{
	// 回転速度（パラメータ未設定ならデフォルト値）
	const float speed = (param.spinSpeed > 0.0f) ? param.spinSpeed : DEFAULT_SPIN_SPEED;

	// 羽を回す（TimeScaleを掛けてスロー演出にも追従させる）
	spinAngle += speed * GetTimeScale();
	if (spinAngle > DX_TWO_PI_F) { spinAngle -= DX_TWO_PI_F; }

	// Y軸回転を設置角度に掛け合わせて反映
	const Quaternion spin = Quaternion::FromEulerXZY(Vector3::Yonly(spinAngle));
	trans.SetLocalRotation(baseQuaternion * spin);
	trans.Attach();
}

void WindMill::SubRelease(void)
{
	// 気流は子アクターなので、解放は親（ActorBase）側に任せる
	windZone = nullptr;

	// 複製元モデルを使う台数を1台減らす
	modelCount--;

	// 誰も使っていなければ複製元モデルを解放する
	if (modelCount <= 0 && originModel != -1) {
		MV1DeleteModel(originModel);
		originModel = -1;	// シーンを再読み込みしたときにまた読み込めるよう戻す
		modelCount = 0;
	}
}
