#include "WarpDissolveShader.h"

#include <cmath>

#include "../../../pch.h"

#include "../../../Manager/Shader/ShaderResourceManager.h"

#include "../../../Manager/TimeScale/TimeScale.h"

WarpDissolveShader::WarpDissolveShader(SHADER_VERTEX_TYPE type) :
	ShaderBase(),
	vertexType(type),
	param{},
	constantBufferHandle(-1),
	elapsed(0.0f)
{
}

// シェーダーの初期化
void WarpDissolveShader::Init(void)
{
	ShaderResourceManager& manager = ShaderResourceManager::GetIns();

	// 頂点シェーダーは DefaultShader と同じものを使う（頂点タイプで切り替え）
	VERTEX_SHADER_TYPE useVertexShaderType = VERTEX_SHADER_TYPE::Default1Frame;
	useVertexShaderType = (VERTEX_SHADER_TYPE)((int)useVertexShaderType + (int)vertexType);

	manager.CreateVertexShader(useVertexShaderType);
	manager.CreatePixelShader(PIXEL_SHADER_TYPE::WarpDissolve);

	vertexShaderHandle = manager.GetVertexShader(useVertexShaderType);
	pixelShaderHandle = manager.GetPixelShader(PIXEL_SHADER_TYPE::WarpDissolve);

	// ピクセルシェーダー定数バッファ
	if (constantBufferHandle == -1) {
		constantBufferHandle = CreateShaderConstantBuffer(sizeof(PARAM));
	}

	// 初期値（最初は切らない）
	param.planePos[3] = 0.0f;
	SetGlowColor(0.25f, 0.60f, 1.00f, 2.0f);
	SetGlowWidth(200.0f);
	SetTintWidth(900.0f);
	SetNoise(1.0f / 120.0f, 80.0f);
}

// シェーダーの更新
void WarpDissolveShader::Update(void)
{
	elapsed += (1.0f / 60.0f) * TimeScale::Get();
}

// シェーダーを描画に適用
void WarpDissolveShader::Apply(void)
{
	// 通常のShaderを適用
	ShaderBase::Apply();

	if (constantBufferHandle < 0) { return; }

	// 描画する瞬間のカメラから、ビュー → ワールドの変換を作る
	// （PS には頂点シェーダーからビュー座標しか来ないので、ワールドに戻して使う）
	const MATRIX inv = MInverse(GetCameraViewMatrix());
	for (int r = 0; r < 3; r++) {
		for (int c = 0; c < 4; c++) {
			// HLSL で dot(float4(pos,1), 行) にするため、列を行として渡す
			param.invView[r][c] = inv.m[c][r];
		}
	}

	param.param[3] = elapsed;

	auto* buffer = static_cast<PARAM*>(GetBufferShaderConstantBuffer(constantBufferHandle));
	*buffer = param;

	// CPU側 → GPU側へ反映
	UpdateShaderConstantBuffer(constantBufferHandle);

	// WarpDissolvePS の register(b4) に設定
	SetShaderConstantBuffer(constantBufferHandle, DX_SHADERTYPE_PIXEL, BUFFER_REGISTER);
}

// シェーダーの設定リセット
void WarpDissolveShader::ResetApply(void)
{
	SetShaderConstantBuffer(-1, DX_SHADERTYPE_PIXEL, BUFFER_REGISTER);

	ShaderBase::ResetApply();
}

// シェーダー固有リソースの解放
void WarpDissolveShader::Release(void)
{
	if (constantBufferHandle >= 0) {
		DeleteShaderConstantBuffer(constantBufferHandle);
		constantBufferHandle = -1;
	}

	// ShaderResourceManagerから借りているShaderハンドル自体はDeleteしない
	ShaderBase::Release();
}

void WarpDissolveShader::StartCut(const VECTOR& pos, const VECTOR& keepDir)
{
	// 向きの長さが0だと面が決まらないので切らない
	const float len = std::sqrt(keepDir.x * keepDir.x + keepDir.y * keepDir.y + keepDir.z * keepDir.z);
	if (len < 0.0001f) {
		StopCut();
		return;
	}

	param.planePos[0] = pos.x;
	param.planePos[1] = pos.y;
	param.planePos[2] = pos.z;
	param.planePos[3] = 1.0f;

	param.planeNormal[0] = keepDir.x / len;
	param.planeNormal[1] = keepDir.y / len;
	param.planeNormal[2] = keepDir.z / len;
}
