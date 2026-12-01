#include "IceGeira.h"

#include "../../../Application/Application.h"

#include "../../../Utility/Utility.h"

#include "../../../Manager/TimeScale/TimeScale.h"

#include "../../Common/CharacterBase/CharacterBase.h"

#include "../../Common/Collider/CapsuleCollider.h"
#include "../../Common/Collider/SphereCollider.h"

#include "../../Common/PhysicsBody/PhysicsBody.h"
#include "../../Common/MotionController/GroundMotionController.h"

#include "../../Common/Shader/DefaultShader.h"

#include "../../../Scene/SceneManager.h"

#include "State/IceGeiraIdleState.h"
#include "State/IceGeiraAttackState.h"
#include "State/IceGeiraMoveState.h"
#include "State/IceGeiraRoarState.h"
#include "State/IceGeiraWarpState.h"
#include "State/IceGeiraTornadoState.h"
#include "State/IceGeiraReactState.h"
#include "State/IceGeiraDieState.h"



void IceGeira::Load(void)
{

#pragma region オブジェクト設定

	// 動的オブジェクトとしての処理を有効にする
	SetColliderMobility(COLLIDER_MOBILITY::Movable);

	// 物理挙動の有効化
	EnablePhysics();

	//重力無効
	GetPhysicsBody()->SetGravityEnabled(false);

	// 物理挙動
	GetPhysicsBody()->SetMode(PhysicsBody::MotionMode::Character);

	// 当たり判定による押し出しを無効にする
	SetContactResponseEnabled(false);

	// 物理衝突時の重さを設定
	GetPhysicsBody()->SetMass(500.0f);

	// 墜落時に跳ねすぎない
	GetPhysicsBody()->SetRestitution(0.2f);

	// 移動制御を生成
	GroundMotionController* groundMotionController = new GroundMotionController();

	// モデル制御情報を設定
	groundMotionController->SetTransform(&trans);
	// 接地判定の参照先を設定
	groundMotionController->SetGroundedSource(&isGround);
	// 加速度を設定
	groundMotionController->SetGroundAcceleration(2.0f);
	groundMotionController->SetAirAcceleration(2.0f);

#pragma endregion


#pragma region モデル設定

	// モデルの読み込み
	trans.LoadModel("Enemy/IceGeira");

	// モデルのスケール設定 
	trans.scale = 3;

	// モデルの中心点のズレの補正
	trans.centerDiff = Vector3(0.0f, 0.0f, 0.0f) * trans.scale;

	// モデルの角度のズレの補正
	trans.SetLocalRotation(Quaternion::FromRotationY(Deg2Rad(180.0f)));

#pragma endregion


#pragma region アニメーション読み込み

	// アニメーションコントローラーの生成
	CreateAnimationController();

	// アニメーションの読み込み
	AddInFbxAnimation((int)ANIME_TYPE::Max, ANIME_SPEED_TABLE, ANIME_LOOP_TABLE);

#pragma endregion


#pragma region コライダーの生成

	// 体の当たり判定：頭から尻尾まで沿う細長いカプセル
	// （着地と接触ダメージ用。矢は素通りさせるので弱点を覆っていてもよい）
	AddCollider(
		new CapsuleCollider(
			COLLIDER_TAG::Enemy,
			Vector3(0.0f, BODY_COLL_OFFSET_Y, BODY_COLL_FRONT_Z) * trans.scale,
			Vector3(0.0f, BODY_COLL_OFFSET_Y, BODY_COLL_BACK_Z) * trans.scale,
			BODY_COLL_RADIUS * trans.scale.MaxElementF()
		)
	); 

#pragma endregion

#pragma region 弱点の生成

	// 穴の場所：ボーン2本の間
	const char* WEAK_FRAME_NAMES[WEAK_POINT_NUM][2] =
	{
		{ "Body_02", "Body_03" },	// 1つ目の穴
		{ "Body_05", "Body_06" },	// 2つ目の穴
		{ "Body_08", "Body_09" },	// 3つ目の穴
	};

	for (int i = 0; i < WEAK_POINT_NUM; i++)
	{
		weakPoints[i] = new WeakPoint(
			trans,
			WEAK_FRAME_NAMES[i][0],
			WEAK_FRAME_NAMES[i][1],
			WEAK_POINT_RADIUS,
			WEAK_POINT_HP,
			[&]() { OnWeekPointHit(); },
			[&]() { OnWeekPointBroken(); }
		);

		AddChildActor(weakPoints[i]);
	}

#pragma endregion

#pragma region 状態設定

	// 待機状態
	AddState(
		STATE::Idle,
		new IceGeiraIdleState(
			SEARCH_RANGE,
			trans.pos,
			playerPos,
			[&]() { AnimePlay(ANIME_TYPE::Idle); },
			[&]() { ChangeState(STATE::Roar); }
		)
	);

	// 移動状態
	AddState(
		STATE::Move,
		new IceGeiraMoveState(
			MOVE_SPEED,
			ARRIVE_RANGE,
			trans.pos,
			moveTarget,
			movePattern,
			[&](const Vector3& dir) { LookDir(dir); },
			[&]() { AnimePlay(ANIME_TYPE::Swim); },
			[&]() { OnMoveArrive(); },
			[&]() { return GetTimeScale(); },
			[&]() { return Vector3(std::sin(currentYaw), 0.0f, std::cos(currentYaw)); }
		)
	);

	// ワープ状態
	AddState(
		STATE::Warp,
		new IceGeiraWarpState(
			WARP_DEPTH,
			WARP_MIN_HEIGHT,
			WARP_ENTER_FRAME,
			VANISH_FRAME,
			WARP_OMEN_FRAME, 
			RISE_OVERSHOOT,
			trans.pos,
			playerPos,
			warpPos,
			isOmen,
			warpPurpose,
			riseTargetY,
			[&](bool visible) { SetVisible(visible); },
			[&]() { AnimePlay(ANIME_TYPE::Swim); },
			[&]() { OnWarpEnd(); },
			[&]() { return GetTimeScale(); }
		)
	);

	// おたけび状態
	AddState(
		STATE::Roar,
		new IceGeiraRoarState(
			isPhaseChange,
			[&]() { AnimePlay(ANIME_TYPE::Roar, false); },
			std::bind(&IceGeira::IsAnimeEnd, this),
			[&]() { OnRoarEnd(); }
		)
	);

	// 攻撃(氷柱)状態
	AddState(
		STATE::Attack,
		new IceGeiraAttackState(
			SHOT_NUM,
			SHOT_INTERVAL,
			ATTACK_WINDUP_FRAME,
			ATTACK_RECOVERY_FRAME,
			trans.pos,
			playerPos,
			[&](const Vector3& dir) { LookDir(dir); },
			[&]() { ShotIcePillar(); },
			[&]() { AnimePlay(ANIME_TYPE::Idle); },
			[&]() { ChangeState(STATE::Warp); }
		)
	);

	//// 竜巻状態
	//AddState(
	//	STATE::Tornado,
	//	new IceGeiraTornadoState(
	//		TORNADO_CHARGE_FRAME,
	//		TORNADO_RECOVERY_FRAME,
	//		[&]() { SpawnTornado(); },
	//		[&]() { AnimePlay(ANIME_TYPE::Idle); },
	//		[&]() { ChangeState(STATE::Attack); }
	//	)
	//);

	// リアクション状態
	AddState(
		STATE::React,
		new IceGeiraReactState(
			hitReact,
			isDie,
			[&]() { AnimePlay(ANIME_TYPE::Damage); },
			std::bind(&IceGeira::IsAnimeEnd, this),
			[&]() { OnReactEnd(); }
		)
	);

	// 死亡(墜落)状態
	AddState(
		STATE::Die,
		new IceGeiraDieState(
			isDie,
			isFlyEnd,
			isGround,
			[&](bool enabled) { GetPhysicsBody()->SetGravityEnabled(enabled); },
			[&]() { AnimePlay(ANIME_TYPE::Death); },
			std::bind(&IceGeira::IsAnimeEnd, this)
		)
	);

	// ----- 割り込み：リアクション -----
	RegisterStateTransition(STATE::Idle, STATE::React);
	RegisterStateTransition(STATE::Move, STATE::React);
	//RegisterStateTransition(STATE::Attack, STATE::React);
	//RegisterStateTransition(STATE::Tornado, STATE::React);

	// ----- 割り込み：第2フェーズ移行(おたけび) -----
	RegisterStateTransition(STATE::Move, STATE::Roar);
	//RegisterStateTransition(STATE::Attack, STATE::Roar);
	RegisterStateTransition(STATE::Warp, STATE::Roar);

	// ----- 割り込み：死亡 -----
	RegisterStateTransition(STATE::Idle, STATE::Die);
	RegisterStateTransition(STATE::Move, STATE::Die);
	RegisterStateTransition(STATE::Warp, STATE::Die);
	RegisterStateTransition(STATE::Roar, STATE::Die);
	//RegisterStateTransition(STATE::Attack, STATE::Die);
	//RegisterStateTransition(STATE::Tornado, STATE::Die);
	RegisterStateTransition(STATE::React, STATE::Die);

#pragma endregion

}

void IceGeira::OnCollision(COLLIDER_TAG ownTag, const ColliderBase& other, const CollisionResult& result)
{
	// 消えている間は何もしない
	if (!isVisible) { return; }

	if (ownTag != COLLIDER_TAG::Enemy) { return; }

	// 無敵中は無視
	if (invincibleFrame > 0) { return; }

	//// プレイヤーの切り付け攻撃
	//if (other.GetTag() == COLLIDER_TAG::PlayerBow) {
	//	Damage(20);

	//	// ヒットストップ
	//	TimeScale::GetIns().HitStop(3);

	//	if (!IsDead()) { hitReact = true; }
	//}
}

void IceGeira::SubUpdate(void)
{
	// 生きている間は毎フレーム向きを更新
	if (!isDie) { UpdateRotation(); }

	// 無敵猶予フレーム処理
	if (invincibleFrame > 0 && GetTimeScale() > 0.0f) { invincibleFrame--; }

	// 死亡判定
	if (IsDead()) {

		// 死亡したとき墜落させるために重力付与
		if (!isDie) { GetPhysicsBody()->SetGravityEnabled(true); }

		// 当たり判定による押し出しを有効にする
		SetContactResponseEnabled(true);

		OnDeath();
		isDie = true;
	}

	// デバッグ用
	if (CheckHitKey(KEY_INPUT_0)) {
		Damage(200);
	}

	if (CheckHitKey(KEY_INPUT_1)) {
		hitReact = true;
		Damage(10);
	}
}

void IceGeira::SubDraw(void)
{
	DrawFormatString(500, 0, 0xffffff, "IceGeiraHP %d", hp);

	// 周回ルートの可視化
	for (int i = 0; i < PATROL_POINT_NUM; i++)
	{
		const Vector3& now = routePoint[i];
		const Vector3& next = routePoint[(i + 1) % PATROL_POINT_NUM];

		// 長方形の辺（黄色）
		DrawLine3D(now.ToVECTOR(), next.ToVECTOR(), GetColor(255, 255, 0));

		// 角の球：今向かっている角は赤、それ以外は水色
		const unsigned int color = (isPatrolling && i == routeIndex)
			? GetColor(255, 0, 0)
			: GetColor(0, 200, 255);

		DrawSphere3D(now.ToVECTOR(), 80.0f, 8, color, color, TRUE);

		// 角の番号を画面に表示
		const VECTOR screen = ConvWorldPosToScreenPos(now.ToVECTOR());
		if (screen.z > 0.0f && screen.z < 1.0f)
		{
			DrawFormatString((int)screen.x, (int)screen.y, 0xffffff, "%d", i);
		}
	}

	// ボスから今の目的地への線（白）
	DrawLine3D(trans.pos.ToVECTOR(), moveTarget.ToVECTOR(), GetColor(255, 255, 255));

	// ワープの予兆：出現位置に球と、上への線
	if (isOmen)
	{
		DrawSphere3D(warpPos.ToVECTOR(), 150.0f, 12, GetColor(180, 0, 255), GetColor(180, 0, 255), TRUE);

		const Vector3 top(warpPos.x, PATROL_HEIGHT, warpPos.z);
		DrawLine3D(warpPos.ToVECTOR(), top.ToVECTOR(), GetColor(180, 0, 255));
	}

	// 状態の確認用
	DrawFormatString(500, 20, 0xffffff, "patrol:%d  index:%d", isPatrolling, routeIndex);
}

#pragma region ダメージ関数

void IceGeira::UpdateRotation(void)
{
	// 目標までの差
	float diff = targetYaw - currentYaw;

	// 最短の向きで回るように、差を -π〜π に収める
	while (diff > DX_PI_F) { diff -= DX_TWO_PI_F; }
	while (diff < -DX_PI_F) { diff += DX_TWO_PI_F; }

	// 1フレームに回れる最大角度（移動量 ÷ 半径 で円を描く角速度になる）
	const float maxTurn = (MOVE_SPEED / 300.0f) * GetTimeScale();

	// 差を最大角度までに制限して足す（一定の速さで回る）
	if (diff > maxTurn) { diff = maxTurn; }
	if (diff < -maxTurn) { diff = -maxTurn; }

	currentYaw += diff;

	// -π〜π に戻す
	while (currentYaw > DX_PI_F) { currentYaw -= DX_TWO_PI_F; }
	while (currentYaw < -DX_PI_F) { currentYaw += DX_TWO_PI_F; }

	// 上下の傾き
	float pitchDiff = targetPitch - currentPitch;

	// 1フレームに傾けられる最大角度で制限
	const float maxPitch = PITCH_SPEED * GetTimeScale();
	if (pitchDiff > maxPitch) { pitchDiff = maxPitch; }
	if (pitchDiff < -maxPitch) { pitchDiff = -maxPitch; }

	currentPitch += pitchDiff;

	// X（傾き）→ Y（向き）の順に回す
	trans.SetRotation(Quaternion::FromEulerXZY(Vector3(currentPitch, currentYaw, 0.0f)));

	//trans.SetRotation(Quaternion::FromRotationY(currentYaw));
}

void IceGeira::CreatePatrolRoute(const Vector3 center)
{
	// 1点ごとの角度（8点なら45度ずつ）
	const float step = DX_TWO_PI_F / PATROL_POINT_NUM;

	// 前の4点と同じく「左奥」から始めるために-45度ずらす
	const float startAngle = -DX_PI_F / 4.0f;

	for (int i = 0; i < PATROL_POINT_NUM; i++)
	{
		// 角度が増えると +Z → +X → -Z の順（前と同じ時計回り）
		const float angle = startAngle + step * i;

		// LookDirの atan2(x, z) とそろえて、xにsin・zにcos
		routePoint[i] = Vector3(
			center.x + std::sin(angle) * PATROL_HALF_X,
			PATROL_HEIGHT,
			center.z + std::cos(angle) * PATROL_HALF_Z
		);
	}
}
void IceGeira::StartPatrol(const Vector3 center)
{

	// パトロールルートを生成
	CreatePatrolRoute(center);

	isPatrolling = true;

	// 一番近い点の1つ手前にしておくと、SetNextPatrolTargetでその点が最初の目標になる
	routeIndex = FindNearestRouteIndex();
	
	// 動きのパターン
	movePattern = IceGeiraMoveState::MOVE_PATTERN::Horizontal;

	SetNextPatrolTarget();

	ChangeState(STATE::Move);
}

void IceGeira::SetNextPatrolTarget(void)
{
	// 次の角へ（3の次は0に戻る）
	routeIndex = (routeIndex + 1) % PATROL_POINT_NUM;

	// MoveStateは参照でこの変数を見ているので、代入するだけで目標が変わる
	moveTarget = routePoint[routeIndex];
}

int IceGeira::FindNearestRouteIndex(void)
{
	int nearestIndex = 0;
	float nearestDistSq = FLT_MAX;

	for (int i = 0; i < PATROL_POINT_NUM; i++)
	{
		// 高さは無視して水平の距離だけで比べる
		const float dx = routePoint[i].x - trans.pos.x;
		const float dz = routePoint[i].z - trans.pos.z;
		const float distSq = dx * dx + dz * dz;

		if (distSq < nearestDistSq)
		{
			nearestDistSq = distSq;
			nearestIndex = i;
		}
	}

	return nearestIndex;
}

void IceGeira::StartPatrol(void)
{
	isPatrolling = true;

	// 一番近い点の次から回り始める
	routeIndex = FindNearestRouteIndex();

	// 動きのパターン
	movePattern = IceGeiraMoveState::MOVE_PATTERN::Horizontal;

	SetNextPatrolTarget();

	ChangeState(STATE::Move);
}

int IceGeira::FindFarthestRouteIndex(void)
{
	int farthestIndex = 0;
	float farthestDistSq = -1.0f;

	// 基準はプレイヤー（いなければ自分）
	const Vector3 base = (playerPos != nullptr) ? *playerPos : trans.pos;

	for (int i = 0; i < PATROL_POINT_NUM; i++)
	{
		// 高さは無視して水平の距離だけで比べる
		const float dx = routePoint[i].x - base.x;
		const float dz = routePoint[i].z - base.z;
		const float distSq = dx * dx + dz * dz;

		if (distSq > farthestDistSq)
		{
			farthestDistSq = distSq;
			farthestIndex = i;
		}
	}

	return farthestIndex;
}

void IceGeira::OnWeekPointHit(void)
{
	// 全弱点のヒット数の合計でHPが0になるように減らす
	const int damage = maxHp / (WEAK_POINT_NUM * WEAK_POINT_HP);
	hp = (std::max)(0, hp - damage);

	// 当たったら必ずひるむ
	if (!IsDead()) { hitReact = true; }
}

void IceGeira::OnWeekPointBroken(void)
{
	brokenCount++;

	// 全部壊したら撃破（端数でHPが残らないように0にする）
	if (brokenCount >= WEAK_POINT_NUM)
	{
		hp = 0;
	}
}

void IceGeira::Damage(int damage) {
	// 死亡後・無敵中は受け付けない
	if (IsDead() || invincibleFrame > 0) { return; }

	hp = (std::max)(0, hp - damage);

	invincibleFrame = INVINCIBLE_FRAME_MAX;
}

#pragma endregion

void IceGeira::OnDeath(void)
{
	// 墜落し終わっていて、まだ遷移を呼んでいないときだけ
	if (isFlyEnd && !isClearRequested)
	{
		SceneManager::GetIns().ChangeSceneFade(SCENE_ID::GameClear);
		isClearRequested = true;
	}
}

void IceGeira::LookDir(const Vector3& dir)
{
	// 高さは無視して水平方向だけで向きを決める
	const float x = dir.x;
	const float z = dir.z;

	// ほぼ長さ0のときは向きが決まらないので何もしない
	if (x * x + z * z < 0.0001f) { return; }

	// +Z方向を0度として、dirの方向へのY軸回転角を求める
	targetYaw = std::atan2(x, z);
}

void IceGeira::LookPitch(float pitch)
{
	// 真上・真下を超えてのけぞらないように -90度〜90度 に収める
	const float limit = DX_PI_F * 0.5f;

	targetPitch = std::clamp(pitch, -limit, limit);
}

void IceGeira::SetVisible(bool visible)
{
	isVisible = visible;

	// 見た目
	SetIsDraw(visible);

	// 体の判定（見えないボスに押し出されないように）
	SetJudgeFlg(visible);

	// 弱点の判定
	for (WeakPoint* weakPoint : weakPoints)
	{
		if (weakPoint != nullptr) { weakPoint->SetActive(visible); }
	}
}

void IceGeira::ShotIcePillar(void)
{
}

void IceGeira::SpawnTornado(void)
{
}

void IceGeira::OnMoveArrive(void)
{
	// 周回中：Stateは変えずに次の角へ
	if (isPatrolling)
	{
		SetNextPatrolTarget();
		return;
	}

	if (isRising)
	{
		isRising = false;

		// プレイヤーを中心に周回ルートを作り直す
		CreatePatrolRoute(playerPos != nullptr ? *playerPos : ENTRY_POS);

		// プレイヤーから一番遠い点に出現させる
		warpPos = routePoint[FindFarthestRouteIndex()];

		// 次のワープは周回用
		warpPurpose = IceGeiraWarpState::WARP_PURPOSE::ToPatrol;

		ChangeState(STATE::Warp);
		return;
	}

	// それ以外（登場・ホール）：予約しておいたStateへ
	ChangeState(nextStateAfterMove);
}

void IceGeira::OnRoarEnd(void)
{
	// 最初の周回はデフォルトの位置
	CreatePatrolRoute(ENTRY_POS);
	StartPatrol();
}

void IceGeira::OnWarpEnd(void)
{
	// 突き上げ
	if (warpPurpose == IceGeiraWarpState::WARP_PURPOSE::ToRise)
	{
		// 体を縦にする
		LookPitch(-DX_PI_F * 0.5f);
		currentPitch = targetPitch;

		isRising = true;
		isPatrolling = false;
		movePattern = IceGeiraMoveState::MOVE_PATTERN::Vertical;

		// 予兆の瞬間のプレイヤーの高さ＋少し上まで突き抜ける
		moveTarget = Vector3(trans.pos.x, riseTargetY, trans.pos.z);

		ChangeState(STATE::Move);
		return;
	}

	// 消えている間に傾きが戻っていなくても、出現した瞬間は水平にしておく
	currentPitch = 0.0f;
	targetPitch = 0.0f;

	// ルートは上昇の到着で作ってあるので、作り直さずに周回開始
	StartPatrol();

	// 最初の目標の方を向いた状態で出てくる（ぐるっと回るのが見えないように）
	LookDir(moveTarget - trans.pos);
	currentYaw = targetYaw;
}

void IceGeira::OnReactEnd(void)
{
	isRising = false;

	currentPitch = 0.0f;
	targetPitch = 0.0f;

	// ワープホールの位置を決める
	holePos = trans.pos + trans.GetForward() * HOLE_DISTANCE;

	// パトロールをやめる
	isPatrolling = false;

	// 移動目的地を変更。ホールにする
	moveTarget = holePos;
	movePattern = IceGeiraMoveState::MOVE_PATTERN::Horizontal;

	// 次のワープは突き上げ用
	warpPurpose = IceGeiraWarpState::WARP_PURPOSE::ToRise;

	// 着いたらワープ
	nextStateAfterMove = STATE::Warp;

	// 移動
	ChangeState(STATE::Move);
}
