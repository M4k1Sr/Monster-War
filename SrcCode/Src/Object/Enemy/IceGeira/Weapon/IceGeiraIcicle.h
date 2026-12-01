#pragma once

#include <string>

#include "../../../Common/ActorBase/ActorBase.h"

// アイスゲイラが飛ばす氷柱（プールで使い回す弾）
// 生成（上向きのままニョキッと伸びる）→ 照準（プレイヤーの方へゆっくり向きを変える）→ 発射
class IceGeiraIcicle : public ActorBase
{
public:

	/// <param name="modelPath">氷柱モデルのパス</param>
	/// <param name="radius">当たり判定（球）の半径</param>
	/// <param name="baseScale">完全に伸びきったときのスケール</param>
	/// <param name="baseModel">複製元のモデルハンドル（-1 ならパスから読み込む）</param>
	IceGeiraIcicle(const std::string& modelPath, float radius, const Vector3& baseScale, int baseModel = -1);

	~IceGeiraIcicle()override = default;

	// 読み込み
	void Load(void)override;

	// 当たり判定の通知
	void OnCollision(COLLIDER_TAG ownTag, const ColliderBase& other, const CollisionResult& result)override;

	/// <summary>
	/// 氷柱を出現させる（生成→照準→発射は氷柱側で自動で進む）
	/// </summary>
	/// <param name="pos">出現座標</param>
	/// <param name="target">狙う座標（プレイヤー座標のポインタ）</param>
	/// <param name="growFrame">上向きのまま伸びる時間</param>
	/// <param name="aimFrame">プレイヤーの方へ向きを変える時間（終わったら発射）</param>
	/// <param name="speed">発射後の速度（1フレームあたり）</param>
	/// <param name="lifeFrame">発射後の寿命</param>
	void Spawn(const Vector3& pos, const Vector3* target, float growFrame, float aimFrame, float speed, float lifeFrame);

	// 発射前（生成中・照準中）のものだけ消す（攻撃が中断されたとき用。飛んでいるものはそのまま）
	void CancelIfAiming(void);

	// 使用中か（false なら空き）
	bool IsActive(void)const { return state != STATE::Inactive; }

	// 飛んでいる最中か
	bool IsFlying(void)const { return state == STATE::Fly; }

private:

	// 氷柱の状態
	enum class STATE
	{
		Inactive,	// 未使用（プールで待機）
		Grow,		// 上向きのまま伸びる
		Aim,		// プレイヤーの方へ向きを変える
		Fly,		// 発射済み、直進中
	};

	// 初期化
	void SubInit(void)override;

	// 更新
	void SubUpdate(void)override;

	// 生成中の更新
	void UpdateGrow(float timeScale);

	// 照準中の更新
	void UpdateAim(float timeScale);

	// 飛行中の更新
	void UpdateFly(float timeScale);

	// 未使用状態へ戻す
	void Deactivate(void);

	// 指定方向へ先端を向ける回転を作る
	static Quaternion MakeLookRotation(const Vector3& dir);

	// 上向き（先端が真上）で、左右だけプレイヤーの方を向いた回転を作る
	static Quaternion MakeUprightRotation(const Vector3& toTarget);

	// モデルパス
	std::string modelPath;

	// 複製元のモデルハンドル（-1 ならパスから読み込む）
	int baseModel;

	// 当たり判定の半径
	float radius;

	// 伸びきったときのスケール
	Vector3 baseScale;

	// 現在の状態
	STATE state;

	// 狙う座標
	const Vector3* target;

	// 進む方向（発射の瞬間に固定）
	Vector3 dir;

	// 照準を始めたときの回転（ここからプレイヤーの方へ補間する）
	Quaternion startRot;

	// 速度
	float speed;

	// 伸びる時間
	float growFrame;

	// 照準時間
	float aimFrame;

	// 寿命
	float lifeFrame;

	// 状態ごとの経過時間（TimeScale込み）
	float timer;

	// 出現直後の最小スケール倍率（0だと行列が壊れることがあるので少しだけ残す）
	static constexpr float MIN_SCALE_RATE = 0.001f;

	// 照準時間のうち、向きを変えるのに使う割合（残りはプレイヤーにピタッと合わせて構える）
	static constexpr float AIM_TURN_RATE = 0.7f;
};
