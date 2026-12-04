#pragma once

// 置き場所：Object/Enemy/IceGeira/WarpHole.h（IceGeira.h と同じフォルダ）
#include "../../Common/ActorBase/ActorBase.h"

class WarpHoleShader;

// ワープホール（板ポリ1枚＋シェーダーで渦を描く）
class WarpHole : public ActorBase
{
public:

	/// <param name="radius">開ききったときの半径</param>
	WarpHole(float radius);

	~WarpHole()override;

	// 読み込み（シェーダーの準備）
	void Load(void)override;

	/// <summary>
	/// ホールを開く
	/// </summary>
	/// <param name="pos">中心座標</param>
	/// <param name="faceDir">穴の面が向く方向（長さ0ならカメラを向く）</param>
	/// <param name="frame">開ききるまでのフレーム</param>
	void Open(const Vector3& pos, const Vector3& faceDir, float frame);

	// 縮んで閉じる
	void Close(float frame);

	// 即座に消す
	void ForceDeactivate(void);

	// 使用中か
	bool IsActive(void)const { return state != STATE::Inactive; }

private:

	enum class STATE
	{
		Inactive,	// 未使用
		Opening,	// 開いている途中
		Stay,		// 開ききった
		Closing,	// 閉じている途中
	};

	void SubInit(void)override;
	void SubUpdate(void)override;
	void SubDraw(void)override;

	// 四隅の頂点を作る
	void BuildVertices(float size);

	// 開くときに少し大きくなってから戻る動き
	float EaseOutBack(float t)const;

	// 開ききったときの半径
	const float RADIUS;

	// 状態
	STATE state;

	// 穴の面の向き
	Vector3 faceDir;
	// カメラを向くか
	bool isBillboard;

	// 開く・閉じる時間
	float openFrame;
	float closeFrame;
	// 状態ごとの経過（TimeScale込み）
	float timer;

	// 大きさの倍率
	float scaleRate;
	// 明るさの倍率（0〜1）
	float openRate;
	// 閉じ始めたときの倍率
	float closeStartScale;
	float closeStartOpen;

	// シェーダーに渡す経過時間（秒）
	float elapsed;

	// 渦を描くシェーダー
	WarpHoleShader* warpShader;

	// 板ポリ
	VERTEX3DSHADER vertices[4];
	unsigned short indices[6];
};
