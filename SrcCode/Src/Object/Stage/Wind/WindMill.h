#pragma once

#include "../../../Object/Common/ActorBase/ActorBase.h"

class WindZone;

// 風車の生成パラメータ
struct WindMillParam {
	Vector3 pos;		// 設置座標
	Vector3 angleDeg;	// 設置角度（度数法・XZY順）
	float spinSpeed;	// 羽の回転速度（ラジアン/フレーム。0以下ならデフォルト値を使う）
	float windHeight;	// 上昇気流の高さ
	float windRadius;	// 上昇気流の半径
};

class WindMill
	: public ActorBase
{
public:
	WindMill(const WindMillParam& param);
	~WindMill() override = default;

	// 読み込み処理
	void Load(void) override;

	// この風車が出している上昇気流
	WindZone* GetWindZone(void) const { return windZone; }

private:

	// 生成パラメータ
	WindMillParam param;

	// 複製元になるモデル（全風車で共有）
	static int originModel;

	// 複製元モデルを使っている風車の台数（全風車で共有）
	static int modelCount;

	// 羽の回転角（ラジアン）
	float spinAngle;

	// 設置角度の回転（羽の回転はこれに掛け合わせる）
	Quaternion baseQuaternion;

	// 風車が出す上昇気流（子アクターとして持つ）
	WindZone* windZone;

	// 更新
	void SubUpdate(void) override;

	// 解放
	void SubRelease(void) override;
};
