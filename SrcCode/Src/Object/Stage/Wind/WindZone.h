#pragma once

#include <vector>
#include <cmath>

#include "../../../Object/Common/ActorBase/ActorBase.h"

// 気流の生成パラメータ
struct WindZoneParam {
	Vector3 pos;										// 足元の座標（ここから direction の向きに気流が伸びる）
	Vector3 direction = Vector3(0.0f, 1.0f, 0.0f);		// 風の向き（コンストラクタで正規化する。初期値は真上）
	float height;										// 気流の長さ（足元から先端まで）
	float radius;										// 気流の半径
	float power;										// 足元での風の強さ（1フレームあたりに足す速度）
	float maxRiseSpeed;									// 気流の中で出せる速度の上限（風の向きの成分）
	float lifeTime = -1.0f;								// 消えるまでのフレーム数（-1なら消えない）
};

// 気流
// その場に置いておくだけのアクター。
// 当たり判定（コライダー）は持たず、プレイヤー側から GetWindForce() で
// 「この座標でどれだけ風を受けるか」を聞きに来てもらう方式。
// 向きは自由（縦の上昇気流・横向きの突風どちらにも使える）。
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
	/// <returns>風の向きの力。気流の外・停止中なら0ベクトル</returns>
	Vector3 GetWindForce(const Vector3& pos) const;

	// 指定座標が気流の中か
	bool IsInside(const Vector3& pos) const;

	// 気流の中で出せる速度の上限
	float GetMaxRiseSpeed(void) const { return param.maxRiseSpeed; }

	// 気流のてっぺんの高さ（Y座標。縦向きの気流用）
	float GetTopY(void) const { return param.pos.y + param.height; }

	/// <summary>
	/// 指定した場所・向きに気流を出す（長さ・太さ・強さ・時間は生成時の値を使う）
	/// </summary>
	/// <param name="pos">足元の座標</param>
	/// <param name="direction">風の向き（正規化しなくてよい）</param>
	void Spawn(const Vector3& pos, const Vector3& direction);

	// 気流を出す（止めていたものを再開する）
	void Activate(void);

	// 気流を止める
	void Deactivate(void);

	// 気流が出ているか
	bool IsActive(void) const { return isActive; }

private:

#pragma region 状態

	// 生成パラメータ
	WindZoneParam param;

	// 気流が出ているか
	bool isActive;

	// 残り時間（lifeTime が -1 なら使わない）
	float lifeTimer;

	// 見た目用の経過時間（TimeScale込み。うねりやリボンのアニメに使う）
	float animTime;

#pragma endregion

#pragma region 主要関数

	// 更新
	void SubUpdate(void) override;

	// 描画
	void SubDraw(void) override;

	// 解放
	void SubRelease(void) override;

#pragma endregion

#pragma region 判定

	/// <summary>
	/// 指定座標が気流の中にいるかを調べ、軸に沿った位置を求める
	/// </summary>
	/// <param name="pos">調べたい座標</param>
	/// <param name="outT">足元から軸に沿ってどれだけ進んだ位置か（中にいるときだけ書き込む）</param>
	/// <returns>気流の中ならtrue</returns>
	bool CalcAxisT(const Vector3& pos, float& outT) const;

#pragma endregion

#pragma region 見た目（共通）

	// 気流の向きに垂直な2本の軸を求める
	void CalcBasis(Vector3& outRight, Vector3& outUp2) const;

	// 高さの割合(0〜1)での中心（うねり込み）
	Vector3 CalcRingCenter(float rate, const Vector3& right, const Vector3& up2) const;

	// 高さの割合(0〜1)での半径（下が細く、上が太い）
	float CalcRingRadius(float rate) const;

	// 出現・消滅のフェード（0〜1）
	float CalcFade(void) const;

	// 根元と先端をぼかす割合（0〜1）
	static float CalcEdgeFade(float rate);

	// 小数部分を取り出す（0〜1でループさせる用）
	static float Fract(float x) { return x - std::floor(x); }

	// 漏斗の高さ方向の分割数
	static constexpr int RING_NUM = 16;
	// 漏斗の円周の分割数
	static constexpr int SEG_NUM = 28;
	// 根元の太さ（気流の半径に対する割合）
	static constexpr float BOTTOM_RADIUS_RATE = 0.35f;
	// うねりの大きさ（気流の半径に対する割合）
	static constexpr float WOBBLE_RATE = 0.12f;
	// うねりの細かさ
	static constexpr float WOBBLE_FREQ = 4.0f;
	// うねりの速さ
	static constexpr float WOBBLE_SPEED = 0.04f;
	// 出現・消滅のフェードのフレーム数
	static constexpr float FADE_FRAME = 20.0f;

#pragma endregion

#pragma region 見た目：もや（漏斗の膜）

	// 漏斗の膜の頂点（格子状。毎フレーム中身を書き換える）
	std::vector<VERTEX3D> funnelVertices;
	// 漏斗の膜のインデックス（形は変わらないので最初に1回だけ作る）
	std::vector<unsigned short> funnelIndices;

	// 漏斗状の半透明の膜を1枚描く
	void DrawFunnelLayer(const Vector3& right, const Vector3& up2,
		float radiusRate, float alpha, float bandSpeed, float twist, float fade);

	// 膜の筋の本数
	static constexpr int BAND_NUM = 3;

#pragma endregion

#pragma region 見た目：リボン（メイン）

	// リボンのテクスチャ（全部の気流で共有。画像ファイルではなくプログラムで作る）
	static int ribbonTexture;
	// リボンのテクスチャを使っている気流の数
	static int ribbonTextureUser;

	// リボンの頂点（使い回し）
	std::vector<VERTEX3D> ribbonVertices;
	// リボンのインデックス（形は変わらないので最初に1回だけ作る）
	std::vector<unsigned short> ribbonIndices;

	// ふちがぼけた白いリボン用テクスチャを作る
	static int CreateRibbonTexture(void);

	// リボンの頭としっぽの位置（気流の長さに対する割合）を求める。描かなくていいならfalse
	bool CalcRibbonRange(int index, float& outHead, float& outTail) const;

	// 渦を巻く白いリボンを描く
	void DrawRibbons(const Vector3& right, const Vector3& up2, float fade);

	// リボンの本数
	static constexpr int RIBBON_NUM = 6;
	// リボン1本の分割数
	static constexpr int RIBBON_DIV = 32;
	// リボンの長さ（気流の長さに対する割合）
	static constexpr float RIBBON_TAIL = 0.5f;
	// リボンが気流の端から端までに何周するか
	static constexpr float RIBBON_TURNS = 1.25f;
	// リボンの太さ（気流の半径に対する割合）
	static constexpr float RIBBON_WIDTH_RATE = 0.22f;
	// リボンの濃さ（0〜255）
	static constexpr float RIBBON_ALPHA = 230.0f;
	// 寿命のある気流で、リボンが流れ切るまでの時間（寿命に対する割合）
	static constexpr float RIBBON_LIFE_RATE = 0.75f;
	// 寿命のある気流で、リボンが1本ずつ遅れて出るフレーム数
	static constexpr float RIBBON_DELAY = 3.0f;
	// ずっと出ている気流で、リボンが進む速さ（1フレームあたりの割合）
	static constexpr float RIBBON_LOOP_SPEED = 0.006f;

#pragma endregion

#pragma region 見た目：スピード線・粒

	// 風の向きに流れる細いスピード線を描く
	void DrawSpeedLines(const Vector3& right, const Vector3& up2, float fade);

	// 巻き上げられる小さい粒を描く
	void DrawDebris(const Vector3& right, const Vector3& up2, float fade);

	// スピード線の本数
	static constexpr int SPEEDLINE_NUM = 16;
	// スピード線の長さ（気流の長さに対する割合）
	static constexpr float SPEEDLINE_LEN = 0.35f;
	// ずっと出ている気流で、スピード線が進む速さ
	static constexpr float SPEEDLINE_SPEED = 0.01f;
	// スピード線の濃さ（0〜255）
	static constexpr float SPEEDLINE_ALPHA = 170.0f;

	// 粒の数
	static constexpr int DEBRIS_NUM = 40;
	// 粒が進む速さ（1フレームで進む長さの割合）
	static constexpr float DEBRIS_RISE_SPEED = 0.006f;
	// 粒が端から端までに何周するか
	static constexpr float DEBRIS_TURNS = 3.0f;

#pragma endregion
};
