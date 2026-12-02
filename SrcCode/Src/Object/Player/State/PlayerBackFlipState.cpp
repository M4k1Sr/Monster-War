#include "PlayerBackFlipState.h"

#include "../../../Common/Vector3.h"

#include "../../../Manager/Input/InputManager.h"

#include "../../../Manager/Camera/CurrentCamera.h"

#include "../../../Manager/TimeScale/TimeScale.h"

#include "../../Common/MotionController/GroundMotionController.h"

#include "../Weapon/CollOperator/PlayerBackFlipCollOperator.h"

PlayerBackFlipState::PlayerBackFlipState(
	float JUST_START_TIME,
	float JUST_END_TIME,

	float BACKFLIP_POWER,
	float UP_POWER,

	GroundMotionController& motion,

	const bool& isGround,

	std::function<Vector3(void)> getVec,

	PlayerBackFlipCollOperator& collOperator,

	const Vector3* const& lockOnTarget,

	std::function<void(void)> playAnimeBackFlip,
	std::function<float(void)> getAnimeRatio,

	std::function<void(void)> changeStateIdle,

	std::function<void(void)> changeStateAttackSlash

) :
	JUST_START_TIME(JUST_START_TIME),
	JUST_END_TIME(JUST_END_TIME),

	BACKFLIP_POWER(BACKFLIP_POWER),
	UP_POWER(UP_POWER),

	motion(motion),

	isGround(isGround),
	
	getVec(getVec),

	collOperator(collOperator),

	playAnimeBackFlip(playAnimeBackFlip),
	getAnimeRatio(getAnimeRatio),

	changeStateIdle(changeStateIdle),

	changeStateAttackSlash(changeStateAttackSlash),

	lockOnTarget(lockOnTarget),

	isBackFlip(false),

	isAirborne(false),
		
	isJumped(false),

	step()

{
}

void PlayerBackFlipState::OwnStateConditionUpdate(void)
{
	// ターゲット対象がいなければreturn
	if (lockOnTarget == nullptr) { return; }

	// ロックオンをしている間に、ジャンプ(スカイライズキー)入力があれば遷移
	if (InputManager::GetIns().GetInfo(KEY_TYPE::PlayerSkyRise).now) {
		OwnChangeState();
	}
}

void PlayerBackFlipState::Enter(void)
{
	// ジャンプ判定初期化
	isJumped = false;

	// ステップを「前隙」へ
	step = STEP::Startup;

	// 当たり判定を消去
	collOperator.Off();

	// 攻撃アニメーション再生
	playAnimeBackFlip();

}

void PlayerBackFlipState::Update(void)
{
	// アニメーションの再生割合を取得
	const float animeRatio = getAnimeRatio();

	// 後退する区間
	const bool inMoveRange = (animeRatio >= SLOW_START && animeRatio <= SLOW_END);
	if (inMoveRange) {

		// 区間内の進行度
		const float t = (animeRatio - SLOW_START) / (SLOW_END - SLOW_START);
	
		// 後ろ方向へ水平移動
		const float speed = BACKFLIP_POWER * sinf(t * DX_PI_F);

		// XZ値の移動処理
		const Vector3 back = getVec();
		motion.SetHorizontalVelocity(back * speed);

		// スロー演出状態の間に攻撃(斬撃)キーが押されたら遷移
		if (InputManager::GetIns().GetInfo(KEY_TYPE::PlayerAttackSlash).now) {
			changeStateAttackSlash();
		}

	}

	// ステップ別更新
	switch (step) {

	case PlayerBackFlipState::STEP::Startup: {
		// 前隙

		// 回避判定発生開始
		if (JUST_START_TIME <= animeRatio) {

			// ステップを「攻撃判定発生中」へ
			step = STEP::Active;

			// 当たり判定を発生
			collOperator.On();
		}

		break;
	}

	case PlayerBackFlipState::STEP::Active: {
		// 回避判定発生中

		// 当たり判定を追従

		// 回避判定発生終了
		if (JUST_END_TIME <= animeRatio) {

			// ステップを「後隙」へ
			step = STEP::Recovery;

			// 当たり判定を消去
			collOperator.Off();
		}

		break;
	}

	case PlayerBackFlipState::STEP::Recovery: {
		// 後隙

		// アニメーション再生終了で強制的に待機状態へ
		if (1.0f <= animeRatio) {

			// 待機状態へ遷移
			changeStateIdle();
		}

		break;
	}

	}
}

void PlayerBackFlipState::Exit(void)
{	
	// 当たり判定を消去
	collOperator.Off();
}
