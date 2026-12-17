#pragma once
#include <functional>

#include "../Common/CharacterBase/CharacterBase.h"

#include "../Stage/Wind/WindInfo.h"
#include "GroundInfo.h"

class EnemyManager;

class WindZone;

class Paraseil;
class King_Sword;
class Arrow;

class Player : public CharacterBase
{
public:
	Player();
	~Player()override = default;

	// 読み込み
	void Load(void)override;

	// 当たり判定の通知
	void OnCollision(COLLIDER_TAG ownTag, const ColliderBase& other, const CollisionResult& result)override;

	// エネミー座標渡し
	void SetEnemyManager(EnemyManager* manager) { enemyManager = manager; }

	void SetGroundRay(std::function<GroundInfo(const Vector3&, float)> func) { groundRay = func; }

	// スタミナを渡す
	float GetStamina(void) const { return stamina; }
	float GetStaminaMax(void) const {return staminaMax;}

	float GetReservedStamina(void) const { return reservedStamina; }

	// 息切れ中か
	bool IsTired(void) const { return isTired; }

#pragma region UI用の取得関数

	// HPの最大値
	static constexpr int HP_MAX = 200;

	// 現在のHP
	int GetHp(void) const { return hp; }

	// HPの最大値
	int GetHpMax(void) const { return HP_MAX; }

	// パラセールを開いて滑空しているか（空中の操作UIを出す判定に使う）
	bool IsGliding(void) const { return GetState() == static_cast<int>(STATE::ParaseilMove) && isOpenParaseil; }

	// 地上で待機・移動しているか（スカイライズの操作UIを出す判定に使う）
	bool IsGroundFree(void) const
	{
		const int s = GetState();
		return isGroundForUi && (s == static_cast<int>(STATE::Idle) || s == static_cast<int>(STATE::Move));
	}

	// スカイライズが使えるか
	bool IsSkyRiseReady(void) const { return isOnSkill; }

	// スカイライズのゲージの溜まり具合（0.0～1.0）
	float GetSkyRiseChargeRate(void) const
	{
		const float rate = skillGage / 100.0f;
		return (rate < 0.0f) ? 0.0f : (rate > 1.0f) ? 1.0f : rate;
	}

	// ストームのクールタイムの残り（1.0 = 使った直後、0.0 = 使える）
	float GetStormCoolRate(void) const { return stormCoolTimer / STORM_COOL_TIME; }

#pragma endregion

	/// 上昇気流の問い合わせ関数をセットする
	/// </summary>
	/// <param name="query">座標を渡すと、その場所で受ける風の情報を返す関数</param>
	void SetWindQuery(std::function<WindInfo(const Vector3&)> query) { windQuery = query; }

	// 今フレーム受けている風の情報
	const WindInfo& GetCurrentWind(void) const { return currentWind; }

	// スカイライズで出す上昇気流（GameSceneで風の問い合わせに登録する用）
	WindZone* GetSkyRiseWind(void) const { return skyRiseWind; }

	// 横向きの気流
	WindZone* GetStormWind(void) const { return stormWind; }


private:
	
	// モーション定義
	enum class MOTION { Ground, Paraseil };

	// 状態定義
	enum class STATE
	{
		None = -1,

		Idle,
		Move,
		ParaseilMove,
		Jump,
		
		SkyRise,

		AttackSlash,
		AttackRollingSlash,

		Bow,

		BackFlip,

		React,
		Flying,

		Die,
		Max
	};
	
	// スロー状態定義
	enum class JUST_PHASE
	{
		None,

		EnemySlow,

		AllSlow,

		Rush,
	};

#pragma region アニメーション関係定義

	// アニメーションタイプ定義
	enum class ANIME_TYPE
	{
		None = -1,

		Idle,
		Tired,

		Walk,
		Run,
		FastRun,

		Jump,
		Jumping,
		JumpEnd,

		Slash_Down,
		Slash_Up,
		Slash_End,
		Charge,
		RollingSlash,

		BowStart,
		BowAiming,
		BowEnd,

		React,
		Flying,
		GetUp,
		Death,

		Crouch,
		Hover,

		Float,

		BackFlip,

		Hang,

		Max
	};

	// アニメーション再生速度テーブル
	float ANIME_SPEED_TABLE[(int)ANIME_TYPE::Max] =
	{
		0.65f,	// Idle
		0.65f,	// Tired

		0.65f,	// Walk
		0.65f,	// Run
		0.65f,	// FastRun

		2.0f,	// Jump
		0.65f,	// Jumping
		0.75f,	// JumpEnd

		0.65f,	// Slash_Down
		0.65f,	// Slash_Up
		0.65f,	// Slash_End
		0.65f,	// Charge
		0.65f,	// RollingSlash

		0.65f,	// BowStart
		0.65f,	// BowAiming
		0.65f,	// BowEnd

		0.65f,	// React
		0.65f,	// Flying
		0.85f,	// GetUp
		0.65f,	// Death

		0.65f,	// Crouch
		0.65f,	// Hover

		0.65f,	// Float

		0.8f,	// BackFlip

		0.65f,	// Hang
	};

	// アニメーションループ再生フラグテーブル
	const bool ANIME_LOOP_TABLE[(int)ANIME_TYPE::Max] =
	{
		true,	// Idle
		true,	// Tired

		true,	// Walk
		true,	// Run
		true,	// FastRun

		false,	// Jump
		true,	// Jumping
		false,	// JumpEnd

		false,	// Slash_Down
		false,	// Slash_Up
		false,	// Slash_End
		false,	// Charge
		false,	// RollingSlash

		false,	// BowStart
		true,	// BowAiming（構え中はループ）
		false,	// BowEnd

		false,	// React
		false,	// Flying
		false,	// GetUp
		false,	// Death（最後のポーズで止める）

		false,	// Crouch（しゃがみ待機ならループ。しゃがむ動作だけなら false）
		true,	// Hover（滞空中ずっと再生するならループ）

		true,	// Float

		false,	// BackFlip

		true,	// Hang
	};

#pragma endregion


#pragma region 真下までのレイ情報などの変数や定数

	// カプセル最下点までのオフセット（60 + 半径30）
	static constexpr float FOOT_OFFSET = 90.0f;
	static constexpr float GROUND_RAY_LENGTH = 5000.0f;

	std::function<GroundInfo(const Vector3&, float)> groundRay;
	GroundInfo groundInfo;

	// 足元から地面までの高さ
	float footHeight = 99999.0f;

#pragma endregion

#pragma region 武器・パラセールなどのクラス

	// キングソード
	King_Sword* king_Sword;

	// パラセール
	Paraseil* paraseil;

#pragma endregion

#pragma region 弓矢

	// 弓を持つ手のフレーム番号（21は剣の手。MV1SearchFrameで要確認）
	int BOW_HAND_FRAME = 0;

	// 同時に飛べる矢の本数
	static constexpr int ARROW_MAX = 5;

	// 矢のプール
	Arrow* arrows[ARROW_MAX] = {};

	// チャージフレーム数
	float bowCharge = 0;

	// チャージ率
	float chargeRatio = 0.0f;

	// 全部飛んでいたときに次に使い回す矢の番号
	int oldestArrow = 0;

	// 矢を発射する（PlayerBowState から呼ばれる）
	void SpawnArrow(const Vector3& pos, const Vector3& dir, float power, float straightDist);

	// 照準レイと敵の判定（当たったらtrue、hitPosに当たった座標）
	bool AimRaycast(const Vector3& start, const Vector3& end, Vector3& hitPos) const;

	// 照準判定用：敵を球とみなしたときの半径と、足元からの高さ
	const float AIM_ENEMY_RADIUS = 5000.0f;
	const float AIM_ENEMY_HEIGHT = 5000.0f;
	// 照準判定する敵を探す範囲
	const float AIM_ENEMY_SEARCH = 5000.0f;

	// レイがボスの中心からこの距離以内を通ったら「ボスを狙っている」とみなす
	const float AIM_ENEMY_ASSIST = 400.0f;
	// これより近い点は狙わない（カメラと手の間の点を狙うと変な方向に飛ぶため）
	const float AIM_MIN_DIST = 300.0f;

	// レティクル
	void DrawReticle(float chargeRatio);

#pragma endregion

#pragma region スタミナ

	// スタミナ最大値
	static constexpr float STAMINA_MAX = 300.0f;

	// 消費後、回復が始まるまでのフレーム
	static constexpr int STAMINA_REGEN_DELAY = 30;

	// スタミナ
	float staminaMax = STAMINA_MAX;

	float stamina = staminaMax;

	// どれだけ使ったか渡すスタミナ量
	float reservedStamina;

	// 回復待ちフレーム
	int staminaRegenDelay = 0;

	// スタミナ消費
	bool UseStamina(float cost);

	// スタミナの回復を止める
	void StopStaminaRegen(void) { staminaRegenDelay = STAMINA_REGEN_DELAY; }

	// スタミナ回復（SubUpdateで呼ぶ）
	void UpdateStamina(void);

	// 渡すスタミナ
	bool ReservedStamina(float cost);

	void ClearReservedStamina(void) { reservedStamina = 0.0f; }

#pragma endregion

#pragma region ジャスト回避・ラッシュ攻撃系定義

	// backflipのおり始めのフレーム
	const float FALL_START = 0.4;
	// プレイヤー加速倍率
	const float PLAYER_ACCEL = 1.7f;
	// プレイヤースロー倍率
	const float PLAYER_SLOW = 0.1f;
	// 地面についたフレーム
	const float LAND_RATIO = 0.65f;

	// 敵のスロー倍率
	const float ENEMY_SLOW_SCALE = 0.05f;
	const int HOLD_LONG = 9999;

	// バク転の無敵が切れる再生割合
	const float BACKFLIP_INVINCIBLE_END = 0.85f;
	// ジャスト回避終了直後の猶予フレーム
	const int JUST_END_GRACE_FRAME = 30;

#pragma endregion

	// 初期化処理
	void SubInit(void)override {

		// 待機状態に遷移
		ChangeState(STATE::Idle);
	}

	void SubUpdate(void)override;

	// スキンメッシュ用の頂点シェーダー（骨8本影響）を使う
	SHADER_VERTEX_TYPE ShaderVertexType(void)const override { return SHADER_VERTEX_TYPE::Frame8; }

	void SubDraw(void)override;

	bool isOpenParaseil;

	bool isTired;

	bool isGroundForUi = false;

	// 状態
	STATE state;

	// ゲームオーバー画面を呼んだか（2回呼ばないため）
	bool isGameOverRequested;

#pragma region ダメージ関係変数・関数

	// ダメージを受けたか判定
	bool hitReact;

	// 死亡したか
	bool isDie;

	// 吹っ飛ぶほどの衝撃を受けたか
	bool isImpact;

	// 自身が吹っ飛び終わったか
	bool isFlyEnd;

	// 無敵検知
	bool isNoDamage;

	// ダメージ
	void Damage(int damage);

	// 死亡した際
	void OnDeath(void)override;

	// 被ダメージを受け付けない状態か
	bool IsInvincible(void) const;

#pragma endregion

#pragma region ロックオン

	// ターゲット座標
	const Vector3* lockOnTarget = nullptr;

	// エネミーマネージャ
	EnemyManager* enemyManager = nullptr;

#pragma endregion

#pragma region ジャスト回避・ラッシュ攻撃判定用変数・関数

	// ジャスト回避判定
	bool isJustDodge;

	// ジャスト回避の更新
	void UpdateJustDodge(void);

	// ジャスト回避の更新遷移
	JUST_PHASE justPhase;

	// ジャスト回避スタート処理
	void StartJustDodgeSlow(void);

	// ジャスト回避終わり処理
	void EndJustDodgeSlow(void);

	// ラッシュ攻撃を始めるか
	bool isRush;

#pragma endregion

	// 上昇気流の問い合わせ関数（GameSceneから受け取る）
	std::function<WindInfo(const Vector3&)> windQuery;

	// 今フレーム受けている風の情報（SubUpdateの頭で毎フレーム更新）
	WindInfo currentWind;

	// 風の情報を更新する
	void UpdateWind(void);

#pragma region スカイライズスキル系変数・関数
	
	// 気流の長さ（上昇の最大高さ2000より長くして、パラセールを開いたあとも少し押し上げる）
	static constexpr float SKYRISE_WIND_LENGTH = 3000.0f;
	// 気流が出ている時間（フレーム）
	static constexpr float SKYRISE_WIND_TIME = 240.0f;
	// 気流の太さ（半径）
	static constexpr float SKYRISE_WIND_RADIUS = 500.0f;
	// 足元での風の強さ（1フレームあたりに足す速度）
	static constexpr float SKYRISE_WIND_POWER = 1.5f;
	// 上昇速度の上限（スカイライズの上昇速度と同じにして、切り替えでガクッとしないように）
	static constexpr float SKYRISE_WIND_MAX_SPEED = 20.0f;
	// 足元のどれだけ下から出すか
	static constexpr float SKYRISE_WIND_BELOW = 50.0f;

	// スカイライズで出す上昇気流（子アクターとして持つ）
	WindZone* skyRiseWind = nullptr;

	// 足元に上昇気流を出す（SkyRiseState から呼ばれる）
	void SpawnSkyRiseWind(void);

	// スキルが発動できるか
	bool isOnSkill;

	// スキルゲージ
	float skillGage;

	// パラセール描画判定
	bool isParaseilDraw;

	// 重力付与判定
	bool isGravity;
	
	// ジャンプボタンがホールドされているか検知
	bool isCrouchHold;

	// スキル回復
	void SkillRecovery(void);

#pragma endregion

#pragma region 横向きの風スキル

	// 気流の長さ（足元から先端まで）
	static constexpr float STORM_WIND_LENGTH = 3000.0f;
	// 気流が出ている時間
	static constexpr float STORM_WIND_TIME = 120.0f;
	// 気流の太さ（半径）
	static constexpr float STORM_WIND_RADIUS = 400.0f;
	// 足元での風の強さ（1フレームあたりに足す速度）
	static constexpr float STORM_WIND_POWER = 4.0f;
	// 風向きの速度の上限
	static constexpr float STORM_WIND_MAX_SPEED = 20.0f;
	// プレイヤーのどれだけ後ろから気流を出すか
	static constexpr float STORM_WIND_BACK = 100.0f;
	// クールタイム
	static constexpr float STORM_COOL_TIME = 180.0f;

	// ストームの技で出す気流（子アクターとして持つ）
	WindZone* stormWind = nullptr;

	// クールタイムの残り（0なら使える）
	float stormCoolTimer = 0.0f;

	// ストームの技を使う
	void UseStormWind(const Vector3& inputDir);

#pragma endregion

};