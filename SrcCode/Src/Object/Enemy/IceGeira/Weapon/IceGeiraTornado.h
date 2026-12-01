#pragma once

#include "../../../Common/ActorBase/ActorBase.h"

class IceGeiraTornado : public ActorBase
{
public:

	/// <param name="radius">竜巻の太さ（当たり判定の半径）</param>
	/// <param name="height">竜巻の高さ（足元からてっぺんまで）</param>
	IceGeiraTornado(float radius, float height);

	~IceGeiraTornado()override = default;

	// 読み込み
	void Load(void)override;

	/// <summary>
	/// 竜巻を出す
	/// </summary>
	/// <param name="center">出現する中心（足元の座標）</param>
	/// <param name="target">広がりきって止まる座標（足元の座標）</param>
	/// <param name="appearFrame">中心で大きくなる時間（この間は当たらない）</param>
	/// <param name="spreadFrame">目標地点まで広がる時間</param>
	void Spawn(const Vector3& center, const Vector3& target, float appearFrame, float spreadFrame);

	// 縮んで消える（消え始めたら当たらない）
	void Vanish(float shrinkFrame);

	// 即座に消す
	void ForceDeactivate(void);

	// 使用中か
	bool IsActive(void)const { return state != STATE::Inactive; }

private:

	// 竜巻の状態
	enum class STATE
	{
		Inactive,	// 未使用
		Appear,		// 中心で大きくなる
		Spread,		// 外側へ広がる
		Stay,		// 常駐
		Shrink,		// 縮んで消える
	};

	// 初期化
	void SubInit(void)override;
	// 更新
	void SubUpdate(void)override;
	// 描画（仮の見た目）
	void SubDraw(void)override;

	// 竜巻の太さ
	const float RADIUS;
	// 竜巻の高さ
	const float HEIGHT;

	// 現在の状態
	STATE state;

	// 出現する中心
	Vector3 center;
	// 止まる座標
	Vector3 target;

	// 各段階の長さ
	float appearFrame;
	float spreadFrame;
	float shrinkFrame;

	// 状態ごとの経過時間（TimeScale込み）
	float timer;

	// 見た目の太さの倍率（0〜1）
	float drawRate;
	// 縮み始めたときの倍率
	float shrinkStartRate;

	// 螺旋の回転角（見た目用）
	float spin;

	// 螺旋の回る速さ（1フレームあたりのラジアン）
	static constexpr float SPIN_SPEED = 0.15f;
	// 螺旋の本数
	static constexpr int SPIRAL_NUM = 3;
	// 螺旋1本あたりの区切り数
	static constexpr int SPIRAL_DIV = 24;
	// 螺旋が下から上までに何周するか
	static constexpr float SPIRAL_TURN = 3.0f;
	// カプセルの透明度（0〜255）
	static constexpr int BODY_ALPHA = 90;
};
