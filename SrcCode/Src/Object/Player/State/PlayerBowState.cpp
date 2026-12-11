#include "PlayerBowState.h"

#include <cmath>
#include <algorithm>

#include "../../../Manager/Input/InputManager.h"
#include "../../../Manager/Camera/CurrentCamera.h"
#include "../../../Manager/TimeScale/TimeScale.h"
#include "../../../Manager/Effect/Effect.h"

#include "../../Common/MotionController/GroundMotionController.h"

PlayerBowState::PlayerBowState(
	GroundMotionController& motion,
	const bool& isGround,

	std::function<bool(float)> reserveStamina,
	std::function<void(void)> clearReservedStamina,
	std::function<void(void)> stopStaminaRegen,

	float AIR_SLOW_STAMINA_COST,

	float& chargeFrame,
	float& chargeRatio,

	std::function<Vector3(void)> getBowPos,
	std::function<void(const Vector3&)> setFaceDir,
	std::function<void(bool)> setGravityEnabled,
	std::function<void(const Vector3&)> addVelocity,
	std::function<Vector3(void)> getVelocity,
	std::function<bool(const Vector3&, const Vector3&, Vector3&)> raycast,
	std::function<void(const Vector3&, const Vector3&, float, float)> spawnArrow,

	std::function<void(void)> playAnimeBowStart,
	std::function<void(void)> playAnimeAiming,
	std::function<void(void)> playAnimeBowEnd,

	std::function<float(void)> getAnimeRatio,

	std::function<void(void)> changeStateIdle,
	std::function<void(void)> changeStateFall
) :
	motion(motion),
	isGround(isGround),
	reserveStamina(reserveStamina),
	clearReservedStamina(clearReservedStamina),
	stopStaminaRegen(stopStaminaRegen), 
	AIR_SLOW_STAMINA_COST(AIR_SLOW_STAMINA_COST),
	chargeFrame(chargeFrame),
	chargeRatio(chargeRatio),
	getBowPos(getBowPos),
	setFaceDir(setFaceDir),
	setGravityEnabled(setGravityEnabled),
	addVelocity(addVelocity),
	getVelocity(getVelocity),
	raycast(raycast),
	spawnArrow(spawnArrow),

	playAnimeBowStart(playAnimeBowStart),
	playAnimeAiming(playAnimeAiming),
	playAnimeBowEnd(playAnimeBowEnd),

	getAnimeRatio(getAnimeRatio),

	changeStateIdle(changeStateIdle),
	changeStateFall(changeStateFall),

	step(STEP::BowStart),
	isAirSlow(false)
{
}

void PlayerBowState::OwnStateConditionUpdate(void)
{
	// 弓ボタンを押した瞬間に構える
	if (InputManager::GetIns().GetInfo(KEY_TYPE::PlayerBow).down) {
		OwnChangeState();
	}
}

void PlayerBowState::Enter(void)
{
	isAirSlow = false;

	// 構えたらその場で止まる（移動はできない）
	motion.SetHorizontalVelocity(Vector3());

	// パラセール等から来たとき重力が切れている場合があるので、一度通常に戻す
	setGravityEnabled(true);

	// エイムモード切替
	CurrentCamera::Get().SetAimMode(true);

	// 構え始め（空中ならここでスタミナを予約してスロー開始）
	StartDraw();
}

void PlayerBowState::Update(void)
{
	// チャージ率の計算
	chargeRatio = (std::min)(chargeFrame / CHARGE_MAX, 1.0f);

	// 空中スローの管理（ゲージ消費・着地で解除・落下制御）
	UpdateAirSlow();

	const bool isHold = InputManager::GetIns().GetInfo(KEY_TYPE::PlayerBow).now;

	switch (step) {

	case STEP::BowStart: {
		// 構え中も照準方向へ向き続ける
		FaceToAim();
		chargeFrame++;

		//// 溜めのエフェクト
		//Effect::BowCharge(getBowPos(), (std::min)(chargeFrame / CHARGE_MAX, 1.0f));

		// 構えアニメが終わったらエイム中へ
		if (getAnimeRatio() >= 1.0f) {
			step = STEP::Aiming;
			playAnimeAiming();
		}
	}
	break;
	case STEP::Aiming: {
		FaceToAim();

		// 引き切りで止める
		const bool wasMax = chargeFrame >= CHARGE_MAX;
		chargeFrame = (std::min)(chargeFrame + 1.0f, CHARGE_MAX);

		//// 溜めのエフェクト（引き切った瞬間は光らせる）
		//Effect::BowCharge(getBowPos(), chargeFrame / CHARGE_MAX);
		//if (!wasMax && chargeFrame >= CHARGE_MAX) { Effect::BowChargeMax(getBowPos()); }

		// 離したら発射
		if (!isHold) { Shoot(); }
		break;
	}

	case STEP::BowEnd: {
		// 発射アニメが終わったら
		if (getAnimeRatio() >= 1.0f) {

			// まだ押されていたら連射
			if (isHold) { StartDraw(); }
			// 離されていたら終了（地上ならIdle、空中なら落下・滑空へ）
			else { changeStateIdle(); }
		
		}
		break;
	}

	}
	
}

void PlayerBowState::Exit(void)
{
	// 撃たずに抜けた（被弾・回避キャンセルなど）ときも予約を消す
	clearReservedStamina();

	// 被弾・回避キャンセルなど、どこから抜けても必ずスローを解除する
	EndAirSlow();

	// チャージ率を0にする
	chargeRatio = 0.0f;

	// エイムモード切替
	CurrentCamera::Get().SetAimMode(false);
}

void PlayerBowState::StartDraw(void)
{
	step = STEP::BowStart;
	chargeFrame = 0.0f;
	playAnimeBowStart();

	// 地上ではスタミナを使わない
	if (isGround) { return; }

	// 空中：1本ごとにスタミナを予約する
	if (reserveStamina(AIR_SLOW_STAMINA_COST)) {
		// 予約できたらスロー（連射中ならそのまま継続）
		if (!isAirSlow) { StartAirSlow(); }
	}
	else {
		// 予約できなければスロー終了（普通に落ちながら撃つ）
		EndAirSlow();
	}
}

void PlayerBowState::Shoot(void)
{
	// 威力：引き具合で MIN_POWER 〜 1.0
	const float ratio = (std::min)(chargeFrame / CHARGE_MAX, 1.0f);
	const float power = MIN_POWER + (1.0f - MIN_POWER) * ratio;

	// 矢の生成
	// 狙った点までの距離も受け取る（矢はこの距離まではまっすぐ飛ぶ）
	float aimDist = 0.0f;
	const Vector3 dir = CalcAimDir(aimDist);
	spawnArrow(getBowPos(), dir, power, aimDist);

	// 放ったエフェクト
	Effect::BowShoot(getBowPos(), dir, power);

	// 撃ったので予約分は使い切り
	clearReservedStamina();

	step = STEP::BowEnd;
	playAnimeBowEnd();
}

Vector3 PlayerBowState::GetCameraForward(void) const
{
	// CameraBase::CalcCameraAngle の逆変換
	const Vector3& angle = CurrentCamera::Get().GetAngle();
	const float cp = cosf(angle.x);

	return Vector3(
		sinf(angle.y) * cp,
		-sinf(angle.x),
		cosf(angle.y) * cp
	);
}

Vector3 PlayerBowState::CalcAimDir(float& outDist) const
{
	const Vector3 camPos = CurrentCamera::Get().GetPos();
	const Vector3 camFwd = GetCameraForward();

	// 敵に当たらなかったときは、決まった距離の点を狙う
	Vector3 aimPoint = camPos + camFwd * AIM_DEFAULT_DIST;

	// 画面中央から飛ばしたレイが敵に当たったら、その点を狙う
	Vector3 hitPos;
	if (raycast && raycast(camPos, camPos + camFwd * AIM_RAY_LENGTH, hitPos)) { aimPoint = hitPos; }

	// 発射位置 → aimPoint（肩越しカメラの視差を消す）
	Vector3 dir = aimPoint - getBowPos();

	// ベクトルの長さ = 狙った点までの距離
	outDist = dir.Length();
	if (outDist <= 0.0001f) { outDist = 0.0f; return camFwd; }

	// 長さ1にして向きにする
	dir = dir / outDist;
	return dir;
}

void PlayerBowState::FaceToAim(void)
{
	// 体はXZだけ回す（上下は背骨ボーンで対応）
	Vector3 fwd = GetCameraForward();
	fwd.y = 0.0f;
	if (fwd.LengthSq() <= 0.0001f) { return; }

	fwd.Normalize();
	setFaceDir(fwd);
}

void PlayerBowState::UpdateAirSlow(void)
{
	if (!isAirSlow) { return; }

	// 通常重力の代わりに弱い重力をかける
	addVelocity(Vector3(0.0f, AIR_GRAVITY, 0.0f));

	// 落下速度に上限をつけて「ふわっと」滞空させる
	const Vector3 v = getVelocity();
	if (v.y < AIR_FALL_MAX) { addVelocity(Vector3(0.0f, AIR_FALL_MAX - v.y, 0.0f)); }

	// スタミナは構えるときに予約済み。スロー中は回復させない
	stopStaminaRegen();

	// 着地したら解除
	if (isGround) { EndAirSlow(); }
}

void PlayerBowState::StartAirSlow(void)
{
	isAirSlow = true;

	// 世界（敵・その他）だけ遅くする。プレイヤーとカメラは等速のまま
	TimeScale::GetIns().SetGroupScale(TimeScale::GROUP::Enemy, AIR_SLOW_SCALE, HOLD_LONG, 0);
	TimeScale::GetIns().SetGroupScale(TimeScale::GROUP::Other, AIR_SLOW_SCALE, HOLD_LONG, 0);

	// 通常重力を切る（UpdateAirSlowで弱い重力を自前でかける）
	setGravityEnabled(false);
}

void PlayerBowState::EndAirSlow(void)
{
	if (!isAirSlow) { return; }
	isAirSlow = false;

	// イージングして通常速度へ戻す
	TimeScale::GetIns().SetGroupScale(TimeScale::GROUP::Enemy, 1.0f, 0, AIR_SLOW_EASE);
	TimeScale::GetIns().SetGroupScale(TimeScale::GROUP::Other, 1.0f, 0, AIR_SLOW_EASE);

	// 通常重力に戻す
	setGravityEnabled(true);
}
