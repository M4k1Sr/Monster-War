#pragma once

#include "../../../Common/CharacterBase/CharacterStateBase.h"

struct Vector3;

// 攻撃状態：その場に止まって氷柱を1本ずつ撃つ（移動はしない）
// 周回中に IndexPoint を1つ進めた後、プレイヤーが攻撃範囲に入ったら始まる。
// 予兆 → 一定間隔で氷柱を生成（氷柱側で照準→発射）→ 規定数撃ったら後隙 → 移動（周回）へ戻る
class IceGeiraAttackState : public CharacterStateBase
{
public:

	IceGeiraAttackState(
		int SHOT_NUM,
		int SHOT_INTERVAL,
		int WINDUP_FRAME,
		int RECOVERY_FRAME,
		float ATTACK_RANGE,

		const Vector3& pos,
		const Vector3* const& playerPos,

		std::function<bool(void)> canStart,

		std::function<float(void)> getTimeScale,

		std::function<void(const Vector3&)> lookDir,

		std::function<bool(void)> shotIcePillar,

		std::function<void(void)> playAnimeIdle,

		std::function<void(void)> onExit,

		std::function<void(void)> onEnd
	);

	~IceGeiraAttackState()override = default;

	// この状態に入る条件（Move中に毎フレーム呼ばれる）
	void OwnStateConditionUpdate(void)override;

	// 状態遷移後1度行う初期処理
	void Enter(void)override;
	// 更新処理
	void Update(void)override;
	// 状態遷移前1度行う終了処理
	void Exit(void)override;

private:

#pragma region 定数

	// 攻撃の段階
	enum class STEP
	{
		// 予兆
		Windup,

		// 発射中
		Shot,

		// 後隙
		Recovery,
	};

	// 1回の攻撃で撃つ氷柱の数
	const int SHOT_NUM;

	// 氷柱を撃つ間隔
	const int SHOT_INTERVAL;

	// 予兆の長さ
	const int WINDUP_FRAME;

	// 後隙の長さ
	const int RECOVERY_FRAME;

	// 攻撃を始める距離
	const float ATTACK_RANGE;

#pragma endregion

#pragma region 受け取る参照変数・関数

	// 自身の座標
	const Vector3& pos;

	// プレイヤーの座標
	const Vector3* const& playerPos;

	// 攻撃を始めてよいか（周回中 ＆ IndexPointを1つ進めた後）
	const std::function<bool(void)> canStart;

	// タイムスケール取得
	const std::function<float(void)> getTimeScale;

	// 指定方向へ向きを変える関数ポインタ
	const std::function<void(const Vector3&)> lookDir;

	// 氷柱を1本生成する関数ポインタ（生成自体は IceGeira 側。出せたら true）
	const std::function<bool(void)> shotIcePillar;

	// 待機アニメーションの再生関数ポインタ
	const std::function<void(void)> playAnimeIdle;

	// 状態を抜けるときの処理（攻撃フラグを戻す・照準中の氷柱を消す）
	const std::function<void(void)> onExit;

	// 攻撃が終わったときの遷移（周回の移動へ）
	const std::function<void(void)> onEnd;

#pragma endregion

	// 現在の段階
	STEP step;

	// 段階ごとの経過フレーム（TimeScale込み）
	float stepTimer;

	// 撃った数
	int shotCount;

	// 各段階の更新
	void UpdateWindup(float timeScale);
	void UpdateShot(float timeScale);
	void UpdateRecovery(float timeScale);

	// プレイヤーの方を向く
	void FacePlayer(void);
};
