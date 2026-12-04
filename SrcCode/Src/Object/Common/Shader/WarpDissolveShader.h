#pragma once

#include <DxLib.h>

#include "ShaderBase.h"

#include "../../../Manager/Shader/ShaderTypeDefine.h"

// ワープホールに入っていくモデル用シェーダー
// ホールの面を越えた部分を消し、面に近い部分を青く染めて境目を光らせる。
// StartCut を呼んでいない間は DefaultShader と同じ見た目。
class WarpDissolveShader : public ShaderBase
{
public:

	explicit WarpDissolveShader(SHADER_VERTEX_TYPE type = SHADER_VERTEX_TYPE::Frame8);
	~WarpDissolveShader()override = default;

	// シェーダーの初期化
	void Init(void)override;

	// シェーダーの更新（ノイズを流す時間を進める）
	void Update(void)override;

	// シェーダーを描画に適用
	void Apply(void)override;

	// シェーダーの設定リセット
	void ResetApply(void)override;

	// シェーダー固有リソースの解放
	void Release(void)override;

	/// <summary>
	/// ホールの面で切り始める
	/// </summary>
	/// <param name="pos">ホールの中心（ワールド座標）</param>
	/// <param name="keepDir">残す側の向き（ホールの手前側）</param>
	void StartCut(const VECTOR& pos, const VECTOR& keepDir);

	// 切るのをやめる（普通の見た目に戻る）
	void StopCut(void) { param.planePos[3] = 0.0f; }

	// 切っている最中か
	bool IsCutting(void)const { return param.planePos[3] > 0.5f; }

	// 光の色（0〜1）と明るさ
	void SetGlowColor(float r, float g, float b, float intensity) {
		param.glowColor[0] = r; param.glowColor[1] = g; param.glowColor[2] = b; param.glowColor[3] = intensity;
	}
	// 境目が光る幅
	void SetGlowWidth(float width) { param.planeNormal[3] = width; }
	// ホールからどれだけ手前から色が変わり始めるか
	void SetTintWidth(float width) { param.param[0] = width; }
	// 境目のガタガタ（scale:細かさ  amplitude:揺れ幅）
	void SetNoise(float scale, float amplitude) { param.param[1] = scale; param.param[2] = amplitude; }

private:

	// WarpDissolvePS の cbWarpDissolve と同じ並び（112バイト）
	struct PARAM
	{
		float invView[3][4];	// ビュー → ワールド変換
		float planePos[4];		// xyz:ホールの中心  w:有効フラグ
		float planeNormal[4];	// xyz:残す側の向き  w:光る幅
		float glowColor[4];		// rgb:色  a:明るさ
		float param[4];			// x:色が変わる距離  y:ノイズの細かさ  z:ノイズの揺れ幅  w:時間
	};

	// 頂点タイプ
	SHADER_VERTEX_TYPE vertexType;

	// 定数バッファの実際のデータ
	PARAM param;

	// 定数バッファハンドル
	int constantBufferHandle;

	// 経過時間（秒）
	float elapsed;

	// WarpDissolvePS の register(b4)
	static constexpr int BUFFER_REGISTER = 4;
};
