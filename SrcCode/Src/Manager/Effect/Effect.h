#pragma once

#include "../../Common/Vector3.h"

// ゲームで使うエフェクトの一覧（中身は EffectManager のパーティクルで作っている）
// ・「〇〇Burst / 〇〇Hit」など1回だけのもの　 → その瞬間に1回呼ぶ
// ・「〇〇Charge / 〇〇Glow / 〇〇Line」など続くもの → 出している間、毎フレーム呼ぶ
// ・見た目の調整は Effect.cpp の数値をいじる
namespace Effect
{
#pragma region プレイヤー

	/// <summary>スカイライズの溜め（毎フレーム）</summary>
	/// <param name="feetPos">足元</param>
	/// <param name="rate">溜まり具合（0.0〜1.0）</param>
	void SkyRiseCharge(const Vector3& feetPos, float rate);

	/// <summary>スカイライズの溜めが完了した瞬間</summary>
	void SkyRiseChargeMax(const Vector3& feetPos);

	/// <summary>スカイライズで飛び上がった瞬間</summary>
	void SkyRiseLaunch(const Vector3& feetPos);

	/// <summary>前進スキル（ストーム）を使った瞬間</summary>
	/// <param name="pos">プレイヤーの位置</param>
	/// <param name="dir">進む向き</param>
	void StormLaunch(const Vector3& pos, const Vector3& dir);

	/// <summary>滑空中の風の筋（毎フレーム）</summary>
	/// <param name="pos">プレイヤーの位置</param>
	/// <param name="vel">プレイヤーの速度</param>
	void GlideTrail(const Vector3& pos, const Vector3& vel);

	/// <summary>弓の溜め（毎フレーム）</summary>
	/// <param name="bowPos">弓（矢を出す位置）</param>
	/// <param name="rate">引き絞り具合（0.0〜1.0）</param>
	void BowCharge(const Vector3& bowPos, float rate);

	/// <summary>弓を引き絞りきった瞬間</summary>
	void BowChargeMax(const Vector3& bowPos);

	/// <summary>矢を放った瞬間</summary>
	void BowShoot(const Vector3& bowPos, const Vector3& dir, float power);

	/// <summary>矢の軌跡（飛んでいる間、毎フレーム）</summary>
	void ArrowTrail(const Vector3& pos, const Vector3& vel, float power);

	/// <summary>矢が当たった瞬間</summary>
	/// <param name="isEnemy">true = 敵の体、false = 地面など</param>
	void ArrowHit(const Vector3& pos, const Vector3& vel, bool isEnemy);

	/// <summary>プレイヤーがダメージを受けた瞬間</summary>
	void PlayerDamage(const Vector3& pos);

	/// <summary>ジャスト回避が決まった瞬間</summary>
	void JustDodge(const Vector3& pos);

#pragma endregion

#pragma region ボス

	/// <summary>弱点の光（毎フレーム）</summary>
	/// <param name="pos">弱点の位置</param>
	/// <param name="radius">弱点の半径</param>
	/// <param name="holeDir">穴の向き</param>
	/// <param name="isAimable">今の位置から当たる角度か</param>
	void WeakPointGlow(const Vector3& pos, float radius, const Vector3& holeDir, bool isAimable);

	/// <summary>弱点に矢が当たった瞬間</summary>
	void WeakPointHit(const Vector3& pos, float radius);

	/// <summary>弱点が壊れた瞬間</summary>
	void WeakPointBreak(const Vector3& pos, float radius);

	/// <summary>つららが生えている途中の冷気（毎フレーム）</summary>
	void IcicleGrow(const Vector3& pos);

	/// <summary>つららの狙いの予兆ライン（照準中、毎フレーム）</summary>
	/// <param name="from">つららの位置</param>
	/// <param name="to">狙っている位置</param>
	/// <param name="rate">発射までの進み具合（0.0〜1.0）</param>
	void IcicleAimLine(const Vector3& from, const Vector3& to, float rate);

	/// <summary>飛んでいるつららの冷気の尾（毎フレーム）</summary>
	void IcicleTrail(const Vector3& pos, const Vector3& vel);

	/// <summary>つららが砕けた瞬間</summary>
	void IcicleBreak(const Vector3& pos);

	/// <summary>竜巻が出る前の渦（出現中、毎フレーム）</summary>
	/// <param name="basePos">足元</param>
	/// <param name="radius">竜巻の半径</param>
	/// <param name="rate">出現の進み具合（0.0〜1.0）</param>
	void TornadoAppear(const Vector3& basePos, float radius, float rate);

	/// <summary>竜巻のまわりを舞う雪（毎フレーム）</summary>
	void TornadoBody(const Vector3& basePos, float radius, float height);

	/// <summary>竜巻が消えた瞬間（散らばる）</summary>
	void TornadoVanish(const Vector3& basePos, float radius, float height);

	/// <summary>咆哮の衝撃波（咆哮中、何回か呼ぶ）</summary>
	/// <param name="headPos">頭の位置</param>
	/// <param name="isStrong">形態変化のときの強い咆哮か</param>
	void RoarWave(const Vector3& headPos, bool isStrong);

	/// <summary>下から突き上げてくる予兆の柱（予兆中、毎フレーム）</summary>
	/// <param name="holePos">出口のホールの位置</param>
	/// <param name="topY">突き上げてくる一番上の高さ</param>
	/// <param name="radius">柱の太さ</param>
	void RiseOmen(const Vector3& holePos, float topY, float radius);

	/// <summary>ボスがホールから出てきた・入った瞬間の氷しぶき</summary>
	/// <param name="pos">ホールの位置</param>
	/// <param name="dir">出てくる向き</param>
	void WarpBurst(const Vector3& pos, const Vector3& dir);

	/// <summary>ボスを倒した瞬間</summary>
	void BossDefeat(const Vector3& pos);

	/// <summary>倒したボスが地面に落ちた瞬間</summary>
	void BossCrash(const Vector3& pos);

#pragma endregion
}
