#include "WindZone.h"

#include <algorithm>
#include <cmath>

#include "../../../Utility/Utility.h"
#include "../../../Application/Application.h"

// リボンのテクスチャ（全部の気流で共有）
int WindZone::ribbonTexture = -1;
int WindZone::ribbonTextureUser = 0;

WindZone::WindZone(const WindZoneParam& param)
	: ActorBase()
	, param(param)
	, isActive(true)
	, lifeTimer(param.lifeTime)
	, animTime(0.0f)
{
	trans.pos = param.pos;

	// 風の向きを正規化（長さ0なら真上にしておく）
	const float dirLen = this->param.direction.Length();
	if (dirLen > 0.0001f) { this->param.direction = this->param.direction / dirLen; }
	else { this->param.direction = Vector3(0.0f, 1.0f, 0.0f); }
}

void WindZone::Load(void)
{
	// 動かない静的オブジェクトとして扱う
	SetColliderMobility(COLLIDER_MOBILITY::Static);

	// 当たっても押し出さない（そもそもコライダーは持たない）
	SetContactResponseEnabled(false);

	// リボンのテクスチャがまだなければ1回だけ作る
	if (ribbonTexture == -1) { ribbonTexture = CreateRibbonTexture(); }
	ribbonTextureUser++;
}

#pragma region 判定

bool WindZone::CalcAxisT(const Vector3& pos, float& outT) const
{
	// 止まっている・長さが0なら気流はない
	if (!isActive || param.height <= 0.0f) { return false; }

	// 足元から軸に沿ってどれだけ進んだ位置か
	const float t = (pos - param.pos).Dot(param.direction);
	if (t < 0.0f || t > param.height) { return false; }

	// 軸上で一番近い点
	const Vector3 closest = param.pos + param.direction * t;

	// 軸からのズレ（軸に垂直な成分）
	const Vector3 offset = pos - closest;

	// 軸からの距離を2乗同士で比べる
	if (offset.Dot(offset) > param.radius * param.radius) { return false; }

	outT = t;
	return true;
}

Vector3 WindZone::GetWindForce(const Vector3& pos) const
{
	// 気流の外なら風はない
	float t = 0.0f;
	if (!CalcAxisT(pos, t)) { return Vector3(); }

	// 先端に近づくほど弱くする（先端で0）
	// 2乗にして、途中まではしっかり押し、先のほうでふわっと止まるようにする
	const float rate = std::clamp(t / param.height, 0.0f, 1.0f);
	const float power = param.power * (1.0f - rate * rate);

	return param.direction * power;
}

bool WindZone::IsInside(const Vector3& pos) const
{
	float t = 0.0f;
	return CalcAxisT(pos, t);
}

#pragma endregion

#pragma region 出す・止める

void WindZone::Spawn(const Vector3& pos, const Vector3& direction)
{
	// 風向きを正規化（長さがほぼ0なら向きが決まらないので真上にしておく）
	if (direction.LengthSq() > 0.0001f) { param.direction = direction.Normalized(); }
	else { param.direction = Vector3(0.0f, 1.0f, 0.0f); }

	// 座標の更新
	param.pos = pos;
	trans.pos = pos;
	trans.prevPos = pos;

	// 準備ができてから気流を出す
	Activate();
}

void WindZone::Activate(void)
{
	isActive = true;
	lifeTimer = param.lifeTime;
	SetIsDraw(true);
}

void WindZone::Deactivate(void)
{
	isActive = false;
	SetIsDraw(false);
}

#pragma endregion

#pragma region 主要関数

void WindZone::SubUpdate(void)
{
	if (!isActive) { return; }

	const float timeScale = GetTimeScale();

	// 見た目用の経過時間（大きくなりすぎないように適当なところで戻す）
	animTime += timeScale;
	if (animTime > 100000.0f) { animTime -= 100000.0f; }

	// 寿命があるなら減らして、0になったら止める
	if (param.lifeTime > 0.0f)
	{
		lifeTimer -= timeScale;
		if (lifeTimer <= 0.0f) { Deactivate(); }
	}
}

void WindZone::SubDraw(void)
{
	if (!isActive) { return; }

	// 出現・消滅のフェード
	const float fade = CalcFade();
	if (fade <= 0.0f) { return; }

	// 気流の向きに垂直な2本の軸
	Vector3 right, up2;
	CalcBasis(right, up2);

	// 半透明を重ねて描くので、ライティングとZバッファへの書き込みを切る
	SetUseLighting(FALSE);
	SetWriteZBuffer3D(FALSE);

	// テクスチャをなめらかに引き伸ばす（元の設定は覚えておいて最後に戻す）
	const int prevDrawMode = GetDrawMode();
	SetDrawMode(DX_DRAWMODE_BILINEAR);

	// ===== 後ろに伸びる白いもや（薄め）=====
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
	DrawFunnelLayer(right, up2, 1.0f, 45.0f, 0.05f, 6.0f, fade);
	DrawFunnelLayer(right, up2, 0.6f, 60.0f, -0.08f, -9.0f, fade);

	// ===== 細いスピード線 =====
	DrawSpeedLines(right, up2, fade);

	// ===== 渦を巻く白いリボン（メイン）=====
	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 255);
	DrawRibbons(right, up2, fade);

	// ===== 小さい粒 =====
	DrawDebris(right, up2, fade);

	// 描画設定を元に戻す
	SetDrawMode(prevDrawMode);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
	SetWriteZBuffer3D(TRUE);
	SetUseLighting(TRUE);

	// ===== デバッグ：気流の出発点・終点・向き =====
	if (App::GetIns().IsDrawDebug())
	{
		const Vector3 bottom = param.pos;
		const Vector3 top = param.pos + param.direction * param.height;

		const unsigned int startColor = GetColor(255, 0, 0);	// 出発点：赤
		const unsigned int endColor = GetColor(0, 120, 255);	// 終点：青

		DrawSphere3D(bottom.ToVECTOR(), 40.0f, 8, startColor, startColor, TRUE);
		DrawSphere3D(top.ToVECTOR(), 40.0f, 8, endColor, endColor, TRUE);

		// 足元から向きに沿って赤い線
		const Vector3 arrowEnd = bottom + param.direction * (param.radius * 2.0f);
		DrawLine3D(bottom.ToVECTOR(), arrowEnd.ToVECTOR(), startColor);

		// 本当の当たり判定（見た目は漏斗形でも、判定は太さ一定）
		DrawCapsule3D(bottom.ToVECTOR(), top.ToVECTOR(), param.radius, 8,
			GetColor(255, 255, 0), GetColor(255, 255, 0), FALSE);
	}
}

void WindZone::SubRelease(void)
{
	// 使っている気流がいなくなったらテクスチャを解放する
	ribbonTextureUser--;
	if (ribbonTextureUser <= 0 && ribbonTexture != -1)
	{
		DeleteGraph(ribbonTexture);
		ribbonTexture = -1;		// シーンを読み込み直したときにまた作れるように戻す
		ribbonTextureUser = 0;
	}
}

#pragma endregion

#pragma region 見た目（共通）

void WindZone::CalcBasis(Vector3& outRight, Vector3& outUp2) const
{
	const Vector3& dir = param.direction;

	// ほぼ真上・真下のときは外積が0になるので、真横を基準にする
	const Vector3 ref = (std::fabs(dir.y) > 0.99f)
		? Vector3(1.0f, 0.0f, 0.0f)
		: Vector3(0.0f, 1.0f, 0.0f);

	// 1本目：気流の向きと基準の両方に垂直な軸
	outRight = dir.Cross(ref).Normalized();

	// 2本目：気流の向きと1本目の両方に垂直な軸（どちらも長さ1なので正規化不要）
	outUp2 = outRight.Cross(dir);
}

Vector3 WindZone::CalcRingCenter(float rate, const Vector3& right, const Vector3& up2) const
{
	// 根元は動かず、先に行くほど大きくうねる
	const float wobbleAngle = rate * WOBBLE_FREQ + animTime * WOBBLE_SPEED;
	const float amp = param.radius * WOBBLE_RATE * rate;

	return param.pos
		+ param.direction * (param.height * rate)
		+ right * (std::sin(wobbleAngle) * amp)
		+ up2 * (std::cos(wobbleAngle * 0.7f) * amp);
}

float WindZone::CalcRingRadius(float rate) const
{
	// 根元は細く、すぐに広がって先は太い（漏斗の形）
	return param.radius * (BOTTOM_RADIUS_RATE + (1.0f - BOTTOM_RADIUS_RATE) * std::sqrt(rate));
}

float WindZone::CalcFade(void) const
{
	// 消えない気流（風車）は常に表示
	if (param.lifeTime <= 0.0f) { return 1.0f; }

	// 出てからの時間と、消えるまでの時間の短いほうでフェード
	const float elapsed = param.lifeTime - lifeTimer;
	const float fadeIn = std::clamp(elapsed / FADE_FRAME, 0.0f, 1.0f);
	const float fadeOut = std::clamp(lifeTimer / FADE_FRAME, 0.0f, 1.0f);

	return (std::min)(fadeIn, fadeOut);
}

float WindZone::CalcEdgeFade(float rate)
{
	// 根元と先端をなめらかに消す
	const float bottomFade = std::clamp(rate / 0.15f, 0.0f, 1.0f);
	const float topFade = std::clamp((1.0f - rate) / 0.25f, 0.0f, 1.0f);
	return bottomFade * topFade;
}

#pragma endregion

#pragma region 見た目：もや（漏斗の膜）

void WindZone::DrawFunnelLayer(const Vector3& right, const Vector3& up2,
	float radiusRate, float alpha, float bandSpeed, float twist, float fade)
{
	const int cols = SEG_NUM + 1;
	const int rows = RING_NUM + 1;

	// インデックスは形が変わらないので、最初に1回だけ作る
	if (funnelIndices.empty())
	{
		funnelIndices.reserve(RING_NUM * SEG_NUM * 6);
		for (int i = 0; i < RING_NUM; i++)
		{
			for (int j = 0; j < SEG_NUM; j++)
			{
				const unsigned short a = (unsigned short)(i * cols + j);
				const unsigned short b = (unsigned short)(a + 1);
				const unsigned short c = (unsigned short)(a + cols);
				const unsigned short d = (unsigned short)(c + 1);

				funnelIndices.push_back(a); funnelIndices.push_back(c); funnelIndices.push_back(b);
				funnelIndices.push_back(b); funnelIndices.push_back(c); funnelIndices.push_back(d);
			}
		}
	}

	funnelVertices.resize(rows * cols);

	for (int i = 0; i < rows; i++)
	{
		const float rate = (float)i / RING_NUM;
		const Vector3 center = CalcRingCenter(rate, right, up2);
		const float r = CalcRingRadius(rate) * radiusRate;
		const float edge = CalcEdgeFade(rate);

		for (int j = 0; j < cols; j++)
		{
			const float angle = DX_TWO_PI_F * j / SEG_NUM;

			// 円周上の向き
			const Vector3 offset = right * std::cos(angle) + up2 * std::sin(angle);

			// 斜めの筋（高さで角度をずらしてねじり、時間で回す）
			const float band = 0.5f + 0.5f * std::sin(angle * BAND_NUM + rate * twist - animTime * bandSpeed);

			// 筋のところだけ濃く見えるように、2乗でメリハリをつける
			const float a = alpha * edge * (0.2f + 0.8f * band * band) * fade;
			const int alphaByte = std::clamp((int)a, 0, 255);

			VERTEX3D& v = funnelVertices[i * cols + j];
			v.pos = (center + offset * r).ToVECTOR();
			v.norm = offset.ToVECTOR();
			v.dif = GetColorU8(225, 245, 255, alphaByte);
			v.spc = GetColorU8(0, 0, 0, 0);
			v.u = 0.0f; v.v = 0.0f;
			v.su = 0.0f; v.sv = 0.0f;
		}
	}

	DrawPolygonIndexed3D(
		funnelVertices.data(), (int)funnelVertices.size(),
		funnelIndices.data(), RING_NUM * SEG_NUM * 2,
		DX_NONE_GRAPH, TRUE);
}

#pragma endregion

#pragma region 見た目：リボン（メイン）

int WindZone::CreateRibbonTexture(void)
{
	// 画像ファイルは使わず、プログラムで作る
	// 幅方向（縦）に、真ん中が白くて濃く、ふちが透明なグラデーション
	// 長さ方向（横）は同じ色。長さ方向のフェードは頂点カラーでつける
	const int W = 8;
	const int H = 64;

	const int softImage = MakeARGB8ColorSoftImage(W, H);

	for (int y = 0; y < H; y++)
	{
		// 0：真ん中、1：ふち
		const float d = std::fabs(((y + 0.5f) / H) * 2.0f - 1.0f);

		// なめらかに薄くして、真ん中は少し広めに真っ白にする
		float a = 1.0f - d;
		a = a * a * (3.0f - 2.0f * a);
		a = std::clamp(a * 1.4f, 0.0f, 1.0f);

		for (int x = 0; x < W; x++)
		{
			DrawPixelSoftImage(softImage, x, y, 255, 255, 255, (int)(a * 255.0f));
		}
	}

	const int graph = CreateGraphFromSoftImage(softImage);
	DeleteSoftImage(softImage);

	return graph;
}

bool WindZone::CalcRibbonRange(int index, float& outHead, float& outTail) const
{
	const float seed = Fract(index * 0.618034f);

	float head = 0.0f;

	if (param.lifeTime > 0.0f)
	{
		// 寿命のある気流：出した瞬間から一斉に飛び出して、流れ切ったら終わり
		const float elapsed = param.lifeTime - lifeTimer;
		const float duration = param.lifeTime * RIBBON_LIFE_RATE;
		head = (elapsed - index * RIBBON_DELAY) / duration * (1.0f + RIBBON_TAIL);
	}
	else
	{
		// ずっと出ている気流：1本ずつずれて、端まで行ったらまた根元から
		const float speed = RIBBON_LOOP_SPEED * (0.8f + 0.4f * seed);
		head = Fract(animTime * speed + seed) * (1.0f + RIBBON_TAIL);
	}

	const float tail = head - RIBBON_TAIL;

	// まだ出ていない・もう流れ切った
	if (head <= 0.0f || tail >= 1.0f) { return false; }

	outHead = head;
	outTail = tail;
	return true;
}

void WindZone::DrawRibbons(const Vector3& right, const Vector3& up2, float fade)
{
	if (ribbonTexture == -1) { return; }

	const int pointNum = RIBBON_DIV + 1;

	// インデックスは形が変わらないので、最初に1回だけ作る
	if (ribbonIndices.empty())
	{
		ribbonIndices.reserve(RIBBON_DIV * 6);
		for (int p = 0; p < RIBBON_DIV; p++)
		{
			const unsigned short a = (unsigned short)(p * 2);
			const unsigned short b = (unsigned short)(a + 1);
			const unsigned short c = (unsigned short)(a + 2);
			const unsigned short d = (unsigned short)(a + 3);

			ribbonIndices.push_back(a); ribbonIndices.push_back(b); ribbonIndices.push_back(c);
			ribbonIndices.push_back(b); ribbonIndices.push_back(d); ribbonIndices.push_back(c);
		}
	}

	ribbonVertices.resize(pointNum * 2);

	// リボンをカメラの方に向けるため、カメラの位置を取っておく
	const Vector3 cameraPos = Vector3(GetCameraPosition());

	// 道筋の上の点を求める（s：気流の長さに対する割合）
	auto pathPoint = [&](float s, float angle0, float turns, float radiusRate)
	{
		const float angle = angle0 + DX_TWO_PI_F * turns * s + animTime * 0.02f;
		const float r = CalcRingRadius(s) * radiusRate;
		return CalcRingCenter(s, right, up2)
			+ right * (std::cos(angle) * r)
			+ up2 * (std::sin(angle) * r);
	};

	for (int k = 0; k < RIBBON_NUM; k++)
	{
		float head = 0.0f;
		float tail = 0.0f;
		if (!CalcRibbonRange(k, head, tail)) { continue; }

		// リボンごとのばらつき
		const float seed = Fract(k * 0.618034f);
		const float angle0 = seed * DX_TWO_PI_F * 3.0f;
		const float turns = RIBBON_TURNS * (0.8f + 0.4f * Fract(seed * 7.0f));
		const float radiusRate = 0.7f + 0.45f * Fract(seed * 3.7f);
		const float maxWidth = param.radius * RIBBON_WIDTH_RATE * (0.7f + 0.6f * Fract(seed * 5.1f));

		for (int p = 0; p < pointNum; p++)
		{
			// u：しっぽ(0)〜頭(1)
			const float u = (float)p / RIBBON_DIV;

			// 気流の上での位置（気流の外に出た部分は透明にする）
			const float rawS = tail + (head - tail) * u;
			const float s = std::clamp(rawS, 0.0f, 1.0f);
			const float inside = (rawS >= 0.0f && rawS <= 1.0f) ? 1.0f : 0.0f;

			// 道筋の点と、進む向き
			const float ds = 0.01f;
			const Vector3 pos = pathPoint(s, angle0, turns, radiusRate);
			const Vector3 tangent = pathPoint((std::min)(s + ds, 1.0f), angle0, turns, radiusRate)
				- pathPoint((std::max)(s - ds, 0.0f), angle0, turns, radiusRate);

			// 進む向きとカメラへの向きの両方に垂直な向き＝カメラから見たリボンの幅の向き
			Vector3 side = tangent.Cross(cameraPos - pos);
			if (side.LengthSq() < 0.0001f) { side = right; }
			side.Normalize();

			// しっぽは細く、頭の手前で一番太く、頭の先は少し丸める
			const float taper = std::sqrt(u) * std::clamp((1.0f - u) / 0.08f, 0.0f, 1.0f);
			const float halfWidth = maxWidth * taper * 0.5f;

			// しっぽほど薄く、気流の根元と先端でも薄く
			const float edge = std::clamp(s / 0.05f, 0.0f, 1.0f) * std::clamp((1.0f - s) / 0.3f, 0.0f, 1.0f);
			const float a = RIBBON_ALPHA * u * edge * inside * fade;
			const int alphaByte = std::clamp((int)a, 0, 255);

			for (int sideIndex = 0; sideIndex < 2; sideIndex++)
			{
				VERTEX3D& v = ribbonVertices[p * 2 + sideIndex];
				const float sign = (sideIndex == 0) ? -1.0f : 1.0f;

				v.pos = (pos + side * (halfWidth * sign)).ToVECTOR();
				v.norm = side.ToVECTOR();
				v.dif = GetColorU8(255, 255, 255, alphaByte);
				v.spc = GetColorU8(0, 0, 0, 0);
				v.u = u;
				v.v = (float)sideIndex;		// 幅方向：テクスチャの上端(0)〜下端(1)
				v.su = 0.0f; v.sv = 0.0f;
			}
		}

		DrawPolygonIndexed3D(
			ribbonVertices.data(), (int)ribbonVertices.size(),
			ribbonIndices.data(), RIBBON_DIV * 2,
			ribbonTexture, TRUE);
	}
}

#pragma endregion

#pragma region 見た目：スピード線・粒

void WindZone::DrawSpeedLines(const Vector3& right, const Vector3& up2, float fade)
{
	const unsigned int lineColor = GetColor(255, 255, 255);

	for (int k = 0; k < SPEEDLINE_NUM; k++)
	{
		const float seed = Fract(k * 0.618034f + 0.123f);

		// 線ごとの位置（気流の軸のまわり）
		const float angle = seed * DX_TWO_PI_F * 5.0f;
		const float r = param.radius * (0.2f + 1.0f * Fract(seed * 3.3f));
		const Vector3 offset = (right * std::cos(angle) + up2 * std::sin(angle)) * r;

		// 頭の位置
		float head = 0.0f;
		if (param.lifeTime > 0.0f)
		{
			// 寿命のある気流：出した瞬間に一気に流れる
			const float elapsed = param.lifeTime - lifeTimer;
			head = elapsed / (param.lifeTime * 0.6f) * (1.0f + SPEEDLINE_LEN)
				- Fract(seed * 9.0f) * 0.5f;
		}
		else
		{
			// ずっと出ている気流：ループ
			const float speed = SPEEDLINE_SPEED * (0.7f + 0.6f * Fract(seed * 2.1f));
			head = Fract(animTime * speed + seed) * (1.0f + SPEEDLINE_LEN);
		}

		const float tail = head - SPEEDLINE_LEN;
		if (head <= 0.0f || tail >= 1.0f) { continue; }

		const float s0 = std::clamp(tail, 0.0f, 1.0f);
		const float s1 = std::clamp(head, 0.0f, 1.0f);

		const Vector3 start = param.pos + param.direction * (param.height * s0) + offset;
		const Vector3 end = param.pos + param.direction * (param.height * s1) + offset;

		SetDrawBlendMode(DX_BLENDMODE_ALPHA, (int)(SPEEDLINE_ALPHA * fade));
		DrawLine3D(start.ToVECTOR(), end.ToVECTOR(), lineColor);
	}
}

void WindZone::DrawDebris(const Vector3& right, const Vector3& up2, float fade)
{
	const unsigned int debrisColor = GetColor(240, 250, 255);

	for (int k = 0; k < DEBRIS_NUM; k++)
	{
		// 粒ごとのばらつき（黄金比で散らすと偏りにくい）
		const float seed = Fract(k * 0.618034f);
		const float speedRate = 0.7f + 0.6f * Fract(seed * 3.1f);
		const float radiusRate = 0.75f + 0.35f * Fract(seed * 5.3f);

		// 根元から先端まで進んで、先端に着いたら根元に戻る
		const float rate = Fract(animTime * DEBRIS_RISE_SPEED * speedRate + seed);

		// 進みながら螺旋を描く
		const float angle = seed * DX_TWO_PI_F * 7.0f
			+ rate * DX_TWO_PI_F * DEBRIS_TURNS
			+ animTime * 0.05f;

		const float r = CalcRingRadius(rate) * radiusRate;
		const Vector3 pos = CalcRingCenter(rate, right, up2)
			+ right * (std::cos(angle) * r)
			+ up2 * (std::sin(angle) * r);

		const int debrisAlpha = (int)(200.0f * CalcEdgeFade(rate) * fade);
		SetDrawBlendMode(DX_BLENDMODE_ADD, debrisAlpha);
		DrawSphere3D(pos.ToVECTOR(), 6.0f, 4, debrisColor, debrisColor, TRUE);
	}
}

#pragma endregion
