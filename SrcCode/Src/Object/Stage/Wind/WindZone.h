#pragma once

#include "../../../Object/Common/ActorBase/ActorBase.h"

// 上昇気流の生成パラメータ
struct WindZoneParam {
	Vector3 pos;										// 足元の座標（ここから direction の向きに気流が伸びる）
	Vector3 direction = Vector3(0.0f, 1.0f, 0.0f);		// 風の向き（コンストラクタで正規化する。初期値は真上）
	float height;										// 気流の長さ（足元から先端まで）
	float radius;										// 気流の半径
	float power;										// 足元での風の強さ（1フレームあたりに足す速度）
	float maxRiseSpeed;									// 気流の中で出せる速度の上限
	float lifeTime = -1.0f;								// 消えるまでのフレーム数（-1なら消えない）
};

// 上昇気流
// 竜巻と同じく、その場に置いておくだけのアクター。
// 当たり判定（コライダー）は持たず、プレイヤー側から GetWindForce() で
// 「この座標でどれだけ風を受けるか」を聞きに来てもらう方式。
class WindZone
	: public ActorBase
{
public:

	WindZone(const WindZoneParam& param);
	~WindZone() override = default;

	// 読み込み処理
	void Load(void) override;

	/// <summary>
	/// 指定座標で受ける風の力
	/// </summary>
	/// <param name="pos">調べたい座標（プレイヤーの座標など）</param>
	/// <returns>上向きの力。気流の外・停止中なら0ベクトル</returns>
	Vector3 GetWindForce(const Vector3& pos) const;

	// 指定座標が気流の中か
	bool IsInside(const Vector3& pos) const;

	// 気流の中で出せる上昇速度の上限
	float GetMaxRiseSpeed(void) const { return param.maxRiseSpeed; }

	// 気流のてっぺんの高さ（Y座標）
	float GetTopY(void) const { return param.pos.y + param.height; }

	// 気流を出す（止めていたものを再開する）
	void Activate(void);

	// 気流を止める（風車が壊れたときなど）
	void Deactivate(void);

	// 気流が出ているか
	bool IsActive(void) const { return isActive; }

	// 風生成
	void Spawn(const Vector3& pos, const Vector3& direction);

private:

	// 生成パラメータ
	WindZoneParam param;

	// 気流が出ているか
	bool isActive;

	// 残り時間（lifeTime が -1 なら使わない）
	float lifeTimer;

	// 螺旋の回転角（見た目用）
	float spin;

	// 更新
	void SubUpdate(void) override;

	// 描画（仮の見た目）
	void SubDraw(void) override;

	// 気流中にいるかの判定し、軸に沿った位置を計算
	bool CalcAxisT(const Vector3& pos, float& outT) const;

	// 螺旋の回る速さ（1フレームあたりのラジアン）
	static constexpr float SPIN_SPEED = 0.08f;
	// 螺旋の本数
	static constexpr int SPIRAL_NUM = 4;
	// 螺旋1本あたりの区切り数
	static constexpr int SPIRAL_DIV = 32;
	// 螺旋が下から上までに何周するか
	static constexpr float SPIRAL_TURN = 2.0f;
	// カプセルの透明度（0から255）
	static constexpr int BODY_ALPHA = 40;
};
