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

#include "Weapon/IceGeiraIcicle.h"
#include "Weapon/IceGeiraTornado.h"

#include "WarpHole.h"
#include "../../../Manager/Effect/Effect.h"
#include "../../Common/Shader/WarpDissolveShader.h"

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

	// モデルのスケール設定（大きさは IceGeira.h の BOSS_SCALE で変える）
	trans.scale = BOSS_SCALE;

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

	// ボーン名の確認用（確認が終わったら消してOK）
	DebugPrintFrameNames();

	// 背骨のフレーム番号を取っておく
	for (int i = 0; i < BODY_BONE_NUM; i++)
	{
		bodyFrames[i] = MV1SearchFrame(trans.model, BODY_BONE_NAMES[i]);
	}

	// ボーンの間ごとにカプセルを作る（位置は UpdateBodyColliders で毎フレーム合わせる）
	// （着地と接触ダメージ用。矢は素通りさせるので弱点を覆っていてもよい）
	const float scale = trans.scale.MaxElementF();

	for (int i = 0; i < BODY_SEG_NUM; i++)
	{
		CapsuleCollider* collider = new CapsuleCollider(
			COLLIDER_TAG::IceGeira,
			Vector3(),
			Vector3(),
			BODY_SEG_RADIUS[i] * scale
		);

		AddCollider(collider);
		bodyColliders.push_back(collider);
	}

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

#pragma region 氷柱の生成（プール）

	// ※AddChildActor でボスのタイムスケールグループが氷柱にコピーされる
	for (int i = 0; i < ICICLE_POOL_NUM; i++)
	{
		// 1本目はパスから読み込み、2本目以降は1本目のモデルを複製
		// （1本目は AddChildActor の中で Load 済みなので、ハンドルが入っている）
		const int baseModel = (i == 0) ? -1 : icicles[0]->GetTrans().model;

		icicles[i] = new IceGeiraIcicle(
			ICICLE_MODEL_PATH,
			ICICLE_RADIUS * ICICLE_SCALE,
			Vector3(ICICLE_SCALE),
			baseModel
		);

		AddChildActor(icicles[i]);
	}

#pragma endregion

#pragma region 竜巻の生成（プール）

	for (int i = 0; i < TORNADO_MAX; i++)
	{
		tornadoes[i] = new IceGeiraTornado(TORNADO_RADIUS, TORNADO_HEIGHT);

		AddChildActor(tornadoes[i]);
	}

#pragma endregion

	// ワープホール
	enterHole = new WarpHole(HOLE_RADIUS);
	AddChildActor(enterHole);
	exitHole = new WarpHole(HOLE_RADIUS);
	AddChildActor(exitHole);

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
			RISE_SPEED_RATE,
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
			// 体の原点の深さ・最低の高さ（ホールより EMERGE_OFFSET 下。頭がホールの下から出てくるように）
			WARP_DEPTH + EMERGE_OFFSET,
			WARP_MIN_HEIGHT - EMERGE_OFFSET,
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
			ATTACK_RANGE,
			trans.pos,
			playerPos,
			[&]() { return CanStartAttack(); },
			[&]() { return GetTimeScale(); },
			[&](const Vector3& dir) { LookDir(dir); },
			[&]() { return ShotIcePillar(); },
			[&]() { AnimePlay(ANIME_TYPE::Idle); },
			[&]() { OnAttackExit(); },
			[&]() { OnAttackEnd(); }
		)
	);

	// 竜巻状態
	AddState(
		STATE::Tornado,
		new IceGeiraTornadoState(
			TORNADO_CHARGE_FRAME,
			TORNADO_RECOVERY_FRAME,
			[&]() { return GetTimeScale(); },
			[&]() { LookDir(TORNADO_FRONT); },
			[&]() { SpawnTornado(); },
			[&]() { AnimePlay(ANIME_TYPE::Idle); },
			[&]() { ChangeState(STATE::Attack); }
		)
	);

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
	RegisterStateTransition(STATE::Attack, STATE::React);
	RegisterStateTransition(STATE::Tornado, STATE::React);

	// ----- 周回中にプレイヤーが範囲内：氷柱攻撃 -----
	RegisterStateTransition(STATE::Move, STATE::Attack);

	// ----- 第2フェーズ移行(おたけび) -----
	// 割り込みにはしない。6ヒット目 → ホール → ワープ → 定位置に着いたら ChangeState で直接 Roar に入る
	// （割り込みにすると、ホールへ向かう途中などで Roar が始まってしまう）

	// ----- 割り込み：死亡 -----
	RegisterStateTransition(STATE::Idle, STATE::Die);
	RegisterStateTransition(STATE::Move, STATE::Die);
	RegisterStateTransition(STATE::Warp, STATE::Die);
	RegisterStateTransition(STATE::Roar, STATE::Die);
	RegisterStateTransition(STATE::Attack, STATE::Die);
	RegisterStateTransition(STATE::Tornado, STATE::Die);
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
	// シェーダーはメインスレッド（Update）で作る（Loadで作ると固まるため）
	if (warpShader == nullptr)
	{
		warpShader = new WarpDissolveShader(ShaderVertexType());
		CreateShader(warpShader);
	}

	// ホールから出きった／入りきったの判定
	UpdateWarpCut();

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

	if (isOmen && !prevOmen) { OpenExitHole(); }

	prevOmen = isOmen;


	// デバッグ用
	if (CheckHitKey(KEY_INPUT_0)) {
		Damage(200);
	}

	if (CheckHitKey(KEY_INPUT_1)) {
		hitReact = true;
		Damage(10);
	}

	// デバッグ：2キーで第2フェーズ（竜巻3本）、3キーで竜巻5本の状態へ
	const bool key2 = CheckHitKey(KEY_INPUT_2) != 0;
	const bool key3 = CheckHitKey(KEY_INPUT_3) != 0;

	if (key2 && !prevDebugKey2) { DebugSkipToPhase2(WEAK_POINT_NUM * WEAK_POINT_HP); }
	if (key3 && !prevDebugKey3) { DebugSkipToPhase2(TORNADO_INCREASE_HIT); }

	prevDebugKey2 = key2;
	prevDebugKey3 = key3;

	// 体のカプセルを骨に合わせる
	UpdateBodyColliders();

	// エフェクト
	UpdateEffects();

	// ワープのデバッグ（いらなくなったらこの行を消す）
	UpdateWarpDebug();
}

void IceGeira::UpdateEffects(void)
{
	const int nowState = GetState();

	// ===== 咆哮：入った瞬間から、少しおきに衝撃波 =====
	if (nowState == static_cast<int>(STATE::Roar)) {

		if (fxPrevState != nowState) {
			roarFxTimer = 0.0f;
			roarFxCount = 0;
		}

		if (roarFxCount < ROAR_WAVE_NUM && roarFxTimer >= roarFxCount * ROAR_WAVE_INTERVAL) {
			// 形態変化の咆哮は強く
			Effect::RoarWave(GetHeadPos(), isPhaseRoar);
			roarFxCount++;
		}

		roarFxTimer += GetTimeScale();
	}

	fxPrevState = nowState;

	// ===== 突き上げの予兆：下のホールから上へ伸びる柱 =====
	if (isOmen && warpPurpose == IceGeiraWarpState::WARP_PURPOSE::ToRise) {
		Effect::RiseOmen(exitHolePos, riseTargetY, RISE_OMEN_RADIUS);
	}

	// ===== 撃破・墜落 =====
	if (isDie && !fxPrevDie) { Effect::BossDefeat(GetHeadPos()); }
	if (isFlyEnd && !fxPrevFlyEnd) { Effect::BossCrash(trans.pos); }

	fxPrevDie = isDie;
	fxPrevFlyEnd = isFlyEnd;
}

Vector3 IceGeira::GetHeadPos(void) const
{
	if (bodyFrames[0] < 0) { return trans.pos; }
	return MV1GetFramePosition(trans.model, bodyFrames[0]);
}


void IceGeira::SubDraw(void)
{
	// ワープのデバッグ表示（F3で切り替え）
	DrawWarpDebug();

	//float minD, maxD;
	//GetBoneDistRange(minD, maxD);
	//DrawFormatString(1000, 40, 0xffffff, "cut:%d maxD:%.0f timer:%.0f", (int)warpCut, maxD, enterTimer);

	//DrawFormatString(500, 0, 0xffffff, "IceGeiraHP %d", hp);

	//// 周回ルートの可視化
	//for (int i = 0; i < PATROL_POINT_NUM; i++)
	//{
	//	const Vector3& now = routePoint[i];
	//	const Vector3& next = routePoint[(i + 1) % PATROL_POINT_NUM];

	//	// 長方形の辺（黄色）
	//	DrawLine3D(now.ToVECTOR(), next.ToVECTOR(), GetColor(255, 255, 0));

	//	// 角の球：今向かっている角は赤、それ以外は水色
	//	const unsigned int color = (isPatrolling && i == routeIndex)
	//		? GetColor(255, 0, 0)
	//		: GetColor(0, 200, 255);

	//	DrawSphere3D(now.ToVECTOR(), 80.0f, 8, color, color, TRUE);

	//	// 角の番号を画面に表示
	//	const VECTOR screen = ConvWorldPosToScreenPos(now.ToVECTOR());
	//	if (screen.z > 0.0f && screen.z < 1.0f)
	//	{
	//		DrawFormatString((int)screen.x, (int)screen.y, 0xffffff, "%d", i);
	//	}
	//}

	//// ボスから今の目的地への線（白）
	//DrawLine3D(trans.pos.ToVECTOR(), moveTarget.ToVECTOR(), GetColor(255, 255, 255));

	// ワープの予兆：出現位置に球と、上への線
	//if (isOmen)
	//{
	//	DrawSphere3D(warpPos.ToVECTOR(), 150.0f, 12, GetColor(180, 0, 255), GetColor(180, 0, 255), TRUE);

	//	const Vector3 top(warpPos.x, PATROL_HEIGHT, warpPos.z);
	//	DrawLine3D(warpPos.ToVECTOR(), top.ToVECTOR(), GetColor(180, 0, 255));
	//}

	//// 状態の確認用
	//DrawFormatString(500, 20, 0xffffff, "patrol:%d  index:%d", isPatrolling, routeIndex);
}

void IceGeira::UpdateBodyColliders(void)
{
	if (bodyColliders.empty()) { return; }

	// ボーン位置を今の座標・向きに更新してから取る
	// （消えている間は描画されず、ボーンが古い場所のままになるため）
	trans.Attach();

	// ホールを出入りしている途中か
	const bool isCutting = (warpCut == WARP_CUT::Enter || warpCut == WARP_CUT::Exit);

	for (int i = 0; i < BODY_SEG_NUM; i++)
	{
		CapsuleCollider* collider = bodyColliders[i];

		// ボーンが見つかっていないカプセルは使わない
		if (bodyFrames[i] < 0 || bodyFrames[i + 1] < 0)
		{
			collider->SetJudgeFlg(false);
			continue;
		}

		const Vector3 posA = MV1GetFramePosition(trans.model, bodyFrames[i]);
		const Vector3 posB = MV1GetFramePosition(trans.model, bodyFrames[i + 1]);

		collider->SetWorldPoints(posA, posB);

		bool active = true;

		// 入りきった後は全部切る
		if (warpCut == WARP_CUT::Entered) { active = false; }

		// 切り口より向こう側（ホールの中）にあるカプセルは切る
		// （GetBoneDistRange と同じで、＋が残る側）
		if (isCutting)
		{
			const Vector3 mid = (posA + posB) * 0.5f;
			active = ((mid - cutPos).Dot(cutDir) >= 0.0f);
		}

		collider->SetJudgeFlg(active);
	}
}

void IceGeira::DebugPrintFrameNames(void) const
{
	const int frameNum = MV1GetFrameNum(trans.model);

	for (int i = 0; i < frameNum; i++)
	{
		char buf[256];
		sprintf_s(buf, "IceGeira frame[%d] : %s\n", i, MV1GetFrameName(trans.model, i));
		OutputDebugStringA(buf);
	}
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
	const float maxTurn = (MOVE_SPEED / TURN_RADIUS) * GetTimeScale();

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

void IceGeira::OpenExitHole(void)
{
	if (warpPurpose == IceGeiraWarpState::WARP_PURPOSE::ToRise)
	{
		// 突き上げ：真下から上へ
		// 頭が原点より前にあるので、ホールは原点の EMERGE_OFFSET 上に開く
		// （原点に開くと、出てきた瞬間に頭がもうホールの上にはみ出ている）
		exitDir = Vector3(0.0f, 1.0f, 0.0f);
		exitHolePos = warpPos + exitDir * EMERGE_OFFSET;
	}
	else
	{
		// 横から：出現位置の少し前にホールを置いて、くぐって出てくる
		exitDir = GetEmergeDir();
		exitHolePos = warpPos + exitDir * EMERGE_OFFSET;
	}

	exitHole->Open(exitHolePos, exitDir, HOLE_OPEN_FRAME);

	WarpDebugLog("EXIT_HOLE_OPEN");
}

Vector3 IceGeira::GetEmergeDir(void) const
{
	// 竜巻の定位置へ：正面に向かって進む
	if (isTornadoWarp) { return TORNADO_FRONT; }

	// 周回へ：出現位置に一番近い点の「次の点」に向かう（StartPatrol と同じ選び方）
	int nearest = 0;
	float nearestDistSq = FLT_MAX;
	for (int i = 0; i < PATROL_POINT_NUM; i++)
	{
		const float dx = routePoint[i].x - warpPos.x;
		const float dz = routePoint[i].z - warpPos.z;
		const float distSq = dx * dx + dz * dz;
		if (distSq < nearestDistSq) { nearestDistSq = distSq; nearest = i; }
	}

	Vector3 dir = routePoint[(nearest + 1) % PATROL_POINT_NUM] - warpPos;
	dir.y = 0.0f;

	// 向きが決まらないときは正面
	if (dir.LengthSq() < 0.0001f) { return TORNADO_FRONT; }

	dir.Normalize();
	return dir;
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

void IceGeira::StartWarpCut(WARP_CUT type, const Vector3& pos, const Vector3& keepDir)
{
	warpCut = type;
	cutPos = pos;
	cutDir = keepDir;
	enterTimer = 0.0f;

	if (warpShader == nullptr) { return; }
	warpShader->StartCut(pos.ToVECTOR(), keepDir.ToVECTOR());

	// 切り口から体の内側（裏面）が見えるように、裏面カリングを切る
	const int meshNum = MV1GetMeshNum(trans.model);
	if (defaultCulling.empty())
	{
		for (int i = 0; i < meshNum; i++) { defaultCulling.push_back(MV1GetMeshBackCulling(trans.model, i)); }
	}
	for (int i = 0; i < meshNum; i++) { MV1SetMeshBackCulling(trans.model, i, DX_CULLING_NONE); }
}

void IceGeira::StopWarpCut(void)
{
	warpCut = WARP_CUT::None;
	isRiseHole = false;

	if (warpShader == nullptr) { return; }
	warpShader->StopCut();

	// 裏面カリングを元に戻す
	for (int i = 0; i < (int)defaultCulling.size(); i++)
	{
		MV1SetMeshBackCulling(trans.model, i, defaultCulling[i]);
	}
}

void IceGeira::GetBoneDistRange(float& outMin, float& outMax) const
{
	outMin = FLT_MAX;
	outMax = -FLT_MAX;

	const VECTOR planePos = cutPos.ToVECTOR();
	const VECTOR planeDir = cutDir.ToVECTOR();

	// 全ボーンの位置を、切り面からの距離（＋：残る側　－：ホールの向こう側）にする
	const int frameNum = MV1GetFrameNum(trans.model);
	for (int i = 0; i < frameNum; i++)
	{
		const VECTOR framePos = MV1GetFramePosition(trans.model, i);
		const float d = VDot(VSub(framePos, planePos), planeDir);

		if (d < outMin) { outMin = d; }
		if (d > outMax) { outMax = d; }
	}
}

void IceGeira::UpdateWarpCut(void)
{
	if (warpCut == WARP_CUT::None || warpCut == WARP_CUT::Entered) { return; }

	// ボーン位置を今の座標・向きに更新してから判定する
	// （消えている間は描画されず、ボーンが消える前の場所のままになっているため）
	trans.Attach();

	float minD = 0.0f;
	float maxD = 0.0f;
	GetBoneDistRange(minD, maxD);

	// ----- 下のホールから出てくる途中 -----
	if (warpCut == WARP_CUT::Exit)
	{
		// 一番下のボーンまで面の上に出きった
		if (minD > HOLE_ENTER_MARGIN)
		{
			exitHole->Close(HOLE_CLOSE_FRAME);

			// 上昇中：今度は上の入口ホールで切る（ホールより下を残す）
			if (isRiseHole) { StartWarpCut(WARP_CUT::Enter, riseHolePos, Vector3(0.0f, -1.0f, 0.0f)); }
			else { StopWarpCut(); }

			// 横のホールから尻尾まで出きった：ここで初めて周回を始める
			// （出きる前に向きを変えると、ホールに残った尻尾が何もないところで切れて見えるため）
			if (isEmerging)
			{
				isEmerging = false;
				WarpDebugLog("EMERGE_DONE");
				StartPatrol();
			}
		}
		return;
	}
	
	// 頭がホールに近づいたら弱点を止める（半分入った状態で撃たれてReactに飛ばないように）
	// ※ SetVisible(true) で出てきたときに戻る
	if (minD < HOLE_ENTER_MARGIN)
	{
		for (WeakPoint* weakPoint : weakPoints)
		{
			if (weakPoint != nullptr) { weakPoint->SetActive(false); }
		}
	}

	enterTimer += GetTimeScale();

	// 一番手前のボーンまでホールの向こうに入りきった（または保険のタイムアウト）
	if (maxD < -HOLE_VANISH_MARGIN || enterTimer >= ENTER_TIMEOUT_FRAME) 
	{
		// 入りきる前にタイムアウトした（＝距離か時間の設定が足りていない）
		if (maxD >= -HOLE_VANISH_MARGIN) { WarpDebugLog("!TIMEOUT_ENTER"); }

		OnFullyEntered();
	}
}

void IceGeira::OnFullyEntered(void)
{
	WarpDebugLog("FULLY_ENTERED");

	// 切ったまま消えるのを待つ（ここでStopすると体が一瞬戻って見えるため）
	warpCut = WARP_CUT::Entered;

	// 上昇の先の入口に入った
	if (isRising)
	{
		isRising = false;
		DecideWarpAfterRise();
		return;
	}

	// 被弾して横のホールに入った（ワープ先は OnReactEnd で決め済み）
	ChangeState(STATE::Warp);
}

void IceGeira::DecideWarpAfterRise(void)
{
	// 第2フェーズ：定位置の後ろへワープ → また竜巻
	if (phase >= 2)
	{
		warpPos = GetTornadoWarpPos();
		isTornadoWarp = true;
		warpPurpose = IceGeiraWarpState::WARP_PURPOSE::ToPatrol;

		ChangeState(STATE::Warp);
		return;
	}

	// プレイヤーを中心に周回ルートを作り直して、一番遠い点に出現
	CreatePatrolRoute(playerPos != nullptr ? *playerPos : ENTRY_POS);
	warpPos = routePoint[FindFarthestRouteIndex()];
	warpPurpose = IceGeiraWarpState::WARP_PURPOSE::ToPatrol;

	ChangeState(STATE::Warp);
}

#pragma endregion
void IceGeira::OnWeekPointHit(void)
{
	hitCount++;

	// 総ヒット数（12）でHPが0になるように減らす（HPは表示用。撃破は弱点の数で判定）
	const int damage = maxHp / TOTAL_HIT;
	hp = (std::max)(0, hp - damage);

	// 第2フェーズは、攻撃を受けたら竜巻が縮んで消える
	if (phase >= 2) { VanishTornadoes(); }

	// 当たったら必ずひるむ
	if (!IsDead()) { hitReact = true; }
}

void IceGeira::OnWeekPointBroken(void)
{
	brokenCount++;

	// 第1フェーズの弱点を全部壊した → 第2フェーズへ
	// （このあと React → ホール → 定位置の後ろへワープ → 定位置で Roar → 弱点復活 → 竜巻）
	if (phase == 1 && brokenCount >= WEAK_POINT_NUM)
	{
		phase = 2;
		isPhaseRoar = true;
		return;
	}

	// 第2フェーズの弱点も全部壊したら撃破（端数でHPが残らないように0にする）
	if (brokenCount >= WEAK_POINT_NUM * PHASE_NUM)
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
	// 同じ状態への切り替えは無視
	if (visible == isVisible) { return; }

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

	// ----- 消えた：入口を閉じて、切るのをやめる -----
	if (!visible)
	{
		enterHole->Close(HOLE_CLOSE_FRAME);
		StopWarpCut();
		return;
	}

	// ----- 出てきた：出口ホールの向こう側だけ見せる -----
	// （出きったら UpdateWarpCut で出口を閉じる）
	StartWarpCut(WARP_CUT::Exit, exitHolePos, exitDir);

	// ホールから飛び出してくる氷しぶき
	Effect::WarpBurst(exitHolePos, exitDir);

	// 突き上げなら、上昇の行き先に入口を開いておく
	if (warpPurpose == IceGeiraWarpState::WARP_PURPOSE::ToRise)
	{
		riseHolePos = Vector3(warpPos.x, riseTargetY - RISE_HOLE_DOWN, warpPos.z);
		enterHole->Open(riseHolePos, Vector3(0.0f, -1.0f, 0.0f), HOLE_OPEN_FRAME);
		isRiseHole = true;
	}
}

bool IceGeira::ShotIcePillar(void)
{
	if (playerPos == nullptr) { return false; }

	// 空いている氷柱を1本出す（照準→発射は氷柱側で進む）
	for (IceGeiraIcicle* icicle : icicles)
	{
		if (icicle == nullptr || icicle->IsActive()) { continue; }

		icicle->Spawn(
			RandomIcicleSpawnPos(),
			playerPos,
			ICICLE_GROW_FRAME,
			ICICLE_AIM_FRAME,
			ICICLE_SPEED,
			ICICLE_LIFE_FRAME
		);
		return true;
	}

	// 全部使用中
	return false;
}

Vector3 IceGeira::RandomIcicleSpawnPos(void) const
{
	// ボスのまわりの円周上のランダムな角度
	const float angle = Deg2Rad((float)GetRand(359));

	// 高さを ±ICICLE_SPAWN_HEIGHT_RAND でばらつかせる
	const float randRate = ((float)GetRand(2000) / 1000.0f) - 1.0f;
	const float height = ICICLE_SPAWN_HEIGHT + randRate * ICICLE_SPAWN_HEIGHT_RAND;

	return trans.pos + Vector3(
		std::sin(angle) * ICICLE_SPAWN_RADIUS,
		height,
		std::cos(angle) * ICICLE_SPAWN_RADIUS
	);
}

bool IceGeira::CanStartAttack(void) const
{
	// 見えていて、周回中で、IndexPointを1つ進めた後
	return isVisible && isPatrolling && isAttackReady;
}

void IceGeira::OnAttackExit(void)
{
	// 次は IndexPoint を1つ進めるまで攻撃しない
	isAttackReady = false;

	// 被弾などで中断されたとき、照準中の氷柱は消す（飛んでいるものはそのまま）
	for (IceGeiraIcicle* icicle : icicles)
	{
		if (icicle != nullptr) { icicle->CancelIfAiming(); }
	}
}

void IceGeira::OnAttackEnd(void)
{
	// 周回中でない（竜巻のあと定位置から直接攻撃した）ときは、定位置を中心に周回を始める
	// → 竜巻が広がって止まる楕円と同じルートを回る
	if (!isPatrolling)
	{
		CreatePatrolRoute(TORNADO_POS);
		StartPatrol();
		return;
	}

	// 周回の続きへ（moveTarget は今向かっている角のまま）
	movePattern = IceGeiraMoveState::MOVE_PATTERN::Horizontal;
	ChangeState(STATE::Move);
}

void IceGeira::SpawnTornado(void)
{
	// HP25%（9ヒット）を過ぎたら5個、それまでは3個
	const int num = (hitCount >= TORNADO_INCREASE_HIT) ? TORNADO_NUM_LAST : TORNADO_NUM_FIRST;

	// 出現する中心（定位置の真下の足元）
	const Vector3 center(TORNADO_POS.x, TORNADO_BASE_Y, TORNADO_POS.z);

	// 毎回少しずらして、同じ場所に出ないようにする
	const float offset = Deg2Rad((float)GetRand(359));

	for (int i = 0; i < TORNADO_MAX; i++)
	{
		if (tornadoes[i] == nullptr) { continue; }

		// 使わない分は消しておく
		if (i >= num)
		{
			tornadoes[i]->ForceDeactivate();
			continue;
		}

		// 等間隔の角度で、周回ルートと同じ楕円の上まで広がる
		const float angle = offset + DX_TWO_PI_F * i / num;

		const Vector3 target = center + Vector3(
			std::sin(angle) * PATROL_HALF_X,
			0.0f,
			std::cos(angle) * PATROL_HALF_Z
		);

		tornadoes[i]->Spawn(center, target, TORNADO_APPEAR_FRAME, TORNADO_SPREAD_FRAME);
	}
}

Vector3 IceGeira::GetTornadoWarpPos(void) const
{
	// 正面（-Z）の反対側＝後ろに出て、前に進めばすぐ定位置
	return TORNADO_POS - TORNADO_FRONT * TORNADO_WARP_BACK;
}

void IceGeira::VanishTornadoes(void)
{
	for (IceGeiraTornado* tornado : tornadoes)
	{
		if (tornado != nullptr) { tornado->Vanish(TORNADO_SHRINK_FRAME); }
	}
}

void IceGeira::DebugSkipToPhase2(int hit)
{
	// 死亡中・ワープ中・Roar中は無視（途中で割り込むと流れが崩れるため）
	if (isDie) { return; }
	if (GetState() == (int)STATE::Warp || GetState() == (int)STATE::Roar || GetState() == (int)STATE::Die) { return; }

	// 指定ヒット数まで進めた状態にする
	hitCount = hit;
	brokenCount = WEAK_POINT_NUM;
	hp = maxHp - (maxHp / TOTAL_HIT) * hit;
	hitReact = false;

	// すでに竜巻が出ていたら消す
	VanishTornadoes();

	// 初めて第2フェーズに入るときだけ Roar を挟む
	isPhaseRoar = (phase == 1);
	phase = 2;

	// 周回・突き上げをやめて、定位置の後ろへワープ
	isPatrolling = false;
	isRising = false;
	isEmerging = false;
	currentPitch = 0.0f;
	targetPitch = 0.0f;

	warpPos = GetTornadoWarpPos();
	isTornadoWarp = true;
	warpPurpose = IceGeiraWarpState::WARP_PURPOSE::ToPatrol;

	ChangeState(STATE::Warp);
}

void IceGeira::OnMoveArrive(void)
{
	// 出てきている最中に、まっすぐ進む目的地に着いてしまった（保険）
	// ※ 普通は UpdateWarpCut で出きって先に周回が始まる
	if (isEmerging)
	{
		WarpDebugLog("!ARRIVE_BEFORE_EMERGE");

		isEmerging = false;
		exitHole->Close(HOLE_CLOSE_FRAME);
		StopWarpCut();
		StartPatrol();
		return;
	}

	// 出きる前に着いてしまったら、残りは出したことにする（上昇中は除く）
	if (warpCut == WARP_CUT::Exit && !isRising)
	{
		// 出きる前に着いた（＝尻尾が一瞬で出てくる。出現位置から目的地が近すぎる）
		WarpDebugLog("!ARRIVE_BEFORE_EXIT");

		exitHole->Close(HOLE_CLOSE_FRAME);
		StopWarpCut();
	}

	// 周回中：Stateは変えずに次の角へ
	if (isPatrolling)
	{
		SetNextPatrolTarget();

		// IndexPointを1つ進めたので、次にプレイヤーが範囲内なら攻撃できる
		isAttackReady = true;
		return;
	}

	// 普通は到着より先に上の入口に入りきって OnFullyEntered が呼ばれる。ここは保険
	if (isRising)
	{
		// 上の入口に入りきる前に上昇の目的地に着いた（RISE_OVERSHOOT が足りない）
		WarpDebugLog("!ARRIVE_RISE_FALLBACK");

		OnFullyEntered();
		return;
	}

	// 横のホールも同じく保険（奥に着いてしまったら入ったことにする）
	if (warpCut == WARP_CUT::Enter)
	{
		// 横のホールに入りきる前に奥の目的地に着いた（HOLE_PASS_DISTANCE が足りない）
		WarpDebugLog("!ARRIVE_ENTER_FALLBACK");

		OnFullyEntered();
		return;
	}
	// それ以外（登場・ホール）：予約しておいたStateへ
	ChangeState(nextStateAfterMove);
}

void IceGeira::OnRoarEnd(void)
{
	// 第2フェーズ移行の Roar：弱点を復活させて竜巻へ
	if (isPhaseRoar)
	{
		isPhaseRoar = false;

		for (WeakPoint* weakPoint : weakPoints)
		{
			if (weakPoint != nullptr) { weakPoint->Revive(); }
		}

		ChangeState(STATE::Tornado);
		return;
	}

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

		// 向きをこのフレームのうちにモデルへ反映する
		// （次のフレームまで待つと、1フレームだけ横向きの体が切り面の上にはみ出して見える）
		UpdateRotation();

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

	// 定位置の後ろに出てきた：正面を向いて定位置へ進む
	// 着いたら、移行直後なら Roar、それ以外は竜巻
	if (isTornadoWarp)
	{
		isTornadoWarp = false;
		isPatrolling = false;

		movePattern = IceGeiraMoveState::MOVE_PATTERN::Horizontal;
		moveTarget = TORNADO_POS;

		// 最初から正面を向いた状態で出てくる
		LookDir(TORNADO_FRONT);
		currentYaw = targetYaw;
		UpdateRotation();

		nextStateAfterMove = isPhaseRoar ? STATE::Roar : STATE::Tornado;

		ChangeState(STATE::Move);
		return;
	}

	// 周回へ戻る：すぐ周回を始めず、尻尾まで出きるまで出口の向きへまっすぐ進む
	// （ルートは上昇の到着で作ってあるので、出きったら UpdateWarpCut から StartPatrol する）
	isEmerging = true;
	isPatrolling = false;

	movePattern = IceGeiraMoveState::MOVE_PATTERN::Horizontal;
	moveTarget = trans.pos + exitDir * EMERGE_STRAIGHT_DISTANCE;

	// 保険で目的地に着いたときに予約の State へ行かないように（OnMoveArrive で isEmerging を先に見る）
	nextStateAfterMove = STATE::Move;

	// 出口の向きを向いた状態で出てくる（ぐるっと回るのが見えないように）
	LookDir(exitDir);
	currentYaw = targetYaw;
	UpdateRotation();

	ChangeState(STATE::Move);
}

void IceGeira::OnReactEnd(void)
{
	isRising = false;
	isEmerging = false;

	currentPitch = 0.0f;
	targetPitch = 0.0f;

	// 向き（Y軸回転だけ）から前方向を作る
	// ※ 上昇中に撃たれると体が縦のままなので、GetForward() だと上を向いてしまう
	const Vector3 forward(std::sin(currentYaw), 0.0f, std::cos(currentYaw));
	const Vector3 holeFace = forward * -1.0f;

	// ワープホールの位置を決める
	holePos = trans.pos + forward * HOLE_DISTANCE;

	// 下から出てくる途中で撃たれた場合、出口は閉じる
	if (exitHole->IsActive()) { exitHole->Close(HOLE_CLOSE_FRAME); }

	WarpDebugLog("REACT_END_HOLE");

	// 入口を開いて、ホールの手前側だけ残して切る
	enterHole->Open(holePos, holeFace, HOLE_OPEN_FRAME);
	StartWarpCut(WARP_CUT::Enter, holePos, holeFace);

	// パトロールをやめる
	isPatrolling = false;

	// 到着より先に入りきるように、ホールのずっと奥を目的地にする
	moveTarget = holePos + forward * HOLE_PASS_DISTANCE;
	movePattern = IceGeiraMoveState::MOVE_PATTERN::Horizontal;

	if (isPhaseRoar)
	{
		// 第2フェーズへの移行（6ヒット目）：ホールから直接、定位置の後ろへワープ
		warpPos = GetTornadoWarpPos();
		isTornadoWarp = true;
		warpPurpose = IceGeiraWarpState::WARP_PURPOSE::ToPatrol;
	}
	else
	{
		// 次のワープは突き上げ用
		warpPurpose = IceGeiraWarpState::WARP_PURPOSE::ToRise;
	}

	// 保険用（普通は OnFullyEntered から Warp に入る）
	nextStateAfterMove = STATE::Warp;

	ChangeState(STATE::Move);
}

#pragma region ワープのデバッグ

namespace
{
	// normal を向いた円を線で描く（ホールや切り面の確認用）
	void DebugDrawRing(const Vector3& center, const Vector3& normal, float radius, unsigned int color)
	{
		// normal に垂直な2本の軸を作る
		const Vector3 n = normal.Normalized();
		const Vector3 ref = (std::abs(n.y) < 0.99f) ? Vector3(0.0f, 1.0f, 0.0f) : Vector3(1.0f, 0.0f, 0.0f);
		const Vector3 u = n.Cross(ref).Normalized();
		const Vector3 v = n.Cross(u);

		constexpr int DIV = 32;
		for (int i = 0; i < DIV; i++)
		{
			const float a0 = DX_TWO_PI_F * i / DIV;
			const float a1 = DX_TWO_PI_F * (i + 1) / DIV;

			const Vector3 p0 = center + (u * std::cos(a0) + v * std::sin(a0)) * radius;
			const Vector3 p1 = center + (u * std::cos(a1) + v * std::sin(a1)) * radius;

			DrawLine3D(p0.ToVECTOR(), p1.ToVECTOR(), color);
		}
	}
}

const char* IceGeira::DebugStateName(int state)
{
	switch ((STATE)state)
	{
	case STATE::Idle:		return "Idle";
	case STATE::Move:		return "Move";
	case STATE::Warp:		return "Warp";
	case STATE::Roar:		return "Roar";
	case STATE::Attack:		return "Attack";
	case STATE::Tornado:	return "Tornado";
	case STATE::React:		return "React";
	case STATE::Die:		return "Die";
	default:				return "None";
	}
}

const char* IceGeira::DebugCutName(WARP_CUT cut)
{
	switch (cut)
	{
	case WARP_CUT::None:	return "None";
	case WARP_CUT::Exit:	return "Exit";
	case WARP_CUT::Enter:	return "Enter";
	case WARP_CUT::Entered:	return "Entered";
	}
	return "?";
}

const char* IceGeira::DebugPurposeName(IceGeiraWarpState::WARP_PURPOSE purpose)
{
	switch (purpose)
	{
	case IceGeiraWarpState::WARP_PURPOSE::ToRise:	return "ToRise";
	case IceGeiraWarpState::WARP_PURPOSE::ToPatrol:	return "ToPatrol";
	}
	return "?";
}

void IceGeira::WarpDebugLog(const char* event) const
{
	// Visual Studio の「出力」ウィンドウに出る（"!" で始まるものは保険の処理に入った＝要調整）
	char buf[512];
	sprintf_s(buf,
		"[IceGeira f=%6d] %-22s state=%-7s cut=%-7s purpose=%-8s vis=%d omen=%d rise=%d riseHole=%d tornadoWarp=%d patrol=%d"
		" pos=(%.0f,%.0f,%.0f) warp=(%.0f,%.0f,%.0f) target=(%.0f,%.0f,%.0f) riseY=%.0f\n",
		debugFrame, event,
		DebugStateName(GetState()), DebugCutName(warpCut), DebugPurposeName(warpPurpose),
		isVisible, isOmen, isRising, isRiseHole, isTornadoWarp, isPatrolling,
		trans.pos.x, trans.pos.y, trans.pos.z,
		warpPos.x, warpPos.y, warpPos.z,
		moveTarget.x, moveTarget.y, moveTarget.z,
		riseTargetY
	);
	OutputDebugStringA(buf);
}

void IceGeira::UpdateWarpDebug(void)
{
	debugFrame++;

	// F3を押した瞬間に表示を切り替える
	const bool keyF3 = CheckHitKey(KEY_INPUT_F3) != 0;
	if (keyF3 && !prevDebugKeyF3) { isWarpDebug = !isWarpDebug; }
	prevDebugKeyF3 = keyF3;

	// 何かが変わった瞬間だけログを出す（流れを時系列で追えるように）
	const int nowState = GetState();
	const int nowCut = (int)warpCut;

	if (nowState != dbgPrevState)	{ WarpDebugLog("STATE"); }
	if (nowCut != dbgPrevCut)		{ WarpDebugLog("CUT"); }
	if (isVisible != dbgPrevVisible){ WarpDebugLog(isVisible ? "APPEAR" : "VANISH"); }
	if (isOmen != dbgPrevOmen)		{ WarpDebugLog(isOmen ? "OMEN_START" : "OMEN_END"); }
	if (isRising != dbgPrevRising)	{ WarpDebugLog(isRising ? "RISE_START" : "RISE_END"); }

	dbgPrevState = nowState;
	dbgPrevCut = nowCut;
	dbgPrevVisible = isVisible;
	dbgPrevOmen = isOmen;
	dbgPrevRising = isRising;
}

void IceGeira::DrawWarpDebug(void)
{
	if (!isWarpDebug) { return; }

	const unsigned int WHITE	= GetColor(255, 255, 255);
	const unsigned int PURPLE	= GetColor(200, 0, 255);
	const unsigned int CYAN		= GetColor(0, 220, 255);
	const unsigned int ORANGE	= GetColor(255, 150, 0);
	const unsigned int YELLOW	= GetColor(255, 255, 0);
	const unsigned int RED		= GetColor(255, 40, 40);
	const unsigned int GREEN	= GetColor(40, 255, 40);

	// 体の中に埋まっても見えるように、Zバッファを使わずに描く
	SetUseZBuffer3D(FALSE);
	SetWriteZBuffer3D(FALSE);

	// ----- 今の目的地（白） -----
	DrawLine3D(trans.pos.ToVECTOR(), moveTarget.ToVECTOR(), WHITE);
	DrawSphere3D(moveTarget.ToVECTOR(), 150.0f, 8, WHITE, WHITE, FALSE);
	// 到着とみなす範囲
	DebugDrawRing(moveTarget, Vector3(0.0f, 1.0f, 0.0f), ARRIVE_RANGE, WHITE);

	// ----- ワープの出現位置（紫） -----
	DrawSphere3D(warpPos.ToVECTOR(), 250.0f, 8, PURPLE, PURPLE, FALSE);

	// ----- 出口ホール（水色）：輪と、出てくる向き -----
	if (exitHole->IsActive())
	{
		DebugDrawRing(exitHolePos, exitDir, HOLE_RADIUS, CYAN);
		DrawLine3D(exitHolePos.ToVECTOR(), (exitHolePos + exitDir * HOLE_RADIUS).ToVECTOR(), CYAN);
	}

	// ----- 入口ホール（オレンジ：被弾の横ホール／黄色：上昇の上ホール） -----
	if (enterHole->IsActive())
	{
		const bool isRiseEnter = isRiseHole;
		const Vector3 enterPos = isRiseEnter ? riseHolePos : holePos;
		const unsigned int color = isRiseEnter ? YELLOW : ORANGE;

		DebugDrawRing(enterPos, cutDir, HOLE_RADIUS, color);
	}

	// ----- 上昇の目標の高さ（黄色の輪） -----
	if (warpPurpose == IceGeiraWarpState::WARP_PURPOSE::ToRise && (isOmen || isRising))
	{
		const Vector3 top(warpPos.x, riseTargetY, warpPos.z);
		DebugDrawRing(top, Vector3(0.0f, 1.0f, 0.0f), 600.0f, YELLOW);
		DrawLine3D(warpPos.ToVECTOR(), top.ToVECTOR(), YELLOW);
	}

	// ----- 切り面（赤い輪）と、残す側の向き（緑の線） -----
	const bool isCutting = (warpCut != WARP_CUT::None);
	if (isCutting)
	{
		DebugDrawRing(cutPos, cutDir, HOLE_RADIUS * 1.1f, RED);
		DrawLine3D(cutPos.ToVECTOR(), (cutPos + cutDir * 1000.0f).ToVECTOR(), GREEN);
	}

	// ----- 背骨のボーン：切り面の残す側は緑、ホールの向こう側は赤（切っていないときは白） -----
	for (int i = 0; i < BODY_BONE_NUM; i++)
	{
		if (bodyFrames[i] < 0) { continue; }

		const Vector3 bone = MV1GetFramePosition(trans.model, bodyFrames[i]);

		unsigned int color = WHITE;
		if (isCutting) { color = ((bone - cutPos).Dot(cutDir) >= 0.0f) ? GREEN : RED; }

		// 頭（0番）だけ大きく
		DrawSphere3D(bone.ToVECTOR(), (i == 0) ? 120.0f : 60.0f, 6, color, color, TRUE);

		if (i + 1 < BODY_BONE_NUM && bodyFrames[i + 1] >= 0)
		{
			const Vector3 next = MV1GetFramePosition(trans.model, bodyFrames[i + 1]);
			DrawLine3D(bone.ToVECTOR(), next.ToVECTOR(), color);
		}
	}

	// ※ このゲームの3D描画がZバッファを使う設定の前提で戻している
	SetUseZBuffer3D(TRUE);
	SetWriteZBuffer3D(TRUE);

	// ----- 画面左上の文字 -----
	int y = 100;
	const int LINE = 18;

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, 160);
	DrawBox(10, y - 5, 620, y + LINE * 10, GetColor(0, 0, 0), TRUE);
	SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

	DrawFormatString(20, y, YELLOW, "[Warp Debug]  F3:ON/OFF  frame:%d", debugFrame); y += LINE;

	DrawFormatString(20, y, WHITE, "state:%s  cut:%s  purpose:%s",
		DebugStateName(GetState()), DebugCutName(warpCut), DebugPurposeName(warpPurpose)); y += LINE;

	DrawFormatString(20, y, WHITE, "visible:%d omen:%d rising:%d riseHole:%d tornadoWarp:%d patrol:%d emerging:%d",
		isVisible, isOmen, isRising, isRiseHole, isTornadoWarp, isPatrolling, isEmerging); y += LINE;

	DrawFormatString(20, y, WHITE, "pos    (%.0f, %.0f, %.0f)", trans.pos.x, trans.pos.y, trans.pos.z); y += LINE;

	const float dx = moveTarget.x - trans.pos.x;
	const float dz = moveTarget.z - trans.pos.z;
	DrawFormatString(20, y, WHITE, "target (%.0f, %.0f, %.0f)  distXZ:%.0f  distY:%.0f  arrive:%.0f",
		moveTarget.x, moveTarget.y, moveTarget.z,
		std::sqrt(dx * dx + dz * dz), moveTarget.y - trans.pos.y, ARRIVE_RANGE); y += LINE;

	DrawFormatString(20, y, PURPLE, "warpPos(%.0f, %.0f, %.0f)  riseTargetY:%.0f",
		warpPos.x, warpPos.y, warpPos.z, riseTargetY); y += LINE;

	DrawFormatString(20, y, WHITE, "enterHole:%d  exitHole:%d",
		enterHole->IsActive(), exitHole->IsActive()); y += LINE;

	if (isCutting)
	{
		float minD = 0.0f;
		float maxD = 0.0f;
		GetBoneDistRange(minD, maxD);

		// Exit：minD が enterMargin を超えたら出きり ／ Enter：maxD が -vanishMargin を下回ったら入りきり
		DrawFormatString(20, y, RED, "boneDist min:%.0f max:%.0f  (exit>%.0f / enter<%.0f)",
			minD, maxD, HOLE_ENTER_MARGIN, -HOLE_VANISH_MARGIN); y += LINE;

		DrawFormatString(20, y, RED, "enterTimer:%.0f / %.0f", enterTimer, ENTER_TIMEOUT_FRAME); y += LINE;
	}
}

#pragma endregion
