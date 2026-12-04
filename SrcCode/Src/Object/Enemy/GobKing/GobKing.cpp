#include "GobKing.h"

#include "../../../Application/Application.h"

#include "../../../Utility/Utility.h"

#include "../../../Manager/TimeScale/TimeScale.h"

#include "../../Common/CharacterBase/CharacterBase.h"

#include "../../Common/Collider/CapsuleCollider.h"

#include "../../Common/PhysicsBody/PhysicsBody.h"
#include "../../Common/MotionController/GroundMotionController.h"

#include "../../Common/Shader/DefaultShader.h"
#include "../../Common/Shader/RimLightShader.h"
#include "../../Common/Shader/WaterShader.h"

#include "../../../Scene/SceneManager.h"

#include "../GobKing/Weapon/CollOperator/GobSwingCollOperator.h"
#include "../GobKing/Weapon/CollOperator/GobThrowCollOperator.h"

#include "State/GobKingIdleState.h"
#include "State/GobKingMoveState.h"
#include "State/GobKingRoarState.h"
#include "State/GobKingSwingState.h"
#include "State/GobKingThrowState.h"
#include "State/GobKingReactState.h"
#include "State/GobKingDieState.h"

void GobKing::Load(void)
{

#pragma region オブジェクト設定

	// 動的オブジェクトとしての処理を有効にする
	SetColliderMobility(COLLIDER_MOBILITY::Movable);

	// 物理挙動の有効化
	EnablePhysics();

	// 重力を有効にする
	GetPhysicsBody()->SetGravityEnabled(true);

	// キャラクター用の物理挙動に設定する
	GetPhysicsBody()->SetMode(PhysicsBody::MotionMode::Character);

	// 当たり判定による押し出しを有効にする
	SetContactResponseEnabled(true);

	// 物理衝突時の重さを設定
	GetPhysicsBody()->SetMass(100.0f);

	// 着地時に跳ね返らないようにする
	GetPhysicsBody()->SetRestitution(0.5f);

	// 移動・ジャンプ・攻撃などで共有する移動制御を生成
	GroundMotionController* groundMotionController = new GroundMotionController();

	AddMotionController((int)MOTION::Ground, groundMotionController);

	// モデル制御情報を設定
	groundMotionController->SetTransform(&trans);
	// 接地判定の参照先を設定
	groundMotionController->SetGroundedSource(&isGround);
	// 接地時の加速度を設定
	groundMotionController->SetGroundAcceleration(3.0f);
	// 空中時の加速度を設定
	groundMotionController->SetAirAcceleration(3.0f);

#pragma endregion


#pragma region モデル設定

	// モデルの読み込み
	trans.LoadModel("Enemy/GobKing");

	// モデルのスケール設定
	trans.scale = 5;

	// モデルの中心点のズレの補正
	trans.centerDiff = Vector3(0.0f, -90.0f, 0.0f) * trans.scale;

	// モデルの角度のズレの補正
	trans.SetLocalRotation(Quaternion::FromRotationY(Deg2Rad(180.0f)));

	// 初期座標
	trans.pos = Vector3(VGet(0.0f, 0.0f, -1000.0f));

	//// シェーダー登録
	//CreateShader(new DefaultShader());

#pragma endregion


#pragma region アニメーション読み込み

	// アニメーションコントローラーの生成
	CreateAnimationController();

	// アニメーションの読み込み
	AddInFbxAnimation((int)ANIME_TYPE::Max, ANIME_SPEED_TABLE, ANIME_LOOP_TABLE);

#pragma endregion


#pragma region コライダーの生成

	AddCollider(
		new CapsuleCollider(
			COLLIDER_TAG::Enemy,
			Vector3::Yonly(-30.0f) * trans.scale,
			Vector3::Yonly(-60.0f) * trans.scale,
			30.0f * trans.scale.MaxElementF()
		)
	);

#pragma endregion


#pragma region 下位アクターの生成

	// 攻撃当たり判定管理クラス
	GobSwingCollOperator* swingCollOperator =
		new GobSwingCollOperator(100.0f, Vector3(0, -400, 300), trans);

	AddChildActor(swingCollOperator);

	// 岩投擲当たり判定管理クラス
	GobThrowCollOperator* throwCollOperator =
		new GobThrowCollOperator(100.0f, Vector3(0, -400, 300), trans);

	AddChildActor(throwCollOperator);

#pragma endregion


#pragma region 状態設定

	// 待機状態
	AddState(
		STATE::Idle,
		new GobKingIdleState(
			SEARCH_RANGE, ATTACK_RANGE,
			trans.pos,
			playerPos,
			[&]() { AnimePlay(ANIME_TYPE::Idle); }
		)
	);

	// おたけび状態
	AddState(
		STATE::Roar,
		new GobKingRoarState(
			HEAR_RANGE,
			trans.pos,
			playerPos,
			[&]() { AnimePlay(ANIME_TYPE::Roar); },
			std::bind(&GobKing::IsAnimeEnd, this),
			[&]() { 

				//再生したアニメが終了したら遷移
				if (IsAnimeEnd())
				{
					ChangeState(STATE::Idle);
				}
			},
			[&]() { 
				//再生したアニメが終了したら遷移
				if (IsAnimeEnd())
				{
					ChangeState(STATE::Move);
				}

			}
		)
	);

	// 移動状態
	AddState(
		STATE::Move,
		new GobKingMoveState(
			5.0f,SEARCH_RANGE,ATTACK_RANGE,
			*groundMotionController,
			trans.pos,
			playerPos,
			[&]() { AnimePlay(ANIME_TYPE::Walk); }
		)
	);

	// 攻撃状態
	AddState(
		STATE::Attack_Swing,
		new GobKingSwingState(
			0.5f,
			0.6f,
			ATTACK_RANGE,
			swingCollOperator,
			trans.pos,
			playerPos,
			[&]() {AnimePlay(ANIME_TYPE::Swing); },
			[&]() {AnimePlay(ANIME_TYPE::Taunt); },
			[&]() {return GetAnimeRatio(); },
			std::bind(&GobKing::IsAnimeEnd, this),
			[&]() {ChangeState(STATE::Idle); }
		)
	);

	// 岩投擲状態
	AddState(
		STATE::Throw_Rock,
		new GobKingThrowState(
			0.5f,
			0.6f,
			ATTACK_RANGE,
			throwCollOperator,
			trans.pos,
			playerPos,
			[&]() {AnimePlay(ANIME_TYPE::Throw); },
			[&]() {AnimePlay(ANIME_TYPE::Taunt); },
			[&]() {return GetAnimeRatio(); },
			std::bind(&GobKing::IsAnimeEnd, this),
			[&]() {ChangeState(STATE::Idle); }
		)
	);

	// リアクション状態
	AddState(
		STATE::React,
		new GobKingReactState(
			hitReact,
			isDie,
			[&]() {AnimePlay(ANIME_TYPE::HitReact); },
			std::bind(&GobKing::IsAnimeEnd, this),
			[&]() {ChangeState(STATE::Flying); },
			[&]() {ChangeState(STATE::Idle); }
		)
	);

	// 死亡(吹っ飛び)状態
	AddState(
		STATE::Flying,
		new GobKingDieState(
			isDie,
			isFlyEnd,
			[&]() { return trans.rotation.Rotate(Vector3(0.0f, 0.0f, 1.0f)); },   // 前方向
			[&](const Vector3& v) {GetPhysicsBody()->AddVelocity(v); },
			[&]() {AnimePlay(ANIME_TYPE::Flying); },
			std::bind(&GobKing::IsAnimeEnd, this)
		)
	);

	// 「待機状態」->「移動状態」の自動遷移登録
	RegisterStateTransition(STATE::Idle, STATE::Move);
	// 「移動状態」->「待機状態」の自動遷移登録
	RegisterStateTransition(STATE::Move, STATE::Idle);

	// 「待機状態」->「おたけび状態」の自動遷移登録
	RegisterStateTransition(STATE::Idle, STATE::Roar);

	// 「待機状態」->「攻撃状態」の自動遷移登録
	RegisterStateTransition(STATE::Idle, STATE::Attack_Swing);
	// 「移動状態」->「攻撃状態」の自動遷移登録
	RegisterStateTransition(STATE::Move, STATE::Attack_Swing);

	// 「待機状態」->「岩投擲攻撃状態」の自動遷移登録
	RegisterStateTransition(STATE::Idle, STATE::Throw_Rock);
	// 「移動状態」->「岩投擲攻撃状態」の自動遷移登録
	RegisterStateTransition(STATE::Move, STATE::Throw_Rock);

	// 「待機状態」->「ヒットリアクション状態」の自動遷移登録
	RegisterStateTransition(STATE::Idle, STATE::React);
	// 「移動状態」->「ヒットリアクション状態」の自動遷移登録
	RegisterStateTransition(STATE::Move, STATE::React);
	// 「おたけび状態」->「ヒットリアクション状態」の自動遷移登録
	RegisterStateTransition(STATE::Roar, STATE::React);
	// 「攻撃状態」->「ヒットリアクション状態」の自動遷移登録
	RegisterStateTransition(STATE::Attack_Swing, STATE::React);
	// 「岩投擲攻撃状態」->「ヒットリアクション状態」の自動遷移登録
	RegisterStateTransition(STATE::Throw_Rock, STATE::React);

	// 「待機状態」->「死亡状態」の自動遷移登録
	RegisterStateTransition(STATE::Idle, STATE::Flying);
	// 「移動状態」->「死亡状態」の自動遷移登録
	RegisterStateTransition(STATE::Move, STATE::Flying);
	// 「おたけび状態」->「死亡状態」の自動遷移登録
	RegisterStateTransition(STATE::Roar, STATE::Flying);
	// 「攻撃状態」->「死亡状態」の自動遷移登録
	RegisterStateTransition(STATE::Attack_Swing, STATE::Flying);
	// 「岩投擲攻撃状態」->「死亡状態」の自動遷移登録
	RegisterStateTransition(STATE::Throw_Rock, STATE::Flying);

#pragma endregion
}

void GobKing::OnCollision(COLLIDER_TAG ownTag, const ColliderBase& other, const CollisionResult& result)
{
	if (ownTag != COLLIDER_TAG::Enemy) { return; }

	// 無敵中は無視
	if (invincibleFrame > 0) { return; }

	// プレイヤーの切り付け攻撃
	if (other.GetTag() == COLLIDER_TAG::PlayerAttackSlash) { 
		Damage(20);
		
		// ヒットストップ
		TimeScale::GetIns().HitStop(3);

		// 死亡していたら不要
		if (!IsDead()) { hitReact = true; }
	}

	// プレイヤーの溜め攻撃
	if (other.GetTag() == COLLIDER_TAG::PlayerRollingSlash) {
		Damage(50);

		// 死亡していたら不要
		if (!IsDead()) { hitReact = true; }
	}

	// プレイヤーのラッシュ攻撃
	if (other.GetTag() == COLLIDER_TAG::PlayerRushSlash) {
		RushDamage(20);

		// 死亡していたら不要
		if (!IsDead()) { hitReact = true; }
	}

	// プレイヤーの弓攻撃
	if (other.GetTag() == COLLIDER_TAG::PlayerBow) {
		Damage(10);
	}

}

void GobKing::SubUpdate(void)
{
	// 無敵猶予フレーム処理
	if (invincibleFrame > 0 && GetTimeScale() > 0.0f) { invincibleFrame--; }

	// 死亡判定
	if (IsDead()) { OnDeath(); isDie = true; }

	if(CheckHitKey(KEY_INPUT_0)) {
		Damage(200);
	}
}

void GobKing::SubDraw(void)
{
	//DrawFormatString(500, 0, 0xffffff, "GobHP %d", hp);
}

#pragma region ダメージ関数

void GobKing::Damage(int damage) {
	// 死亡後・無敵中は受け付けない
	if (IsDead() || invincibleFrame > 0) { return; }

	hp = (std::max)(0, hp - damage);

	invincibleFrame = INVINCIBLE_FRAME_MAX;

}

void GobKing::RushDamage(int damage)
{
	// 死亡後は受け付けない
	if (IsDead()) { return; }

	hp = (std::max)(0, hp - damage);
}

#pragma endregion

void GobKing::OnDeath(void)
{
	if (isFlyEnd) {
		SceneManager::GetIns().ChangeSceneFade(SCENE_ID::GameClear);
	}
}
