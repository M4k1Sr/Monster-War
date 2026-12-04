// ワープホールに入っていくモデル用ピクセルシェーダー
// DefaultPS と同じ描き方をベースに、ホールの面を越えた部分を消し、
// 面に近い部分を青く染めて、境目を光らせる。
// 頂点シェーダーは DefaultVS（1Frame / 4Frame / 8Frame …）をそのまま使う。
#include "../Common/VertexToPixelHeader.hlsli"
#define PS_INPUT VertexToPixelLit
#include "../Common/Pixel/PixelShader3DHeader.hlsli"
#include "../Common/Pixel/ModelPixelCommon.hlsli"

cbuffer cbWarpDissolve : register(b4)
{
    float4 g_InvView[3];    // ビュー座標 → ワールド座標の変換（DXLib の 4x3 と同じ並び）
    float4 g_PlanePos;      // xyz:ホールの中心  w:有効(1) / 無効(0)
    float4 g_PlaneNormal;   // xyz:残す側の向き  w:境目が光る幅
    float4 g_GlowColor;     // rgb:光の色  a:明るさ
    float4 g_Param;         // x:色が変わり始める距離  y:ノイズの細かさ  z:境目のガタガタの幅  w:時間
};

// 3D座標から 0〜1 の乱数
float Hash(float3 p)
{
    p = frac(p * 0.3183099 + 0.1);
    p *= 17.0;
    return frac(p.x * p.y * p.z * (p.x + p.y + p.z));
}

// なめらかな 3D ノイズ（0〜1）
float Noise(float3 x)
{
    float3 i = floor(x);
    float3 f = frac(x);
    f = f * f * (3.0 - 2.0 * f);

    return lerp(
        lerp(lerp(Hash(i + float3(0, 0, 0)), Hash(i + float3(1, 0, 0)), f.x),
             lerp(Hash(i + float3(0, 1, 0)), Hash(i + float3(1, 1, 0)), f.x), f.y),
        lerp(lerp(Hash(i + float3(0, 0, 1)), Hash(i + float3(1, 0, 1)), f.x),
             lerp(Hash(i + float3(0, 1, 1)), Hash(i + float3(1, 1, 1)), f.x), f.y),
        f.z);
}

// 2段重ねのノイズ
float Fbm(float3 p)
{
    return Noise(p) * 0.65 + Noise(p * 2.03 + 17.0) * 0.35;
}

// ビュー座標 → ワールド座標
float3 ViewToWorld(float3 vp)
{
    float4 v = float4(vp, 1.0);
    return float3(dot(v, g_InvView[0]), dot(v, g_InvView[1]), dot(v, g_InvView[2]));
}

float4 main(PS_INPUT i, bool isFront : SV_IsFrontFace) : SV_TARGET
{
    float4 tex = diffuseMapTexture.Sample(diffuseMapSampler, i.uv);
    float4 base = tex * i.diffuse;

    // ワープしていない間は DefaultPS と同じ
    if (g_PlanePos.w < 0.5)
    {
        float3 normalColor = CalcModelColor(base.rgb, i.vwPos, i.normal);
        normalColor = FinalizeModelColor(normalColor, i.vwPos);
        return float4(normalColor, base.a);
    }

    // ホールの面からの距離（＋：手前に残る側、－：ホールの向こう側）
    float3 wp = ViewToWorld(i.vwPos);
    float dist = dot(wp - g_PlanePos.xyz, g_PlaneNormal.xyz);

    // 境目をノイズでガタガタにする（時間で流れる）
    float n = Fbm(wp * g_Param.y + float3(0.0, g_Param.w * 1.5, g_Param.w));
    float edge = dist - (n - 0.5) * 2.0 * g_Param.z;

    // 面を越えた部分は描かない
    clip(edge);

    float3 glow = g_GlowColor.rgb * g_GlowColor.a;

    // 境目に近いほど 1 になる（光る部分）
    float rim = 1.0 - saturate(edge / max(g_PlaneNormal.w, 1.0));
    rim = rim * rim * rim;

    // 裏面 ＝ 切り口から見える体の内側。光の色で塗る
    if (!isFront)
    {
        return float4(glow * (0.5 + rim * 0.8), base.a);
    }

    float3 color = CalcModelColor(base.rgb, i.vwPos, i.normal);

    // ホールに近い部分ほど、明るさを残したまま光の色に染める
    float tint = 1.0 - saturate(edge / max(g_Param.x, 1.0));
    tint *= tint;
    float lum = dot(color, float3(0.299, 0.587, 0.114));
    float3 tinted = lum * g_GlowColor.rgb * 1.6 + glow * 0.15;
    color = lerp(color, tinted, tint * 0.85);

    color = FinalizeModelColor(color, i.vwPos);

    // 境目を光らせる（フォグの後に足して、遠くでも光って見えるように）
    color += glow * rim;

    return float4(color, base.a);
}
