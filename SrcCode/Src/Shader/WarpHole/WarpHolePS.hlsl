// ワープホール用 ピクセルシェーダー
// UV を極座標にして、ねじったノイズで渦を描く。外周に光るリング。
// 加算ブレンド前提（暗い色＝透明）

struct PS_INPUT
{
	float4 svPos : SV_POSITION;
	float2 uv    : TEXCOORD0;
};

struct PS_OUTPUT
{
	float4 color : SV_TARGET0;
};

cbuffer cbWarpHole : register(b4)
{
	float  g_Time;       // 経過時間（秒）
	float  g_OpenRate;   // 開き具合 0〜1
	float  g_Intensity;  // 明るさ
	float  g_Padding;
	float4 g_Color;      // 基本色
};

// ===== 調整用 =====
static const float PI2          = 6.2831853;
static const float CELLS        = 8.0;   // 円周方向のノイズの区切り数（増やすと筋が細かくなる）
static const float ROT_SPEED    = 0.15;  // 回転の速さ（1秒で何周）
static const float TWIST        = 0.12;  // ねじれの強さ（中心ほど強くねじる）
static const float FLOW_SPEED   = 1.2;   // 中心へ流れ込む速さ
static const float RADIAL_SCALE = 5.0;   // 半径方向の模様の細かさ
static const float RING_RADIUS  = 0.80;  // 光るリングの半径（板の半分を1とする）
static const float RING_WIDTH   = 0.06;  // リングの太さ

float Hash(float2 p)
{
	return frac(sin(dot(p, float2(127.1, 311.7))) * 43758.5453);
}

// x 方向に period で繰り返すノイズ（角度 0 と 1 の継ぎ目を消すため）
float Noise(float2 p, float period)
{
	float2 i = floor(p);
	float2 f = frac(p);
	float2 u = f * f * (3.0 - 2.0 * f);

	float x0 = fmod(i.x, period);
	float x1 = fmod(i.x + 1.0, period);

	float a = Hash(float2(x0, i.y));
	float b = Hash(float2(x1, i.y));
	float c = Hash(float2(x0, i.y + 1.0));
	float d = Hash(float2(x1, i.y + 1.0));

	return lerp(lerp(a, b, u.x), lerp(c, d, u.x), u.y);
}

// ノイズを4枚重ねる（細かさを倍、強さを半分ずつ）
float Fbm(float2 p, float period)
{
	float v = 0.0;
	float amp = 0.5;

	[unroll]
	for (int k = 0; k < 4; k++)
	{
		v += Noise(p, period) * amp;
		p *= 2.0;
		period *= 2.0;
		amp *= 0.5;
	}
	return v;
}

PS_OUTPUT main(PS_INPUT input)
{
	PS_OUTPUT output;

	// UV(0〜1) → 中心が0の座標(-1〜1)
	float2 c = input.uv * 2.0 - 1.0;
	float r = length(c);

	// 円の外は描かない
	clip(1.0 - r);

	// 角度を 0〜1 に
	float angle = atan2(c.y, c.x) / PI2 + 0.5;

	// ===== 渦 =====
	// 全体を回す ＋ 中心ほど強くねじる
	float swirl1 = angle + g_Time * ROT_SPEED + TWIST / (r + 0.15);
	float n1 = Fbm(float2(frac(swirl1) * CELLS, r * RADIAL_SCALE + g_Time * FLOW_SPEED), CELLS);

	// 逆回りの2枚目を重ねて厚みを出す
	float swirl2 = angle - g_Time * ROT_SPEED * 0.6 + TWIST * 0.5 / (r + 0.15);
	float n2 = Fbm(float2(frac(swirl2) * CELLS, r * RADIAL_SCALE * 1.3 + g_Time * FLOW_SPEED * 0.7 + 17.0), CELLS);

	float n = n1 * 0.65 + n2 * 0.35;

	// ===== 形 =====
	// リングの半径を模様でゆらして、縁を炎っぽくする
	float ringR = RING_RADIUS + (n - 0.5) * 0.08;

	float ring = smoothstep(ringR - RING_WIDTH, ringR, r)
	           * (1.0 - smoothstep(ringR, ringR + RING_WIDTH * 0.6, r));

	// リングの内側（本体）
	float body = 1.0 - smoothstep(ringR - 0.05, ringR + 0.02, r);

	// リングの外のぼんやりした光
	float glow = saturate(1.0 - abs(r - ringR) / 0.2);
	glow *= glow;

	// 筋の濃淡
	float streak = smoothstep(0.35, 0.75, n);

	// ===== 色 =====
	float3 deep = g_Color.rgb * 0.15;
	float3 mid  = g_Color.rgb;
	float3 hi   = lerp(g_Color.rgb, float3(1.0, 1.0, 1.0), 0.7);

	float3 col = lerp(deep, mid, streak) * body;

	// 筋の明るいところに白っぽいハイライト
	col += hi * pow(n, 3.0) * 1.5 * body;

	// 光るリング（模様でちらつかせる）
	col += hi * ring * (0.7 + 0.6 * n) * 2.0;

	// 外側の光
	col += mid * glow * 0.4;

	// 板の端で必ず0にする
	col *= 1.0 - smoothstep(0.92, 1.0, r);

	col *= g_Intensity * g_OpenRate;

	// 加算なので、色だけで明るさを決める
	output.color = float4(col, 1.0);

	return output;
}
