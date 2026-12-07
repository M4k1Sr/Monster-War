#include "TitlePlayer.h"

#include <cmath>

#include "../../Utility/Utility.h"

#include "../../Object/Common/AnimationController/AnimationController.h"
#include "../../Object/Common/PhysicsBody/PhysicsBody.h"

#include "../../Manager/TimeScale/TimeScale.h"

#include "../../Object/Player/Weapon/Item/Paraseil.h"

namespace
{
	// ===== バネの引っ張り先の揺れ（速度は 1フレームあたりのラジアン） =====
	constexpr float ANCHOR_BOB_AMP = 15.0f;      // 上下の幅
	constexpr float ANCHOR_BOB_SPEED = 0.025f;   // 上下の速さ（約4秒周期）
	constexpr float ANCHOR_SWAY_AMP = 10.0f;     // 左右の幅
	constexpr float ANCHOR_SWAY_SPEED = 0.013f;  // 左右の速さ（上下とずらす）

	// ===== バネ＋ダンパー =====
	// 固有角振動数 ω = √SPRING_K、減衰比 ζ = DAMPING / (2ω)
	// 今の値：ω = 0.05rad/F（周期 約2秒）、ζ = 0.5（少し行き過ぎてから戻る）
	// ζ を 1 に近づけるほどヌルっと戻る、0 に近づけるほどビヨンビヨンする
	constexpr float SPRING_K = 0.0025f;
	constexpr float DAMPING = 0.05f;

	// ===== 突風 =====
	constexpr float WIND_INTERVAL_MIN = 120.0f;  // 次の突風までの最短フレーム
	constexpr float WIND_INTERVAL_MAX = 300.0f;  // 最長フレーム
	constexpr float WIND_POWER_MIN = 0.03f;      // 突風の強さ（1フレームあたりに足す速度）
	constexpr float WIND_POWER_MAX = 0.08f;
	constexpr float WIND_DECAY = 0.96f;          // 1フレームごとの風の減衰率
	constexpr float WIND_UP_RANGE = 0.4f;        // 縦方向の成分の最大（横メインにする）

	// ===== 姿勢 =====
	// 見た目で傾きが逆だったら符号を反転してね
	constexpr float ROLL_FACTOR = -0.25f;        // 横速度 → ロール角
	constexpr float PITCH_FACTOR = -0.2f;        // 縦速度 → ピッチ角
	constexpr float ROLL_MAX = 0.35f;            // 約20度
	constexpr float PITCH_MAX = 0.25f;           // 約14度
	constexpr float ROTATE_LERP = 0.08f;         // 姿勢の追従の速さ（0～1）

	// 時間の折り返し（floatの精度落ち対策）
	constexpr float TIME_WRAP = DX_TWO_PI_F * 10000.0f;

	float Clamp(float v, float min, float max) { return (v < min) ? min : (v > max) ? max : v; }
	float TitleLerp(float a, float b, float t) { return a + (b - a) * t; }
	float RandRange(float min, float max) { return min + (max - min) * (GetRand(10000) / 10000.0f); }
}

TitlePlayer::TitlePlayer(const Vector3& basePos, float baseYaw)
	:
	CharacterBase(),
	basePos(basePos),
	anchorPos(basePos),
	baseYaw(baseYaw),
	windForce(),
	windTimer(0.0f),
	roll(0.0f),
	pitch(0.0f),
	time(0.0f),
	paraseil(nullptr)
{
	// Player と同じグループにしておく（タイトルで時間操作することはないけど念のため）
	SetTimeGroup(TimeScale::GROUP::Player);
}

void TitlePlayer::Load(void)
{
#pragma region オブジェクト設定

	// 物理挙動の有効化（この時点で重力はOFF）
	EnablePhysics();

	// 重力は使わない（バネで高さを保つ）
	GetPhysicsBody()->SetGravityEnabled(false);

	// 押し出しは不要（コライダーも持たない）
	SetContactResponseEnabled(false);

#pragma endregion


#pragma region モデル設定（Player と同じ）

	// モデルの読み込み
	trans.LoadModel("Player/Player");

	// モデルのスケール設定
	trans.scale = 1;

	// モデルの中心点のズレの補正
	trans.centerDiff = Vector3(0.0f, -99.0f, 0.0f) * trans.scale;

	// モデルの角度のズレの補正
	trans.SetLocalRotation(Quaternion::FromRotationY(Deg2Rad(0.0f)));

	// 初期位置・初期向き
	trans.pos = basePos;
	trans.prevPos = basePos;
	trans.SetRotation(Quaternion::FromRotationY(baseYaw));

#pragma endregion


#pragma region アニメーション読み込み

	// アニメーションコントローラーの生成
	CreateAnimationController();

	// 飛行アニメだけ登録（種類番号 = FBX内のアニメ番号）
	anime->AddInFbx((int)FLY_ANIME, FLY_ANIME_SPEED, true, (int)FLY_ANIME);

	// アニメによる腰のズレを打ち消す（Player と同じ）
	anime->SetPositionCorrectionFrame("mixamorig:Hips");
	anime->SetPositionCorrection(true);

#pragma endregion


#pragma region 下位アクターの生成

	// パラセール
	paraseil = new Paraseil(trans);

	AddChildActor(paraseil);

#pragma endregion
}

void TitlePlayer::SubInit(void)
{
	// 飛行アニメ再生
	AnimePlay(FLY_ANIME);

	// パラセールを開いた状態で表示
	paraseil->SetIsDraw(true);

	// 最初の突風までの時間
	windTimer = RandRange(WIND_INTERVAL_MIN, WIND_INTERVAL_MAX);
}

void TitlePlayer::SubUpdate(void)
{
	time += GetTimeScale();
	if (time > TIME_WRAP) { time -= TIME_WRAP; }

	UpdateAnchor();
	UpdateWind();
	UpdateSpring();
	UpdateRotation();
}

Vector3 TitlePlayer::GetRight(void)const
{
	return Vector3(std::cosf(baseYaw), 0.0f, -std::sinf(baseYaw));
}

void TitlePlayer::UpdateAnchor(void)
{
	const float bob = std::sinf(time * ANCHOR_BOB_SPEED) * ANCHOR_BOB_AMP;
	const float sway = std::sinf(time * ANCHOR_SWAY_SPEED + 0.5f) * ANCHOR_SWAY_AMP;

	anchorPos = basePos + Vector3::Yonly(bob) + GetRight() * sway;
}

void TitlePlayer::UpdateWind(void)
{
	const float timeScale = GetTimeScale();

	// 風を減衰
	windForce = windForce * std::powf(WIND_DECAY, timeScale);

	windTimer -= timeScale;
	if (windTimer > 0.0f) { return; }

	// 次の突風までの時間
	windTimer = RandRange(WIND_INTERVAL_MIN, WIND_INTERVAL_MAX);

	// 横方向メインのランダムな向き
	const float angle = RandRange(0.0f, DX_TWO_PI_F);
	Vector3 dir(std::cosf(angle), RandRange(-WIND_UP_RANGE, WIND_UP_RANGE), std::sinf(angle));
	dir.Normalize();

	windForce += dir * RandRange(WIND_POWER_MIN, WIND_POWER_MAX);
}

void TitlePlayer::UpdateSpring(void)
{
	PhysicsBody* body = GetPhysicsBody();
	if (body == nullptr) { return; }

	const float timeScale = GetTimeScale();

	// バネ：引っ張り先との差に比例して引き戻す
	const Vector3 springAcc = (trans.pos - anchorPos) * -SPRING_K;

	// ダンパー：速度に比例してブレーキ
	const Vector3 dampAcc = body->GetVelocity() * -DAMPING;

	// 速度に加える（位置は PhysicsBody::Step で進む）
	body->AddVelocity((springAcc + dampAcc + windForce) * timeScale);
}

void TitlePlayer::UpdateRotation(void)
{
	PhysicsBody* body = GetPhysicsBody();
	if (body == nullptr) { return; }

	const Vector3 vel = body->GetVelocity();

	// 横方向の速度（右方向への射影）と縦方向の速度
	const float sideVel = vel.Dot(GetRight());
	const float upVel = vel.y;

	// 速度 → 目標の傾き
	const float targetRoll = Clamp(sideVel * ROLL_FACTOR, -ROLL_MAX, ROLL_MAX);
	const float targetPitch = Clamp(upVel * PITCH_FACTOR, -PITCH_MAX, PITCH_MAX);

	// いきなり傾かないようにゆっくり追従
	const float t = Clamp(ROTATE_LERP * GetTimeScale(), 0.0f, 1.0f);
	roll = TitleLerp(roll, targetRoll, t);
	pitch = TitleLerp(pitch, targetPitch, t);

	// ヨー → ピッチ → ロール の順で合成（ロールが一番内側＝体の前後軸で傾く）
	const Quaternion qYaw = Quaternion::FromRotationY(baseYaw);
	const Quaternion qPitch = Quaternion::FromAxisAngle(Vector3(1.0f, 0.0f, 0.0f), pitch);
	const Quaternion qRoll = Quaternion::FromAxisAngle(Vector3(0.0f, 0.0f, 1.0f), roll);

	trans.SetRotation((qYaw * qPitch * qRoll).Normalized());
}
