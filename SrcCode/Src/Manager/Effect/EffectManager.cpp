#include "EffectManager.h"

#include <DxLib.h>
#include <algorithm>
#include <initializer_list>
#include <cmath>
#include <string>

namespace
{
	// テクスチャのファイル名（TEX の順番と合わせる）
	const char* TEX_FILE[static_cast<int>(EffectManager::TEX::Max)] =
	{
		"Soft.png",
		"Ring.png",
		"Wave.png",
		"Disc.png",
		"Flare.png",
		"Spark.png",
		"Line.png",
		"Smoke.png",
		"Shard.png",
		"Flake.png",
	};

	// 色の補間
	EffectManager::COLOR LerpColor(const EffectManager::COLOR& a, const EffectManager::COLOR& b, float t)
	{
		return EffectManager::COLOR(
			a.r + (b.r - a.r) * t,
			a.g + (b.g - a.g) * t,
			a.b + (b.b - a.b) * t,
			a.a + (b.a - a.a) * t
		);
	}

	// 頂点を1つ作る（ライティングは切っているので法線は何でもいい）
	VERTEX3D MakeVertex(const Vector3& pos, float u, float v, const EffectManager::COLOR& color)
	{
		VERTEX3D vt;
		vt.pos = pos.ToVECTOR();
		vt.norm = VGet(0.0f, 1.0f, 0.0f);
		vt.dif = GetColorU8(
			static_cast<int>(std::clamp(color.r, 0.0f, 1.0f) * 255.0f),
			static_cast<int>(std::clamp(color.g, 0.0f, 1.0f) * 255.0f),
			static_cast<int>(std::clamp(color.b, 0.0f, 1.0f) * 255.0f),
			255
		);
		vt.spc = GetColorU8(0, 0, 0, 0);
		vt.u = u;
		vt.v = v;
		vt.su = 0.0f;
		vt.sv = 0.0f;
		return vt;
	}
}

EffectManager::EffectManager(void) :
	ActorBase(),
	textures(),
	particles(),
	pending(),
	drawList(),
	isUpdated(false),
	isSnow(false)	// 雪は降らせない
{
	for (int& handle : textures) { handle = -1; }

	// 半透明の描画のタイミングで描く
	SetDrawType(ACTOR_DRAW_TYPE::Alpha);

	ins = this;
}

EffectManager::~EffectManager(void)
{
	if (ins == this) { ins = nullptr; }
}

void EffectManager::Load(void)
{
	const std::string dir = TEX_DIR;
	for (int i = 0; i < static_cast<int>(TEX::Max); i++) {
		textures[i] = LoadGraph((dir + TEX_FILE[i]).c_str());
	}

	particles.reserve(PARTICLE_MAX);
}

void EffectManager::SubInit(void)
{
	particles.clear();
	pending.clear();
	drawList.clear();
	isUpdated = false;
}

void EffectManager::SubUpdate(void)
{
	isUpdated = true;

	// 雪
	if (isSnow) { UpdateSnow(); }

	// パーティクルを動かす（後ろから消していくので、消すときは最後の要素と入れ替える）
	for (int i = static_cast<int>(particles.size()) - 1; i >= 0; i--) {

		LIVE& live = particles[i];
		PARTICLE& p = live.p;

		// グループごとのスロー倍率
		const float ts = TimeScale::GetTimeScale(p.group);

		live.age += ts;
		if (live.age >= p.life) {
			particles[i] = particles.back();
			particles.pop_back();
			continue;
		}

		p.rot += p.rotSpeed * ts;

		if (p.isSwirl) {
			// 中心のまわりを回りながら上がる
			p.swirlAngle += p.swirlAngleSpeed * ts;
			p.swirlRadius += p.swirlRadiusSpeed * ts;
			p.swirlHeight += p.swirlRiseSpeed * ts;

			p.pos = p.swirlCenter + Vector3(
				std::sin(p.swirlAngle) * p.swirlRadius,
				p.swirlHeight,
				std::cos(p.swirlAngle) * p.swirlRadius
			);
			continue;
		}

		p.vel.y += p.gravity * ts;
		if (p.drag > 0.0f) { p.vel *= (std::max)(0.0f, 1.0f - p.drag * ts); }
		p.pos += p.vel * ts;
	}
}

void EffectManager::SubDraw(void)
{
	// 更新があったフレームだけ、形の予約を入れ替える
	// （ポーズ中は更新されないので、止まる前の予約を描き続ける）
	if (isUpdated) {
		drawList.swap(pending);
		pending.clear();
		isUpdated = false;
	}

	// ===== 描画の設定 =====
	// 奥にあるものには隠れるが、自分は奥行きを書き込まない（重なっても欠けないように）
	SetUseZBuffer3D(TRUE);
	SetWriteZBuffer3D(FALSE);
	SetUseLighting(FALSE);
	SetUseBackCulling(FALSE);

	// 半透明 → 加算 の順に描く（加算はあとに描いたほうが綺麗に光る）
	for (BLEND pass : { BLEND::Alpha, BLEND::Add }) {

		for (const LIVE& live : particles) {

			const PARTICLE& p = live.p;
			if (p.blend != pass) { continue; }

			const float t = std::clamp(live.age / p.life, 0.0f, 1.0f);
			const float size = p.sizeStart + (p.sizeEnd - p.sizeStart) * t;
			if (size <= 0.0f) { continue; }

			COLOR color = LerpColor(p.colorStart, p.colorEnd, t);
			if (p.fadeIn > 0.0f) { color.a *= (std::min)(1.0f, live.age / p.fadeIn); }
			if (color.a <= 0.0f) { continue; }

			const Vector3& vecOrNormal = (p.shape == SHAPE::Flat) ? p.normal : p.vel;
			DrawOne(p.shape, p.tex, p.pos, vecOrNormal, size, p.rot, p.stretch, color, p.blend);
		}
	}

	// 形の予約は全部加算で描く
	for (const SHAPE_REQUEST& req : drawList) {
		const int handle = textures[static_cast<int>(req.tex)];
		if (handle == -1) { continue; }

		ApplyBlend(BLEND::Add, req.color);

		switch (req.shape) {
		case SHAPE::Billboard: DrawBillboardQuad(req.a, req.size, req.rot, handle); break;
		case SHAPE::Stretch:   DrawBeamQuad(req.a, req.b, req.size, handle, req.color); break;
		case SHAPE::Flat:      DrawFlatQuad(req.a, req.b, req.size, req.rot, handle, req.color); break;
		}
	}

	// ===== 元に戻す =====
	SetDrawBright(255, 255, 255);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	SetUseBackCulling(TRUE);
	SetUseLighting(TRUE);
	SetWriteZBuffer3D(TRUE);
}

void EffectManager::SubRelease(void)
{
	for (int& handle : textures) {
		if (handle != -1) { DeleteGraph(handle); handle = -1; }
	}

	particles.clear();
	pending.clear();
	drawList.clear();

	if (ins == this) { ins = nullptr; }
}

#pragma region 出す

void EffectManager::Emit(const PARTICLE& p)
{
	if (ins == nullptr) { return; }
	if (static_cast<int>(ins->particles.size()) >= PARTICLE_MAX) { return; }

	LIVE live;
	live.p = p;
	live.age = 0.0f;
	ins->particles.push_back(live);
}

void EffectManager::DrawGlow(const Vector3& pos, float size, const COLOR& color, TEX tex, float rot)
{
	if (ins == nullptr) { return; }
	ins->pending.push_back({ SHAPE::Billboard, tex, pos, Vector3(), size, rot, color });
}

void EffectManager::DrawBeam(const Vector3& from, const Vector3& to, float width, const COLOR& color, TEX tex)
{
	if (ins == nullptr) { return; }
	ins->pending.push_back({ SHAPE::Stretch, tex, from, to, width, 0.0f, color });
}

void EffectManager::DrawFlat(const Vector3& center, const Vector3& normal, float size, const COLOR& color, TEX tex, float rot)
{
	if (ins == nullptr) { return; }
	ins->pending.push_back({ SHAPE::Flat, tex, center, normal, size, rot, color });
}

void EffectManager::Clear(void)
{
	if (ins == nullptr) { return; }
	ins->particles.clear();
	ins->pending.clear();
	ins->drawList.clear();
}

#pragma endregion

#pragma region 乱数

float EffectManager::Rand(float min, float max)
{
	constexpr int RES = 100000;
	return min + (max - min) * (static_cast<float>(GetRand(RES)) / RES);
}

Vector3 EffectManager::RandDir(void)
{
	// 球の表面に均等に散らばるように
	const float z = Rand(-1.0f, 1.0f);
	const float a = Rand(0.0f, DX_TWO_PI_F);
	const float r = std::sqrt((std::max)(0.0f, 1.0f - z * z));
	return Vector3(r * std::cos(a), z, r * std::sin(a));
}

Vector3 EffectManager::RandPerp(const Vector3& axis)
{
	Vector3 n = axis.Normalized();
	const Vector3 ref = (std::fabs(n.y) < 0.99f) ? Vector3(0.0f, 1.0f, 0.0f) : Vector3(1.0f, 0.0f, 0.0f);
	const Vector3 u = ref.Cross(n).Normalized();
	const Vector3 v = n.Cross(u);
	const float a = Rand(0.0f, DX_TWO_PI_F);
	return u * std::cos(a) + v * std::sin(a);
}

#pragma endregion

void EffectManager::UpdateSnow(void)
{
	const Vector3 cam = GetCameraPosition();
	const float ts = TimeScale::GetTimeScale(TimeScale::GROUP::Other);
	if (ts <= 0.0f) { return; }

	for (int i = 0; i < SNOW_PER_FRAME; i++) {

		// スロー中は降らせる数も減らす
		if (ts < 1.0f && Rand(0.0f, 1.0f) > ts) { continue; }

		PARTICLE p;
		p.pos = cam + Vector3(
			Rand(-SNOW_RANGE, SNOW_RANGE),
			Rand(-SNOW_RANGE * 0.2f, SNOW_RANGE * 0.6f),
			Rand(-SNOW_RANGE, SNOW_RANGE)
		);
		p.vel = Vector3(Rand(1.0f, 3.0f), Rand(-4.0f, -2.5f), Rand(-1.0f, 1.0f));
		p.life = SNOW_LIFE;
		p.sizeStart = p.sizeEnd = Rand(8.0f, 16.0f);
		p.colorStart = COLOR(1.0f, 1.0f, 1.0f, 0.85f);
		p.colorEnd = COLOR(1.0f, 1.0f, 1.0f, 0.0f);
		p.fadeIn = 30.0f;
		p.rot = Rand(0.0f, DX_TWO_PI_F);
		p.rotSpeed = Rand(-0.03f, 0.03f);
		p.tex = TEX::Flake;
		p.blend = BLEND::Alpha;
		p.group = TimeScale::GROUP::Other;
		Emit(p);
	}
}

#pragma region 描画の部品

void EffectManager::DrawOne(SHAPE shape, TEX tex, const Vector3& pos, const Vector3& vecOrNormal, float size, float rot, float stretch, const COLOR& color, BLEND blend)const
{
	const int handle = textures[static_cast<int>(tex)];
	if (handle == -1) { return; }

	ApplyBlend(blend, color);

	switch (shape) {
	case SHAPE::Billboard:
		DrawBillboardQuad(pos, size, rot, handle);
		break;

	case SHAPE::Stretch: {
		// 進む向きの後ろに伸ばす（先頭が pos）
		const float speed = vecOrNormal.Length();
		if (speed <= 0.0001f) { DrawBillboardQuad(pos, size, rot, handle); break; }
		const Vector3 dir = vecOrNormal / speed;
		const float length = speed * stretch + size;
		DrawBeamQuad(pos - dir * length, pos, size, handle, color);
		break;
	}

	case SHAPE::Flat:
		DrawFlatQuad(pos, vecOrNormal, size, rot, handle, color);
		break;
	}
}

void EffectManager::DrawBillboardQuad(const Vector3& pos, float size, float rot, int handle)const
{
	DrawBillboard3D(pos.ToVECTOR(), 0.5f, 0.5f, size, rot, handle, TRUE);
}

void EffectManager::DrawBeamQuad(const Vector3& from, const Vector3& to, float width, int handle, const COLOR& color)const
{
	const Vector3 axis = to - from;
	if (axis.LengthSq() <= 0.0001f) { return; }

	// 帯の面がカメラを向くように、横の向きを決める
	const Vector3 cam = GetCameraPosition();
	const Vector3 mid = (from + to) * 0.5f;
	Vector3 side = axis.Cross(cam - mid);
	if (side.LengthSq() <= 0.0001f) { return; }
	side = side.Normalized() * (width * 0.5f);

	// 板ポリは頂点の色で色を付けるので、描画の明るさは元に戻しておく（色が二重に掛からないように）
	SetDrawBright(255, 255, 255);

	// u：from(0) → to(1)、v：横
	VERTEX3D v[6];
	v[0] = MakeVertex(from - side, 0.0f, 0.0f, color);
	v[1] = MakeVertex(to - side, 1.0f, 0.0f, color);
	v[2] = MakeVertex(from + side, 0.0f, 1.0f, color);
	v[3] = MakeVertex(from + side, 0.0f, 1.0f, color);
	v[4] = MakeVertex(to - side, 1.0f, 0.0f, color);
	v[5] = MakeVertex(to + side, 1.0f, 1.0f, color);

	DrawPolygon3D(v, 2, handle, TRUE);
}

void EffectManager::DrawFlatQuad(const Vector3& center, const Vector3& normal, float size, float rot, int handle, const COLOR& color)const
{
	if (normal.LengthSq() <= 0.0001f) { return; }

	// 法線に垂直な2つの向きを作って、rot だけ回す
	const Vector3 n = normal.Normalized();
	const Vector3 ref = (std::fabs(n.y) < 0.99f) ? Vector3(0.0f, 1.0f, 0.0f) : Vector3(1.0f, 0.0f, 0.0f);
	const Vector3 u0 = ref.Cross(n).Normalized();
	const Vector3 v0 = n.Cross(u0);

	const float c = std::cos(rot);
	const float s = std::sin(rot);
	const float h = size * 0.5f;
	const Vector3 u = (u0 * c + v0 * s) * h;
	const Vector3 w = (v0 * c - u0 * s) * h;

	// 板ポリは頂点の色で色を付ける
	SetDrawBright(255, 255, 255);

	VERTEX3D v[6];
	v[0] = MakeVertex(center - u - w, 0.0f, 0.0f, color);
	v[1] = MakeVertex(center + u - w, 1.0f, 0.0f, color);
	v[2] = MakeVertex(center - u + w, 0.0f, 1.0f, color);
	v[3] = MakeVertex(center - u + w, 0.0f, 1.0f, color);
	v[4] = MakeVertex(center + u - w, 1.0f, 0.0f, color);
	v[5] = MakeVertex(center + u + w, 1.0f, 1.0f, color);

	DrawPolygon3D(v, 2, handle, TRUE);
}

void EffectManager::ApplyBlend(BLEND blend, const COLOR& color)const
{
	const int alpha = static_cast<int>(std::clamp(color.a, 0.0f, 1.0f) * 255.0f);
	SetDrawBlendMode(blend == BLEND::Add ? DX_BLENDMODE_ADD : DX_BLENDMODE_ALPHA, alpha);

	// ビルボードは描画の明るさで色を付ける（板ポリは頂点の色で付ける）
	SetDrawBright(
		static_cast<int>(std::clamp(color.r, 0.0f, 1.0f) * 255.0f),
		static_cast<int>(std::clamp(color.g, 0.0f, 1.0f) * 255.0f),
		static_cast<int>(std::clamp(color.b, 0.0f, 1.0f) * 255.0f)
	);
}

#pragma endregion
