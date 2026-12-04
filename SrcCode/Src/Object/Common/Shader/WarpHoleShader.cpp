#include "WarpHoleShader.h"

#include "../../../pch.h"

#include "../../../Manager/Shader/ShaderResourceManager.h"

WarpHoleShader::WarpHoleShader() :
	param{},
	constantBufferHandle(-1)
{
}

// シェーダーの初期化
void WarpHoleShader::Init(void)
{
	ShaderResourceManager& manager = ShaderResourceManager::GetIns();

	// 板ポリ用なので頂点タイプ（骨の数）による切り替えはなし
	manager.CreateVertexShader(VERTEX_SHADER_TYPE::WarpHole);
	manager.CreatePixelShader(PIXEL_SHADER_TYPE::WarpHole);

	// Shaderの取得
	vertexShaderHandle = manager.GetVertexShader(VERTEX_SHADER_TYPE::WarpHole);
	pixelShaderHandle = manager.GetPixelShader(PIXEL_SHADER_TYPE::WarpHole);

	// ピクセルシェーダー定数バッファ
	if (constantBufferHandle == -1) {
		constantBufferHandle = CreateShaderConstantBuffer(sizeof(PARAM));
	}

	// 初期値
	param.time = 0.0f;
	param.openRate = 0.0f;
	param.intensity = 1.6f;
	param.padding = 0.0f;
	SetColor(0.25f, 0.60f, 1.00f);
}

// シェーダーを描画に適用
void WarpHoleShader::Apply(void)
{
	// 通常のShaderを適用
	ShaderBase::Apply();

	// ピクセルシェーダー定数バッファ
	if (constantBufferHandle >= 0) {
		auto* buffer = static_cast<PARAM*>(GetBufferShaderConstantBuffer(constantBufferHandle));

		*buffer = param;

		// CPU側 → GPU側へ反映
		UpdateShaderConstantBuffer(constantBufferHandle);

		// WarpHolePS の register(b4) に設定
		SetShaderConstantBuffer(constantBufferHandle, DX_SHADERTYPE_PIXEL, BUFFER_REGISTER);
	}
}

// シェーダーの設定リセット
void WarpHoleShader::ResetApply(void)
{
	// 定数バッファを解除
	SetShaderConstantBuffer(-1, DX_SHADERTYPE_PIXEL, BUFFER_REGISTER);

	// Shader本体を解除
	ShaderBase::ResetApply();
}

// シェーダー固有リソースの解放
void WarpHoleShader::Release(void)
{
	if (constantBufferHandle >= 0) {
		DeleteShaderConstantBuffer(constantBufferHandle);
		constantBufferHandle = -1;
	}

	// ShaderResourceManagerから借りているShaderハンドル自体はDeleteしない
	ShaderBase::Release();
}
