// ワープホール用 頂点シェーダー（DrawPolygonIndexed3DToShader 用）
// 頂点はワールド座標で渡しているので、ビュー → 射影だけ掛ける

struct VS_INPUT
{
	float3 Position    : POSITION0;
	float4 SubPosition : POSITION1;
	float3 Normal      : NORMAL0;
	float3 Tangent     : TANGENT0;
	float3 Binormal    : BINORMAL0;
	float4 Diffuse     : COLOR0;
	float4 Specular    : COLOR1;
	float2 TexCoords0  : TEXCOORD0;
	float2 TexCoords1  : TEXCOORD1;
};

struct VS_OUTPUT
{
	float4 svPos : SV_POSITION;
	float2 uv    : TEXCOORD0;
};

// DXLib が用意している基本の定数バッファ
struct DX_D3D11_VS_CONST_BUFFER_BASE
{
	float4 AntiViewportMatrix[4];
	float4 ProjectionMatrix[4];
	float4 ViewMatrix[3];
	float4 LocalWorldMatrix[3];

	float4 ToonOutLineSize;
	float  DiffuseSource;
	float  SpecularSource;
	float  MulSpecularColor;
	float  Padding;
};

cbuffer cbD3D11_CONST_BUFFER_VS_BASE : register(b1)
{
	DX_D3D11_VS_CONST_BUFFER_BASE g_Base;
};

VS_OUTPUT main(VS_INPUT input)
{
	VS_OUTPUT output;

	float4 worldPos = float4(input.Position, 1.0);

	// ビュー変換
	float4 viewPos;
	viewPos.x = dot(worldPos, g_Base.ViewMatrix[0]);
	viewPos.y = dot(worldPos, g_Base.ViewMatrix[1]);
	viewPos.z = dot(worldPos, g_Base.ViewMatrix[2]);
	viewPos.w = 1.0;

	// 射影変換
	output.svPos.x = dot(viewPos, g_Base.ProjectionMatrix[0]);
	output.svPos.y = dot(viewPos, g_Base.ProjectionMatrix[1]);
	output.svPos.z = dot(viewPos, g_Base.ProjectionMatrix[2]);
	output.svPos.w = dot(viewPos, g_Base.ProjectionMatrix[3]);

	output.uv = input.TexCoords0;

	return output;
}
