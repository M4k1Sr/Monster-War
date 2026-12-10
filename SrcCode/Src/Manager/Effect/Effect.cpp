#include "Effect.h"

#include <DxLib.h>
#include <algorithm>
#include <cmath>
#include <initializer_list>

#include "EffectManager.h"

namespace
{
	using TEX = Fx::TEX;
	using BLEND = Fx::BLEND;
	using SHAPE = Fx::SHAPE;
	using COLOR = Fx::COLOR;
	using GROUP = TimeScale::GROUP;

#pragma region 色

	const unsigned int ICE = 0x9fe8ff;		// 氷
	const unsigned int ICE_DEEP = 0x4fb8ff;	// 濃い氷
	const unsigned int WIND = 0xd8f4ff;		// 風
	const unsigned int SNOW = 0xffffff;		// 雪
	const unsigned int WEAK = 0xffa030;		// 弱点（UIの強調色と同じオレンジ）
	const unsigned int WARN = 0xff4a3a;		// 危険の予兆
	const unsigned int HURT = 0xff6050;		// 被ダメージ
	const unsigned int GOLD = 0xffe080;		// ジャスト回避
	const unsigned int DUST = 0xe0e8f0;		// 土ぼこり・雪煙

#pragma endregion

	// よく使う設定をまとめて作る
	Fx::PARTICLE Make(TEX tex, BLEND blend, SHAPE shape, GROUP group)
	{
		Fx::PARTICLE p;
		p.tex = tex;
		p.blend = blend;
		p.shape = shape;
		p.group = group;
		return p;
	}

	// 続けて出すもの用：スロー中は出す数も減らす（減らさないと、ゆっくり消えるぶん溜まりすぎる）
	void EmitLoop(const Fx::PARTICLE& p)
	{
		const float ts = TimeScale::GetTimeScale(p.group);
		if (ts <= 0.0f) { return; }
		if (ts < 1.0f && Fx::Rand(0.0f, 1.0f) > ts) { return; }
		Fx::Emit(p);
	}

	// 0.0〜1.0 で揺れる値（点滅・脈打ち用）。speed は1秒あたりの回数
	float Pulse(float speed)
	{
		const float sec = GetNowCount() / 1000.0f;
		return 0.5f + 0.5f * std::sin(sec * speed * DX_TWO_PI_F);
	}

	// 水平で長さ1の向き（作れなければ +Z）
	Vector3 FlatDir(const Vector3& v)
	{
		Vector3 d(v.x, 0.0f, v.z);
		if (d.LengthSq() <= 0.0001f) { return Vector3(0.0f, 0.0f, 1.0f); }
		return d.Normalized();
	}

	// 光の板を1つ出す（大きさが変わりながら消える）
	void Flash(const Vector3& pos, TEX tex, float sizeStart, float sizeEnd, float life, unsigned int color, float alpha, GROUP group)
	{
		Fx::PARTICLE p = Make(tex, BLEND::Add, SHAPE::Billboard, group);
		p.pos = pos;
		p.life = life;
		p.sizeStart = sizeStart;
		p.sizeEnd = sizeEnd;
		p.colorStart = COLOR::Hex(color, alpha);
		p.colorEnd = COLOR::Hex(color, 0.0f);
		p.rot = Fx::Rand(0.0f, DX_TWO_PI_F);
		Fx::Emit(p);
	}

	// 決まった向きの輪を1つ出す（広がりながら消える）
	void FlatWave(const Vector3& pos, const Vector3& normal, float sizeStart, float sizeEnd, float life, unsigned int color, float alpha, GROUP group)
	{
		Fx::PARTICLE p = Make(TEX::Wave, BLEND::Add, SHAPE::Flat, group);
		p.pos = pos;
		p.normal = normal;
		p.life = life;
		p.sizeStart = sizeStart;
		p.sizeEnd = sizeEnd;
		p.colorStart = COLOR::Hex(color, alpha);
		p.colorEnd = COLOR::Hex(color, 0.0f);
		Fx::Emit(p);
	}

	// 火花を飛び散らせる
	void Sparks(const Vector3& pos, const Vector3& baseDir, float spread, int num, float speedMin, float speedMax,
		float size, float life, unsigned int color, GROUP group, float drag = 0.08f)
	{
		for (int i = 0; i < num; i++) {
			Fx::PARTICLE p = Make(TEX::Spark, BLEND::Add, SHAPE::Stretch, group);
			const Vector3 dir = (baseDir + Fx::RandDir() * spread).Normalized();
			p.pos = pos;
			p.vel = dir * Fx::Rand(speedMin, speedMax);
			p.drag = drag;
			p.stretch = 2.0f;
			p.life = life * Fx::Rand(0.7f, 1.2f);
			p.sizeStart = size;
			p.sizeEnd = size * 0.3f;
			p.colorStart = COLOR::Hex(color, 1.0f);
			p.colorEnd = COLOR::Hex(color, 0.0f);
			Fx::Emit(p);
		}
	}

	// 氷の破片を飛び散らせる
	void Shards(const Vector3& pos, const Vector3& baseDir, float spread, int num, float speedMin, float speedMax,
		float size, float life, GROUP group)
	{
		for (int i = 0; i < num; i++) {
			Fx::PARTICLE p = Make(TEX::Shard, BLEND::Alpha, SHAPE::Billboard, group);
			const Vector3 dir = (baseDir + Fx::RandDir() * spread).Normalized();
			p.pos = pos;
			p.vel = dir * Fx::Rand(speedMin, speedMax);
			p.gravity = -size * 0.02f;
			p.drag = 0.02f;
			p.life = life * Fx::Rand(0.7f, 1.2f);
			p.sizeStart = size * Fx::Rand(0.6f, 1.2f);
			p.sizeEnd = p.sizeStart * 0.4f;
			p.rot = Fx::Rand(0.0f, DX_TWO_PI_F);
			p.rotSpeed = Fx::Rand(-0.3f, 0.3f);
			p.colorStart = COLOR::Hex(ICE, 0.95f);
			p.colorEnd = COLOR::Hex(ICE_DEEP, 0.0f);
			Fx::Emit(p);
		}
	}

	// 煙・雪煙を出す
	void Smoke(const Vector3& pos, const Vector3& vel, float sizeStart, float sizeEnd, float life, unsigned int color, float alpha, GROUP group, float drag = 0.04f, bool isLoop = false)
	{
		Fx::PARTICLE p = Make(TEX::Smoke, BLEND::Alpha, SHAPE::Billboard, group);
		p.pos = pos;
		p.vel = vel;
		p.drag = drag;
		p.life = life * Fx::Rand(0.8f, 1.2f);
		p.sizeStart = sizeStart;
		p.sizeEnd = sizeEnd;
		p.rot = Fx::Rand(0.0f, DX_TWO_PI_F);
		p.rotSpeed = Fx::Rand(-0.02f, 0.02f);
		p.colorStart = COLOR::Hex(color, alpha);
		p.colorEnd = COLOR::Hex(color, 0.0f);
		p.fadeIn = 4.0f;
		if (isLoop) { EmitLoop(p); }
		else { Fx::Emit(p); }
	}
}

namespace Effect
{
#pragma region プレイヤー

	void SkyRiseCharge(const Vector3& feetPos, float rate)
	{
		rate = std::clamp(rate, 0.0f, 1.0f);
		const Vector3 ground = feetPos + Vector3(0.0f, 3.0f, 0.0f);
		const Vector3 up(0.0f, 1.0f, 0.0f);

		// 足元の輪（溜まるほど小さく・明るく）
		Fx::DrawFlat(ground, up, 260.0f - 120.0f * rate, COLOR::Hex(WIND, 0.3f + 0.5f * rate), TEX::Ring, rate * 6.0f);
		Fx::DrawFlat(ground, up, 200.0f, COLOR::Hex(WIND, 0.08f + 0.15f * rate), TEX::Disc);

		// まわりから足元へ吸い込まれる風の筋
		const int num = (rate >= 1.0f) ? 1 : 2;
		for (int i = 0; i < num; i++) {
			Fx::PARTICLE p = Make(TEX::Spark, BLEND::Add, SHAPE::Stretch, GROUP::Player);
			const Vector3 side = Fx::RandPerp(up) * Fx::Rand(120.0f, 200.0f);
			p.pos = ground + side + Vector3(0.0f, Fx::Rand(0.0f, 60.0f), 0.0f);
			p.vel = (ground - p.pos) / 14.0f;
			p.stretch = 2.5f;
			p.life = 14.0f;
			p.sizeStart = 7.0f;
			p.sizeEnd = 3.0f;
			p.colorStart = COLOR::Hex(WIND, 0.0f);
			p.colorEnd = COLOR::Hex(WIND, 0.9f);
			EmitLoop(p);
		}
	}

	void SkyRiseChargeMax(const Vector3& feetPos)
	{
		const Vector3 center = feetPos + Vector3(0.0f, 60.0f, 0.0f);
		Flash(center, TEX::Flare, 260.0f, 60.0f, 14.0f, WIND, 1.0f, GROUP::Player);
		FlatWave(feetPos + Vector3(0.0f, 5.0f, 0.0f), Vector3(0.0f, 1.0f, 0.0f), 80.0f, 380.0f, 18.0f, WIND, 0.9f, GROUP::Player);
	}

	void SkyRiseLaunch(const Vector3& feetPos)
	{
		const Vector3 up(0.0f, 1.0f, 0.0f);

		// 足元に広がる雪煙
		for (int i = 0; i < 24; i++) {
			const Vector3 side = Fx::RandPerp(up);
			Smoke(feetPos + side * 40.0f, side * Fx::Rand(8.0f, 14.0f) + up * Fx::Rand(0.0f, 2.0f),
				40.0f, 110.0f, 40.0f, DUST, 0.6f, GROUP::Player, 0.08f);
		}

		// 上へ吹き上がる風の筋
		for (int i = 0; i < 20; i++) {
			Fx::PARTICLE p = Make(TEX::Spark, BLEND::Add, SHAPE::Stretch, GROUP::Player);
			p.pos = feetPos + Fx::RandPerp(up) * Fx::Rand(10.0f, 80.0f);
			p.vel = up * Fx::Rand(18.0f, 32.0f) + Fx::RandPerp(up) * Fx::Rand(0.0f, 2.0f);
			p.drag = 0.03f;
			p.stretch = 3.0f;
			p.life = Fx::Rand(18.0f, 26.0f);
			p.sizeStart = 10.0f;
			p.sizeEnd = 3.0f;
			p.colorStart = COLOR::Hex(WIND, 1.0f);
			p.colorEnd = COLOR::Hex(WIND, 0.0f);
			Fx::Emit(p);
		}

		// 地面の衝撃波と光
		FlatWave(feetPos + up * 5.0f, up, 100.0f, 650.0f, 22.0f, WIND, 0.9f, GROUP::Player);
		Flash(feetPos + up * 40.0f, TEX::Flare, 320.0f, 80.0f, 10.0f, WIND, 1.0f, GROUP::Player);
	}

	void StormLaunch(const Vector3& pos, const Vector3& dir)
	{
		const Vector3 d = FlatDir(dir);
		const Vector3 center = pos - Vector3(0.0f, 45.0f, 0.0f);
		const Vector3 back = center - d * 60.0f;

		// 前へ吹き抜ける風の筋
		for (int i = 0; i < 18; i++) {
			Fx::PARTICLE p = Make(TEX::Spark, BLEND::Add, SHAPE::Stretch, GROUP::Player);
			p.pos = back + Fx::RandPerp(d) * Fx::Rand(0.0f, 60.0f);
			p.vel = d * Fx::Rand(26.0f, 42.0f) + Fx::RandPerp(d) * Fx::Rand(0.0f, 3.0f);
			p.drag = 0.06f;
			p.stretch = 2.5f;
			p.life = Fx::Rand(14.0f, 22.0f);
			p.sizeStart = 9.0f;
			p.sizeEnd = 3.0f;
			p.colorStart = COLOR::Hex(WIND, 1.0f);
			p.colorEnd = COLOR::Hex(WIND, 0.0f);
			Fx::Emit(p);
		}

		// 背中で弾ける風の輪
		FlatWave(back, d, 60.0f, 340.0f, 16.0f, WIND, 0.9f, GROUP::Player);
		Flash(back, TEX::Soft, 220.0f, 60.0f, 10.0f, WIND, 0.8f, GROUP::Player);

		// 後ろに残る雪煙
		for (int i = 0; i < 10; i++) {
			Smoke(back, d * -Fx::Rand(3.0f, 8.0f) + Fx::RandPerp(d) * Fx::Rand(1.0f, 4.0f),
				30.0f, 100.0f, 30.0f, SNOW, 0.45f, GROUP::Player);
		}
	}

	void GlideTrail(const Vector3& pos, const Vector3& vel)
	{
		// ほとんど止まっているときは出さない
		const Vector3 flat(vel.x, 0.0f, vel.z);
		if (flat.LengthSq() < 9.0f) { return; }

		// 体の左右（パラセールの端あたり）から細い光を残す
		const Vector3 side = flat.Cross(Vector3(0.0f, 1.0f, 0.0f)).Normalized() * 70.0f;
		const Vector3 base = pos + Vector3(0.0f, 40.0f, 0.0f);

		for (float s : { -1.0f, 1.0f }) {
			Fx::PARTICLE p = Make(TEX::Soft, BLEND::Add, SHAPE::Billboard, GROUP::Player);
			p.pos = base + side * s;
			p.life = 18.0f;
			p.sizeStart = 12.0f;
			p.sizeEnd = 0.0f;
			p.colorStart = COLOR::Hex(WIND, 0.4f);
			p.colorEnd = COLOR::Hex(WIND, 0.0f);
			EmitLoop(p);
		}
	}

	void BowCharge(const Vector3& bowPos, float rate)
	{
		rate = std::clamp(rate, 0.0f, 1.0f);

		// 矢先に集まる光（引き絞るほど大きく）
		Fx::DrawGlow(bowPos, 20.0f + 60.0f * rate, COLOR::Hex(ICE, 0.3f + 0.5f * rate));
		Fx::DrawGlow(bowPos, 50.0f * rate, COLOR::Hex(SNOW, 0.8f * rate), TEX::Flare, rate * 3.0f);

		// まわりから吸い込まれる小さな光
		if (rate < 1.0f && Fx::Rand(0.0f, 1.0f) < 0.3f + 0.7f * rate) {
			Fx::PARTICLE p = Make(TEX::Spark, BLEND::Add, SHAPE::Stretch, GROUP::Player);
			p.pos = bowPos + Fx::RandDir() * Fx::Rand(50.0f, 90.0f);
			p.vel = (bowPos - p.pos) / 10.0f;
			p.stretch = 2.0f;
			p.life = 10.0f;
			p.sizeStart = 4.0f;
			p.sizeEnd = 2.0f;
			p.colorStart = COLOR::Hex(ICE, 0.0f);
			p.colorEnd = COLOR::Hex(ICE, 1.0f);
			EmitLoop(p);
		}
	}

	void BowChargeMax(const Vector3& bowPos)
	{
		Flash(bowPos, TEX::Flare, 170.0f, 20.0f, 12.0f, SNOW, 1.0f, GROUP::Player);
		Flash(bowPos, TEX::Ring, 30.0f, 170.0f, 14.0f, ICE, 0.9f, GROUP::Player);
		Sparks(bowPos, Vector3(0.0f, 1.0f, 0.0f), 1.5f, 8, 4.0f, 8.0f, 4.0f, 12.0f, ICE, GROUP::Player);
	}

	void BowShoot(const Vector3& bowPos, const Vector3& dir, float power)
	{
		const Vector3 d = dir.Normalized();
		Flash(bowPos, TEX::Flare, 80.0f + 80.0f * power, 10.0f, 8.0f, SNOW, 1.0f, GROUP::Player);
		Sparks(bowPos, d, 0.35f, 6 + static_cast<int>(6 * power), 8.0f, 16.0f, 4.0f, 10.0f, ICE, GROUP::Player);

		// 強く引いたときは輪も出す
		if (power >= 0.9f) { FlatWave(bowPos + d * 20.0f, d, 30.0f, 140.0f, 10.0f, ICE, 0.9f, GROUP::Player); }
	}

	void ArrowTrail(const Vector3& pos, const Vector3& vel, float power)
	{
		const float speed = vel.Length();
		if (speed <= 0.0001f) { return; }

		// 速さの方向に伸びる光の線（ほぼその場に残る）
		Fx::PARTICLE p = Make(TEX::Line, BLEND::Add, SHAPE::Stretch, GROUP::Player);
		p.pos = pos;
		p.vel = vel * 0.02f;
		p.stretch = 60.0f;
		p.life = 10.0f;
		p.sizeStart = 5.0f + 4.0f * power;
		p.sizeEnd = 1.0f;
		p.colorStart = COLOR::Hex(ICE, 0.5f + 0.4f * power);
		p.colorEnd = COLOR::Hex(ICE_DEEP, 0.0f);
		EmitLoop(p);
	}

	void ArrowHit(const Vector3& pos, const Vector3& vel, bool isEnemy)
	{
		// 跳ね返る向き（飛んできた向きの逆）
		Vector3 back = vel * -1.0f;
		back = (back.LengthSq() > 0.0001f) ? back.Normalized() : Vector3(0.0f, 1.0f, 0.0f);

		if (isEnemy) {
			Shards(pos, back, 0.8f, 14, 5.0f, 12.0f, 16.0f, 30.0f, GROUP::Player);
			Flash(pos, TEX::Flare, 100.0f, 10.0f, 8.0f, SNOW, 1.0f, GROUP::Player);
			Flash(pos, TEX::Wave, 20.0f, 130.0f, 12.0f, ICE, 0.8f, GROUP::Player);
			return;
		}

		// 地面など：雪煙と小さな火花
		for (int i = 0; i < 8; i++) {
			Smoke(pos, (back + Fx::RandDir() * 0.7f).Normalized() * Fx::Rand(2.0f, 5.0f), 20.0f, 70.0f, 30.0f, DUST, 0.5f, GROUP::Player);
		}
		Sparks(pos, back, 0.7f, 6, 4.0f, 9.0f, 3.0f, 10.0f, SNOW, GROUP::Player);
	}

	void PlayerDamage(const Vector3& pos)
	{
		const Vector3 center = pos - Vector3(0.0f, 45.0f, 0.0f);
		Sparks(center, Vector3(0.0f, 0.3f, 0.0f), 1.0f, 12, 8.0f, 16.0f, 8.0f, 14.0f, HURT, GROUP::Player);
		Flash(center, TEX::Flare, 180.0f, 20.0f, 10.0f, 0xffd0c0, 1.0f, GROUP::Player);
		Flash(center, TEX::Ring, 40.0f, 220.0f, 14.0f, HURT, 0.9f, GROUP::Player);
	}

	void JustDodge(const Vector3& pos)
	{
		const Vector3 center = pos - Vector3(0.0f, 45.0f, 0.0f);
		const Vector3 up(0.0f, 1.0f, 0.0f);

		Flash(center, TEX::Flare, 420.0f, 40.0f, 20.0f, 0xfff6c0, 1.0f, GROUP::Player);
		Flash(center, TEX::Wave, 60.0f, 720.0f, 26.0f, GOLD, 0.8f, GROUP::Player);

		// 横に広がる光の筋
		for (int i = 0; i < 24; i++) {
			Fx::PARTICLE p = Make(TEX::Spark, BLEND::Add, SHAPE::Stretch, GROUP::Player);
			p.pos = center;
			p.vel = Fx::RandPerp(up) * Fx::Rand(20.0f, 30.0f) + up * Fx::Rand(-3.0f, 3.0f);
			p.drag = 0.1f;
			p.stretch = 2.0f;
			p.life = Fx::Rand(18.0f, 26.0f);
			p.sizeStart = 8.0f;
			p.sizeEnd = 2.0f;
			p.colorStart = COLOR::Hex(GOLD, 1.0f);
			p.colorEnd = COLOR::Hex(GOLD, 0.0f);
			Fx::Emit(p);
		}
	}

#pragma endregion

#pragma region ボス

	void WeakPointGlow(const Vector3& pos, float radius, const Vector3& holeDir, bool isAimable)
	{
		const float pulse = Pulse(1.2f);

		// ぼんやりした光（いつも）
		Fx::DrawGlow(pos, radius * (2.8f + 0.4f * pulse), COLOR::Hex(WEAK, 0.35f + 0.15f * pulse));

		// 穴の向きに輪を出す（正面から見ると丸く、横から見ると細く見える＝狙う向きのヒント）
		if (holeDir.LengthSq() > 0.0001f) {
			const float rot = GetNowCount() / 1000.0f;
			Fx::DrawFlat(pos, holeDir, radius * 2.4f, COLOR::Hex(WEAK, 0.6f), TEX::Ring, rot);
			Fx::DrawFlat(pos, holeDir, radius * 1.8f, COLOR::Hex(WEAK, 0.18f), TEX::Disc);
		}

		// 当たる角度にいるときは強く光らせる
		if (isAimable) {
			const float fast = Pulse(3.0f);
			Fx::DrawGlow(pos, radius * 3.5f, COLOR::Hex(0xfff0c0, 0.7f + 0.3f * fast), TEX::Flare, fast);
			Fx::DrawGlow(pos, radius * (2.6f + 0.6f * fast), COLOR::Hex(WEAK, 0.9f), TEX::Ring);
		}
	}

	void WeakPointHit(const Vector3& pos, float radius)
	{
		Flash(pos, TEX::Flare, radius * 6.0f, radius, 10.0f, 0xfff0c0, 1.0f, GROUP::Enemy);
		Flash(pos, TEX::Wave, radius, radius * 6.0f, 16.0f, WEAK, 0.9f, GROUP::Enemy);
		Sparks(pos, Vector3(0.0f, 1.0f, 0.0f), 1.2f, 16, 10.0f, 20.0f, 10.0f, 18.0f, WEAK, GROUP::Enemy);
		Shards(pos, Vector3(0.0f, 1.0f, 0.0f), 1.0f, 8, 6.0f, 12.0f, 30.0f, 30.0f, GROUP::Enemy);
	}

	void WeakPointBreak(const Vector3& pos, float radius)
	{
		Flash(pos, TEX::Flare, radius * 12.0f, radius * 2.0f, 18.0f, 0xfff0c0, 1.0f, GROUP::Enemy);
		Flash(pos, TEX::Wave, radius, radius * 10.0f, 20.0f, WEAK, 1.0f, GROUP::Enemy);
		Flash(pos, TEX::Wave, radius, radius * 16.0f, 32.0f, ICE, 0.7f, GROUP::Enemy);
		Sparks(pos, Vector3(0.0f, 1.0f, 0.0f), 1.5f, 40, 12.0f, 30.0f, 14.0f, 26.0f, WEAK, GROUP::Enemy, 0.05f);
		Shards(pos, Vector3(0.0f, 1.0f, 0.0f), 1.2f, 24, 8.0f, 20.0f, 50.0f, 45.0f, GROUP::Enemy);
		for (int i = 0; i < 10; i++) {
			Smoke(pos, Fx::RandDir() * Fx::Rand(3.0f, 8.0f), radius * 1.5f, radius * 4.0f, 45.0f, SNOW, 0.5f, GROUP::Enemy);
		}
	}

	void IcicleGrow(const Vector3& pos)
	{
		// まわりに漂う冷気
		if (Fx::Rand(0.0f, 1.0f) < 0.6f) {
			Smoke(pos + Fx::RandDir() * 40.0f, Fx::RandDir() * 1.0f + Vector3(0.0f, 0.5f, 0.0f), 40.0f, 110.0f, 26.0f, ICE, 0.35f, GROUP::Enemy, 0.04f, true);
		}

		// きらきら
		Fx::PARTICLE p = Make(TEX::Soft, BLEND::Add, SHAPE::Billboard, GROUP::Enemy);
		p.pos = pos + Fx::RandDir() * Fx::Rand(20.0f, 80.0f);
		p.vel = Vector3(0.0f, Fx::Rand(0.5f, 1.5f), 0.0f);
		p.life = 20.0f;
		p.sizeStart = 18.0f;
		p.sizeEnd = 0.0f;
		p.colorStart = COLOR::Hex(SNOW, 0.8f);
		p.colorEnd = COLOR::Hex(ICE, 0.0f);
		EmitLoop(p);
	}

	void IcicleAimLine(const Vector3& from, const Vector3& to, float rate)
	{
		rate = std::clamp(rate, 0.0f, 1.0f);

		// 発射が近づくほど太く・濃く。最後の方は点滅させる
		float alpha = 0.2f + 0.5f * rate;
		if (rate > 0.7f) { alpha *= 0.55f + 0.45f * Pulse(6.0f); }

		Fx::DrawBeam(from, to, 6.0f + 18.0f * rate, COLOR::Hex(WARN, alpha));
		Fx::DrawBeam(from, to, 2.0f + 4.0f * rate, COLOR::Hex(0xffd0c0, alpha));

		// つららの先と、狙われている場所の印
		Fx::DrawGlow(from, 60.0f + 80.0f * rate, COLOR::Hex(WARN, 0.4f + 0.4f * rate));
		Fx::DrawGlow(to, 180.0f - 80.0f * rate, COLOR::Hex(WARN, alpha), TEX::Ring);
	}

	void IcicleTrail(const Vector3& pos, const Vector3& vel)
	{
		Smoke(pos, vel * 0.05f, 30.0f, 80.0f, 18.0f, ICE, 0.4f, GROUP::Enemy, 0.04f, true);

		Fx::PARTICLE p = Make(TEX::Soft, BLEND::Add, SHAPE::Billboard, GROUP::Enemy);
		p.pos = pos + Fx::RandDir() * 20.0f;
		p.life = 14.0f;
		p.sizeStart = 22.0f;
		p.sizeEnd = 0.0f;
		p.colorStart = COLOR::Hex(SNOW, 0.7f);
		p.colorEnd = COLOR::Hex(ICE, 0.0f);
		EmitLoop(p);
	}

	void IcicleBreak(const Vector3& pos)
	{
		Shards(pos, Vector3(0.0f, 1.0f, 0.0f), 1.2f, 16, 6.0f, 14.0f, 22.0f, 34.0f, GROUP::Enemy);
		for (int i = 0; i < 8; i++) {
			Smoke(pos, Fx::RandDir() * Fx::Rand(2.0f, 5.0f), 40.0f, 120.0f, 30.0f, ICE, 0.45f, GROUP::Enemy);
		}
		Flash(pos, TEX::Flare, 140.0f, 20.0f, 8.0f, SNOW, 1.0f, GROUP::Enemy);
	}

	void TornadoAppear(const Vector3& basePos, float radius, float rate)
	{
		rate = std::clamp(rate, 0.0f, 1.0f);
		const Vector3 ground = basePos + Vector3(0.0f, 30.0f, 0.0f);
		const Vector3 up(0.0f, 1.0f, 0.0f);

		// 地面で回る輪（だんだん縮んで濃くなる）
		Fx::DrawFlat(ground, up, radius * 2.0f * (1.6f - 0.6f * rate), COLOR::Hex(ICE, 0.3f + 0.4f * rate), TEX::Ring, rate * 10.0f);
		Fx::DrawFlat(ground, up, radius * 2.0f, COLOR::Hex(WARN, 0.1f + 0.2f * rate), TEX::Disc);

		// まわりから吸い込まれる雪煙
		for (int i = 0; i < 3; i++) {
			Fx::PARTICLE p = Make(TEX::Smoke, BLEND::Alpha, SHAPE::Billboard, GROUP::Enemy);
			p.isSwirl = true;
			p.swirlCenter = ground;
			p.swirlAngle = Fx::Rand(0.0f, DX_TWO_PI_F);
			p.swirlRadius = radius * Fx::Rand(1.2f, 2.0f);
			p.swirlRadiusSpeed = -radius / 40.0f;
			p.swirlAngleSpeed = 0.12f;
			p.swirlRiseSpeed = Fx::Rand(1.0f, 4.0f);
			p.life = 40.0f;
			p.sizeStart = 120.0f;
			p.sizeEnd = 60.0f;
			p.colorStart = COLOR::Hex(SNOW, 0.5f);
			p.colorEnd = COLOR::Hex(SNOW, 0.0f);
			p.fadeIn = 6.0f;
			EmitLoop(p);
		}
	}

	void TornadoBody(const Vector3& basePos, float radius, float height)
	{
		// 竜巻のまわりを回りながら上がっていく雪
		for (int i = 0; i < 4; i++) {
			Fx::PARTICLE p = Make(i % 2 == 0 ? TEX::Flake : TEX::Soft, BLEND::Alpha, SHAPE::Billboard, GROUP::Enemy);
			p.isSwirl = true;
			p.swirlCenter = basePos;
			p.swirlAngle = Fx::Rand(0.0f, DX_TWO_PI_F);
			p.swirlRadius = radius * Fx::Rand(0.7f, 1.1f);
			p.swirlRadiusSpeed = 0.6f;
			p.swirlHeight = Fx::Rand(0.0f, height * 0.9f);
			p.swirlAngleSpeed = Fx::Rand(0.06f, 0.1f);
			p.swirlRiseSpeed = Fx::Rand(6.0f, 14.0f);
			p.life = 50.0f;
			p.sizeStart = p.sizeEnd = Fx::Rand(30.0f, 60.0f);
			p.colorStart = COLOR::Hex(SNOW, 0.85f);
			p.colorEnd = COLOR::Hex(SNOW, 0.0f);
			p.fadeIn = 8.0f;
			EmitLoop(p);
		}

		// 足元で渦巻く雪煙
		Fx::PARTICLE p = Make(TEX::Smoke, BLEND::Alpha, SHAPE::Billboard, GROUP::Enemy);
		p.isSwirl = true;
		p.swirlCenter = basePos;
		p.swirlAngle = Fx::Rand(0.0f, DX_TWO_PI_F);
		p.swirlRadius = radius * 1.1f;
		p.swirlRadiusSpeed = 2.0f;
		p.swirlHeight = Fx::Rand(0.0f, 300.0f);
		p.swirlAngleSpeed = 0.08f;
		p.swirlRiseSpeed = 2.0f;
		p.life = 50.0f;
		p.sizeStart = 160.0f;
		p.sizeEnd = 320.0f;
		p.colorStart = COLOR::Hex(DUST, 0.35f);
		p.colorEnd = COLOR::Hex(DUST, 0.0f);
		p.fadeIn = 8.0f;
		EmitLoop(p);
	}

	void TornadoVanish(const Vector3& basePos, float radius, float height)
	{
		for (int i = 0; i < 40; i++) {
			const Vector3 side = Fx::RandPerp(Vector3(0.0f, 1.0f, 0.0f));
			const Vector3 pos = basePos + side * radius + Vector3(0.0f, Fx::Rand(0.0f, height), 0.0f);
			Smoke(pos, side * Fx::Rand(6.0f, 12.0f), 150.0f, 360.0f, 50.0f, SNOW, 0.5f, GROUP::Enemy);
		}
	}

	void RoarWave(const Vector3& headPos, bool isStrong)
	{
		const float size = isStrong ? 4200.0f : 2800.0f;

		Flash(headPos, TEX::Wave, 200.0f, size, 30.0f, ICE, 0.7f, GROUP::Enemy);
		FlatWave(headPos, Vector3(0.0f, 1.0f, 0.0f), 200.0f, size, 30.0f, ICE, 0.5f, GROUP::Enemy);

		// 吹き飛ぶ雪
		for (int i = 0; i < 30; i++) {
			Fx::PARTICLE p = Make(TEX::Flake, BLEND::Alpha, SHAPE::Billboard, GROUP::Enemy);
			p.pos = headPos;
			p.vel = Fx::RandDir() * Fx::Rand(15.0f, 35.0f);
			p.drag = 0.04f;
			p.life = 50.0f;
			p.sizeStart = p.sizeEnd = Fx::Rand(30.0f, 60.0f);
			p.rotSpeed = Fx::Rand(-0.2f, 0.2f);
			p.colorStart = COLOR::Hex(SNOW, 0.9f);
			p.colorEnd = COLOR::Hex(SNOW, 0.0f);
			Fx::Emit(p);
		}

		if (isStrong) { Flash(headPos, TEX::Flare, 1400.0f, 200.0f, 20.0f, SNOW, 1.0f, GROUP::Enemy); }
	}

	void RiseOmen(const Vector3& holePos, float topY, float radius)
	{
		const float pulse = Pulse(3.0f);
		const Vector3 top(holePos.x, topY, holePos.z);
		const Vector3 up(0.0f, 1.0f, 0.0f);

		// 突き上げてくる柱（ここに入ると当たる）
		Fx::DrawBeam(holePos, top, radius * 1.6f, COLOR::Hex(WARN, 0.12f + 0.1f * pulse));
		Fx::DrawBeam(holePos, top, radius * 0.3f, COLOR::Hex(WARN, 0.35f + 0.25f * pulse));

		// 出口の輪
		Fx::DrawFlat(holePos + up * 10.0f, up, radius * 2.2f * (1.0f + 0.1f * pulse), COLOR::Hex(WARN, 0.8f), TEX::Ring, GetNowCount() / 600.0f);
		Fx::DrawFlat(holePos + up * 10.0f, up, radius * 2.0f, COLOR::Hex(WARN, 0.25f), TEX::Disc);

		// 吹き上がる光
		for (int i = 0; i < 2; i++) {
			Fx::PARTICLE p = Make(TEX::Spark, BLEND::Add, SHAPE::Stretch, GROUP::Enemy);
			p.pos = holePos + Fx::RandPerp(up) * Fx::Rand(0.0f, radius);
			p.vel = up * Fx::Rand(25.0f, 45.0f);
			p.stretch = 3.0f;
			p.life = 40.0f;
			p.sizeStart = 16.0f;
			p.sizeEnd = 4.0f;
			p.colorStart = COLOR::Hex(WARN, 0.9f);
			p.colorEnd = COLOR::Hex(WARN, 0.0f);
			EmitLoop(p);
		}
	}

	void WarpBurst(const Vector3& pos, const Vector3& dir)
	{
		const Vector3 d = (dir.LengthSq() > 0.0001f) ? dir.Normalized() : Vector3(0.0f, 1.0f, 0.0f);

		Shards(pos, d, 0.8f, 30, 10.0f, 25.0f, 60.0f, 50.0f, GROUP::Enemy);
		for (int i = 0; i < 16; i++) {
			Smoke(pos + Fx::RandPerp(d) * Fx::Rand(0.0f, 600.0f), d * Fx::Rand(2.0f, 6.0f) + Fx::RandDir() * 3.0f,
				200.0f, 500.0f, 50.0f, SNOW, 0.5f, GROUP::Enemy);
		}
		Flash(pos, TEX::Flare, 1600.0f, 200.0f, 12.0f, ICE, 1.0f, GROUP::Enemy);
		FlatWave(pos, d, 300.0f, 2600.0f, 24.0f, ICE, 0.8f, GROUP::Enemy);
	}

	void BossDefeat(const Vector3& pos)
	{
		Flash(pos, TEX::Flare, 3200.0f, 400.0f, 30.0f, SNOW, 1.0f, GROUP::Enemy);
		Flash(pos, TEX::Wave, 500.0f, 5200.0f, 30.0f, ICE, 0.9f, GROUP::Enemy);
		Flash(pos, TEX::Wave, 300.0f, 3600.0f, 45.0f, WEAK, 0.7f, GROUP::Enemy);
		Shards(pos, Vector3(0.0f, 1.0f, 0.0f), 1.3f, 80, 15.0f, 40.0f, 80.0f, 70.0f, GROUP::Enemy);
		Sparks(pos, Vector3(0.0f, 1.0f, 0.0f), 1.5f, 40, 20.0f, 45.0f, 24.0f, 40.0f, GOLD, GROUP::Enemy, 0.03f);
		for (int i = 0; i < 20; i++) {
			Smoke(pos, Fx::RandDir() * Fx::Rand(5.0f, 14.0f), 300.0f, 900.0f, 70.0f, SNOW, 0.5f, GROUP::Enemy);
		}
	}

	void BossCrash(const Vector3& pos)
	{
		const Vector3 up(0.0f, 1.0f, 0.0f);

		for (int i = 0; i < 40; i++) {
			const Vector3 side = Fx::RandPerp(up);
			Smoke(pos + side * 300.0f, side * Fx::Rand(15.0f, 30.0f) + up * Fx::Rand(1.0f, 5.0f),
				250.0f, 700.0f, 60.0f, DUST, 0.6f, GROUP::Enemy, 0.05f);
		}
		FlatWave(pos + up * 20.0f, up, 400.0f, 4200.0f, 30.0f, SNOW, 0.8f, GROUP::Enemy);
		Shards(pos, up, 0.9f, 30, 10.0f, 25.0f, 70.0f, 50.0f, GROUP::Enemy);
	}

#pragma endregion
}
