#pragma once

#include "../../../Common/CharacterBase/CharacterStateBase.h"

struct Vector3;

class IceGeiraWarpState : public CharacterStateBase
{
public:

	// ワープの目的
	enum class WARP_PURPOSE {
		ToRise,
		ToPatrol,
	};

	IceGeiraWarpState(
		float WARP_DEPTH,
		float WARP_MIN_HEIGHT,
		int ENTER_FRAME,
		int VANISH_FRAME,
		int OMEN_FRAME,
		float RISE_OVERSHOOT,

		Vector3& pos,
		const Vector3* const& playerPos,
		Vector3& warpPos,
		bool& isOmen,
		const WARP_PURPOSE& warpPurpose,
		float& riseTargetY,

		std::function<void(bool)> setVisible,
		std::function<void(void)> playAnimeSwim,
		std::function<void(void)> onWarpEnd,
		std::function<float(void)> getTimeScale
	);

	~IceGeiraWarpState()override = default;

	// 状態遷移後1度行う初期処理
	void Enter(void)override;
	// 更新処理
	void Update(void)override;
	// 状態遷移前1度行う終了処理
	void Exit(void)override;

private:

#pragma region 定数

	// ワープの段階
	enum class STEP
	{
		// ワープホールに入る
		Enter,

		// 消えている
		Vanish,

		// ワープホールから出る
		Exit,
	};

	// プレイヤーのどれだけ下に出現するか
	const float WARP_DEPTH;
	// 出現位置の最低の高さ（地面すれすれにならないように）
	const float WARP_MIN_HEIGHT;

	// ホールに入ってから消えるまで
	const int ENTER_FRAME;
	// 消えている時間
	const int VANISH_FRAME;
	// 予兆を出している時間
	const int OMEN_FRAME;

	// 突き抜ける高さ
	const float RISE_OVERSHOOT;

#pragma endregion

#pragma region 受け取る参照変数・関数

	// 自身の座標
	Vector3& pos;
	// プレイヤーの座標
	const Vector3* const& playerPos;
	// 出現位置（IceGeiraと共有）
	Vector3& warpPos;
	// ターゲットの高さ
	float& riseTargetY;
	// 予兆を出しているか（IceGeiraと共有）
	bool& isOmen;
	// ワープの目的
	const WARP_PURPOSE& warpPurpose;
	// 表示/非表示を切り替える関数ポインタ
	const std::function<void(bool)> setVisible;
	// 泳ぐ(飛行)アニメーションの再生関数ポインタ
	const std::function<void(void)> playAnimeSwim;
	// ワープが終わったときに呼ぶ関数ポインタ
	const std::function<void(void)> onWarpEnd;
	// 時間倍率を取得する関数ポインタ
	const std::function<float(void)> getTimeScale;

#pragma endregion

	// 現在の段階
	STEP step;

	// 段階ごとの経過フレーム
	float stepTimer;

	// 出現位置を決める
	Vector3 CalcWarpPos(void)const;

	// 各段階の更新
	void UpdateEnter(void);
	void UpdateVanish(void);
	void UpdateExit(void);
};
