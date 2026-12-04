#pragma once

#include "ShaderBase.h"

// ワープホール用シェーダー（板ポリに渦を描く）
class WarpHoleShader : public ShaderBase
{
public:

	WarpHoleShader();
	~WarpHoleShader()override = default;

	// シェーダーの初期化
	void Init(void)override;

	// シェーダーの更新（時間は持ち主から SetTime でもらうので何もしない）
	void Update(void)override {}

	// シェーダーを描画に適用
	void Apply(void)override;

	// シェーダーの設定リセット
	void ResetApply(void)override;

	// シェーダー固有リソースの解放
	void Release(void)override;

	// 経過時間（秒）
	void SetTime(float value) { param.time = value; }
	// 開き具合（0〜1）
	void SetOpenRate(float value) { param.openRate = value; }
	// 明るさ
	void SetIntensity(float value) { param.intensity = value; }
	// 色（0〜1）
	void SetColor(float r, float g, float b) { param.color[0] = r; param.color[1] = g; param.color[2] = b; param.color[3] = 1.0f; }

private:

	// ピクセルシェーダーの定数バッファ構造体定義（WarpHolePS の cbWarpHole と同じ並び）
	struct PARAM
	{
		float time;
		float openRate;
		float intensity;
		float padding;

		float color[4];
	};

	// 定数バッファの実際のデータ
	PARAM param;

	// 定数バッファハンドル
	int constantBufferHandle;

	// WarpHolePS の register(b4)
	static constexpr int BUFFER_REGISTER = 4;
};
