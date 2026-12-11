#pragma once
#include "../../Common/CharacterBase/CharacterBase.h"

#include "../../../Utility/Utility.h"

#include <array>

#include <vector>

#include "State/IceGeiraMoveState.h"
#include "State/IceGeiraWarpState.h"

#include "WeakPoint/WeakPoint.h"

class IceGeiraIcicle;
class IceGeiraTornado;

class WarpHole;

class WarpDissolveShader;

class CapsuleCollider;

class IceGeira : public CharacterBase
{
public:

	IceGeira(
		const Vector3& pos,
		const int initHp
	) :
		CharacterBase(),
		playerPos(nullptr),
		hitReact(false),
		isDie(false),
		isFlyEnd(false),
		phase(1),
		maxHp(initHp),
		isPhaseChange(false),
		moveTarget(Vector3()),
		nextStateAfterMove(STATE::Idle),
		prevState(STATE::Idle),
		isVisible(true)
	{
		invincibleFrame = INVINCIBLE_FRAME_MAX;
		hp = initHp;
	}

	~IceGeira()override = default;

	// 読み込み
	void Load(void)override;

	// 当たり判定の通知
	void OnCollision(COLLIDER_TAG ownTag, const ColliderBase& other, const CollisionResult& result)override;

	//座標渡し
	void SetPlayerPos(const Vector3* pos) { playerPos = pos; }

	// 現在のHP（UI用）
	int GetHp(void) const { return hp; }

	// 最大HP（UI用）
	int GetMaxHp(void) const { return maxHp; }

private:

#pragma region 定数

	// ===== ボスの大きさ =====
	// モデルのスケール（大きさを変えるときはここだけ変える）
	static constexpr float BOSS_SCALE = 7.0f;
	// 下の「体の大きさに合わせる定数」を調整したときのスケール（ここは変えない）
	static constexpr float TUNED_SCALE = 7.0f;
	// 大きさの倍率（体の大きさに関係する距離にだけ掛ける）
	// ※ プレイヤーの飛ぶ高さやステージの広さに関係するもの（周回の広さ・竜巻など）には掛けない
	static constexpr float SIZE_RATE = BOSS_SCALE / TUNED_SCALE;

	// 索敵範囲
	const float SEARCH_RANGE = 6000.0f;

	// ダメージを受けた際の無敵猶予フレーム
	static constexpr int INVINCIBLE_FRAME_MAX = 30;

	// 移動速度
	float MOVE_SPEED = 10.0f;
	// 目的地に到着したとみなす距離
	// （曲がる半径が大きくなったので、小さいと目的地のまわりをぐるぐる回ってしまう）
	const float ARRIVE_RANGE = 450.0f * SIZE_RATE;
	// 曲がるときの半径（大きいほどゆったり曲がる。巨体がその場でくるっと回らないように）
	const float TURN_RADIUS = 1150.0f * SIZE_RATE;

	// 登場時の座標
	const Vector3 SPAWN_POS = Vector3(0.0f, 3000.0f, -5000.0f);
	const Vector3 ENTRY_POS = Vector3(0.0f, 3000.0f, -1500.0f);

	// 周回ルート（長方形の4角）
	static constexpr int PATROL_POINT_NUM = 8;
	// デフォルトの長方形ルート
	static constexpr float PATROL_HALF_X = 6000.0f;
	static constexpr float PATROL_HALF_Z = 4000.0f;
	static constexpr float PATROL_HEIGHT = 3000.0f;

	// 1フレームで目標角度へ近づく割合（0〜1）
	static constexpr float ROTATE_LERP_RATE = 0.025f;

	// プレイヤーを中心にポイントがどれだけ離れているか
	const float PATROL_DISTANCE = 4500;

	// プレイヤーのどれだけ下に「下のホール」を開くか
	// ※ 体の原点はホールのさらに EMERGE_OFFSET 下（頭がホールより下から出てくるように）
	// （体が太くなった分、出てくるのが見えてから避けられる距離をとる）
	const float WARP_DEPTH = 3000.0f * SIZE_RATE;
	// 下のホールの最低の高さ（地面のすぐ下）
	const float WARP_MIN_HEIGHT = -800.0f;
	// ホールに入ってから消えるまで
	const int WARP_ENTER_FRAME = 1;

	// 消えている時間
	// 予兆を出している時間
	const int WARP_OMEN_FRAME = 120;
	const int VANISH_FRAME = 120;

	// 1回の攻撃で撃つ氷柱の数
	const int SHOT_NUM = 30;
	// 氷柱を撃つ間隔
	const int SHOT_INTERVAL = 15;
	// 攻撃の予兆の長さ
	const int ATTACK_WINDUP_FRAME = 30;
	// 攻撃の後隙の長さ
	const int ATTACK_RECOVERY_FRAME = 60;

	// 攻撃を始める距離
	const float ATTACK_RANGE = 6000.0f;

	// プール数
	static constexpr int ICICLE_POOL_NUM = 20;
	const float ICICLE_SCALE = 0.2f;
	// 当たり判定の半径
	const float ICICLE_RADIUS = 80.0f;
	// 上向きのまま伸びる時間
	const float ICICLE_GROW_FRAME = 15.0f;
	// 照準時間
	const float ICICLE_AIM_FRAME = 60.0f;
	// スピード
	const float ICICLE_SPEED = 30.0f;
	// 発射後の寿命
	const float ICICLE_LIFE_FRAME = 200.0f;

	// 生成位置（体の太さ（半径 約1200）より外・上に出して、体の中から生えないようにする）
	const float ICICLE_SPAWN_RADIUS = 1700.0f * SIZE_RATE;
	const float ICICLE_SPAWN_HEIGHT = 1800.0f * SIZE_RATE;
	const float ICICLE_SPAWN_HEIGHT_RAND = 350.0f * SIZE_RATE;

	// 氷柱のモデル
	const char* ICICLE_MODEL_PATH = "Enemy/Icicle";

	// 竜巻を発生させる定位置
	const Vector3 TORNADO_POS = Vector3(0.0f, 3000.0f, 0.0f);
	// 竜巻を出すときに向く正面（初期位置と同じ向き）
	const Vector3 TORNADO_FRONT = Vector3(0.0f, 0.0f, -1.0f);
	// 定位置のどれだけ後ろ（+Z）にワープしてくるか
	// （定位置に着く前に、尻尾までホールから出きる距離＝EMERGE_OFFSET＋体の長さ（約10000）＋余裕）
	const float TORNADO_WARP_BACK = 13000.0f * SIZE_RATE;
	// 竜巻の溜めの長さ
	const int TORNADO_CHARGE_FRAME = 90;
	// 竜巻の後隙の長さ
	const int TORNADO_RECOVERY_FRAME = 60;

	// 竜巻の最大数（プール数）
	static constexpr int TORNADO_MAX = 5;
	// 第2フェーズ最初の竜巻の数
	const int TORNADO_NUM_FIRST = 3;
	// HP25%以降の竜巻の数
	const int TORNADO_NUM_LAST = 5;
	// 竜巻が増えるヒット数（12ヒット中9ヒット＝残りHP25%）
	const int TORNADO_INCREASE_HIT = 9;

	// 竜巻の太さ（当たり判定の半径）
	const float TORNADO_RADIUS = 800.0f;
	// 竜巻の高さ
	const float TORNADO_HEIGHT = 7000.0f;
	// 竜巻の足元の高さ（地面より少し下から生やす）
	const float TORNADO_BASE_Y = -500.0f;
	// 中心で大きくなる時間（この間は当たらない）
	const float TORNADO_APPEAR_FRAME = 60.0f;
	// 外側へ広がりきるまでの時間
	const float TORNADO_SPREAD_FRAME = 1200.0f;
	// 被弾して縮んで消えるまでの時間
	const float TORNADO_SHRINK_FRAME = 45.0f;

	// 被弾したとき、原点の前のどれだけ先にワープホールを開くか（頭（原点の約2000前）より前に開く）
	const float HOLE_DISTANCE = 3000.0f * SIZE_RATE;

	const float PITCH_SPEED = Deg2Rad(6.0f);

	// 上昇でプレイヤーの高さをどれだけ突き抜けるか
	// （上の入口ホールはプレイヤーの RISE_OVERSHOOT - RISE_HOLE_DOWN ＝ 7000 上に開く。
	//   近いとプレイヤーの真横で消えて、突き抜けていく感じが出ない）
	const float RISE_OVERSHOOT = 18000.0f * SIZE_RATE;
	// 突き上げの速度倍率（MOVE_SPEED に掛ける。上昇距離が長いので速め）
	const float RISE_SPEED_RATE = 6.0f;

	// 弱点の数
	static constexpr int WEAK_POINT_NUM = 3;
	// 弱点1つが壊れるまでのヒット数
	static constexpr int WEAK_POINT_HP = 2;
	// フェーズの数（弱点を全部壊すごとに次のフェーズ）
	static constexpr int PHASE_NUM = 2;
	// 撃破までの総ヒット数（3つ × 2ヒット × 2フェーズ = 12）
	static constexpr int TOTAL_HIT = WEAK_POINT_NUM * WEAK_POINT_HP * PHASE_NUM;
	// 弱点の当たり判定の半径（穴の大きさに合わせて調整）
	const float WEAK_POINT_RADIUS = 500.0f * SIZE_RATE;

	// 体の当たり判定に使う背骨（頭 → 尻尾の順）※名前は要確認
	static constexpr int BODY_BONE_NUM = 12;
	const char* BODY_BONE_NAMES[BODY_BONE_NUM] =
	{
		"Body_00", "Body_01", "Body_02", "Body_03", "Body_04", "Body_05",
		"Body_06", "Body_07", "Body_08", "Body_09", "Body_10", "Body_11",
	};

	// カプセルの数（ボーンの間の数）
	static constexpr int BODY_SEG_NUM = BODY_BONE_NUM - 1;

	// カプセルごとの太さ（スケール前）頭は太く、尻尾は細く
	const float BODY_SEG_RADIUS[BODY_SEG_NUM] =
	{
		150.0f, 150.0f, 150.0f, 150.0f, 150.0f, 150.0f,
		150.0f, 150.0f, 150.0f, 150.0f, 150.0f,
	};

	// ワープホール
	const float HOLE_RADIUS = 4000.0f * SIZE_RATE;
	const float HOLE_OPEN_FRAME = 30.0f;
	const float HOLE_CLOSE_FRAME = 40.0f;

	// 入りきった判定の余裕（小さいほど早く消える。尻尾の先が残って見えたら大きく）
	const float HOLE_VANISH_MARGIN = 50.0f;

	// ワープの「入った」判定の余裕（体の太さ＋境目のガタガタ分）
	const float HOLE_ENTER_MARGIN = 900.0f * SIZE_RATE;
	// 横のホールに入るとき、目的地をホールの奥どれだけにするか（到着より先に入りきるように遠め）
	// （体の長さ（約10000）より長くしないと、入りきる前に到着して尻尾が残る）
	const float HOLE_PASS_DISTANCE = 12000.0f * SIZE_RATE;
	// 上昇の入口ホールを、上昇の目標の高さからどれだけ下に開くか
	// （体の長さ（約10000）＋余裕。これより短いと、入りきる前に上昇が終わって尻尾が残る）
	const float RISE_HOLE_DOWN = 12000.0f * SIZE_RATE;
	// 入りきれないときの保険（このフレーム数経ったら強制でワープ）
	// （体が長くなって入りきるのに時間がかかるので長め）
	const float ENTER_TIMEOUT_FRAME = 1500.0f * SIZE_RATE;

	// 横から出てくるとき、出現位置のどれだけ前にホールを開くか（頭の長さ＋余裕）
	// （頭が原点から約2000前にあるので、それより前に開かないと頭が最初からはみ出る）
	const float EMERGE_OFFSET = 2200.0f * SIZE_RATE;
	// 横から出てくるとき、尻尾まで出きるまでまっすぐ進む距離（EMERGE_OFFSET ＋ 体の長さ（約10000）＋余裕）
	// ※ 出きった時点で周回を始めるので、普通はここまで行かない（保険の目的地）
	const float EMERGE_STRAIGHT_DISTANCE = 14000.0f * SIZE_RATE;

#pragma endregion

	// 状態定義
	enum class STATE
	{
		None = -1,

		Idle,
		Move,

		Warp,

		Roar,

		Attack,
		Tornado,

		React,

		Die,

		Max
	};

#pragma region アニメーション関係定義

	// アニメーションタイプ定義
	enum class ANIME_TYPE
	{
		None = -1,

		Damage,

		Death,

		Idle,

		Roar,

		Swim,

		Max
	};

	// アニメーション再生速度テーブル
	float ANIME_SPEED_TABLE[(int)ANIME_TYPE::Max] =
	{
		0.5f,	// Damage
		0.5f,	// Death
		0.5f,	// Idle
		0.5f,	// Roar
		0.5f,	// Swim
	};

	// アニメーションループ再生フラグテーブル
	const bool ANIME_LOOP_TABLE[(int)ANIME_TYPE::Max] =
	{
		false,	// Damage
		false,	// Death
		true,	// Idle
		false,	// Roar
		true,	// Swim
	};

#pragma endregion

	// 初期化処理
	void SubInit(void)override {

		// 奥から登場 → 着いたら待機
		trans.pos = SPAWN_POS;
		moveTarget = ENTRY_POS;
		nextStateAfterMove = STATE::Roar;
		isPatrolling = false;
		movePattern = IceGeiraMoveState::MOVE_PATTERN::Horizontal;

		// 登場時の向き
		currentYaw = 0.0f;
		targetYaw = 0.0f;
		trans.SetRotation(Quaternion::FromRotationY(currentYaw));

		brokenCount = 0;

		isClearRequested = false;

		isAttackReady = false;

		// フェーズ・竜巻まわり
		phase = 1;
		hitCount = 0;
		isTornadoWarp = false;
		isPhaseRoar = false;

		ChangeState(STATE::Move);
	}

	void SubUpdate(void)override;

	// スキンメッシュ用の頂点シェーダー（骨8本影響）を使う
	SHADER_VERTEX_TYPE ShaderVertexType(void)const override { return SHADER_VERTEX_TYPE::Frame8; }

	void SubDraw(void)override;

	// 体の当たり判定（ボーンの間ごとのカプセル）
	std::vector<CapsuleCollider*> bodyColliders;
	// 背骨のフレーム番号
	std::array<int, BODY_BONE_NUM> bodyFrames = {};

	// 体のカプセルを骨に合わせる・ホールの向こう側は切る
	void UpdateBodyColliders(void);

	// デバッグ：全ボーン名を出力ウィンドウに出す
	void DebugPrintFrameNames(void) const;

#pragma region 受けとる参照

	//座標参照
	const Vector3* playerPos;

	// ダメージを受けたか判定
	bool hitReact;

	// 死亡したか
	bool isDie;

	// 墜落し終わったか
	bool isFlyEnd;

#pragma endregion

#pragma region 状態管理用

	// 今向いているY軸角度（ラジアン）
	float currentYaw = 0.0f;
	// 向きたいY軸角度（ラジアン）
	float targetYaw = 0.0f;

	// 今向いているX軸角度
	float currentPitch = 0.0f;
	// 向きたいX軸角度
	float targetPitch = 0.0f;

	// 現在のフェーズ(1 or 2)
	int phase;
	// 最大HP(第2フェーズ判定用)
	int maxHp;
	// 第2フェーズ移行リクエスト
	bool isPhaseChange;

	// ルートのポイント
	std::array<Vector3, PATROL_POINT_NUM> routePoint;

	// 今向かっているポイント
	int routeIndex;

	// 移動の目的地
	Vector3 moveTarget;

	// 移動後に遷移する状態
	STATE nextStateAfterMove;

	// リアクション前の状態
	STATE prevState;

	// 表示するか
	bool isVisible;

	// パトロール中か
	bool isPatrolling;

	// ワープの目的
	IceGeiraWarpState::WARP_PURPOSE warpPurpose;

	// ワープの出現位置
	Vector3 warpPos;
	// 予兆を出しているか
	bool isOmen = false;
	// 突き上げ（上昇）中か
	bool isRising = false;

	// 向きを目標角度へなめらかに近づける
	void UpdateRotation(void);

	// 移動するルートの作成
	void CreatePatrolRoute(const Vector3 center);

	// 周回開始
	void StartPatrol(const Vector3 center);

	// 周回の次の角度を目標点にする
	void SetNextPatrolTarget(void);

	// 一番近いポイントを探す
	int FindNearestRouteIndex(void);

#pragma endregion

#pragma region ワープホール用

	// ワープの切り面の状態
	enum class WARP_CUT
	{
		None,		// 切っていない
		Exit,		// 下のホールから出てくる途中
		Enter,		// ホールに入っていく途中
		Entered,	// 入りきって、消えるのを待っている
	};

	// ワープホール
	WarpHole* enterHole = nullptr;   // 入る穴
	WarpHole* exitHole = nullptr;    // 出る穴
	bool prevOmen = false;           // 予兆が始まった瞬間を見つける用

	WarpDissolveShader* warpShader = nullptr;   // 持ち主はActorBase（deleteしない）
	std::vector<int> defaultCulling;            // 元の裏面カリング設定

	Vector3 holePos;

	// 上昇の目標の高さ
	float riseTargetY = 0.0f;

	WARP_CUT warpCut = WARP_CUT::None;

	// 今の切り面（ホールの中心と、残す側の向き）
	Vector3 cutPos;
	Vector3 cutDir;

	// 入り始めてからの経過フレーム（保険用）
	float enterTimer = 0.0f;

	// 上昇の行き先に入口ホールを開いたか、その位置
	bool isRiseHole = false;
	Vector3 riseHolePos;

	// 出口ホールの位置と向き（予兆のときに決める）
	Vector3 exitHolePos;
	Vector3 exitDir;

	// 横のホールから出てきている最中か（出きったら周回を始める）
	bool isEmerging = false;

	// 出口ホールを開く（予兆の瞬間に呼ぶ）
	void OpenExitHole(void);
	// 出てきた後に泳いでいく向き
	Vector3 GetEmergeDir(void) const;

	// 周回開始（ルートは先に作っておくこと）
	void StartPatrol(void);

	// 一番遠いポイントを探す
	int FindFarthestRouteIndex(void);

	// 切り始める
	void StartWarpCut(WARP_CUT type, const Vector3& pos, const Vector3& keepDir);
	// 切るのをやめる
	void StopWarpCut(void);
	// 全ボーンの「切り面からの距離」の最小と最大
	void GetBoneDistRange(float& outMin, float& outMax) const;
	// 出きった／入りきったの判定（毎フレーム）
	void UpdateWarpCut(void);
	// 全身がホールに入りきった
	void OnFullyEntered(void);
	// 上昇のあと、次のワープ先を決めてワープする
	void DecideWarpAfterRise(void);

#pragma endregion 

#pragma region ワープのデバッグ

	// F3キーで表示の切り替え（ログは表示に関係なく、何かが変わった瞬間に出力ウィンドウへ出す）
	bool isWarpDebug = false;
	bool prevDebugKeyF3 = false;

	// 経過フレーム（ログでいつ起きたか分かるように）
	int debugFrame = 0;

	// 前のフレームの値（変わった瞬間を見つける用）
	int dbgPrevState = -1;
	int dbgPrevCut = -1;
	bool dbgPrevVisible = true;
	bool dbgPrevOmen = false;
	bool dbgPrevRising = false;

	// 毎フレームの監視とログ（SubUpdate の最後で呼ぶ）
	void UpdateWarpDebug(void);
	// 3Dの線・球と、画面左上の文字（SubDraw で呼ぶ）
	void DrawWarpDebug(void);
	// 出力ウィンドウに1行ログを出す
	void WarpDebugLog(const char* event) const;

	// 名前（ログ・表示用）
	static const char* DebugStateName(int state);
	static const char* DebugCutName(WARP_CUT cut);
	static const char* DebugPurposeName(IceGeiraWarpState::WARP_PURPOSE purpose);

#pragma endregion

#pragma region 弱点

	// 弱点
	std::array<WeakPoint*, WEAK_POINT_NUM> weakPoints = {};
	// 壊した弱点の数（2フェーズ通しで数える。6で撃破）
	int brokenCount = 0;

	// 弱点に当たった回数（2フェーズ通しで数える。12で撃破）
	int hitCount = 0;

	// 弱点に矢が当たった
	void OnWeekPointHit(void);

	// 弱点が壊れた
	void OnWeekPointBroken(void);

#pragma endregion

#pragma region 攻撃

	// 氷柱
	std::array<IceGeiraIcicle*, ICICLE_POOL_NUM> icicles = {};

	// 攻撃してよいか
	bool isAttackReady = false;

	Vector3 RandomIcicleSpawnPos(void) const;

	// 竜巻
	std::array<IceGeiraTornado*, TORNADO_MAX> tornadoes = {};

	// 定位置（の後ろ）へ向かうワープ中か
	bool isTornadoWarp = false;

	// 第2フェーズに入ったばかりで、定位置で Roar する必要があるか
	bool isPhaseRoar = false;

	// 定位置の後ろのワープ出現位置
	Vector3 GetTornadoWarpPos(void) const;

	// 竜巻を全部縮めて消す
	void VanishTornadoes(void);


	// デバッグ：第2フェーズへスキップ（hit = スキップ後のヒット数）
	void DebugSkipToPhase2(int hit);

	// デバッグキーの前フレームの状態（押した瞬間だけ反応させる）
	bool prevDebugKey2 = false;
	bool prevDebugKey3 = false;
#pragma endregion

#pragma region ダメージ・死亡

	// ダメージ
	void Damage(int damage);

	// 死亡した際
	void OnDeath(void)override;

	// ゲームクリアリクエスト
	bool isClearRequested;

#pragma endregion

#pragma region エフェクト

	// 咆哮の衝撃波を出す回数と間隔（フレーム）
	static constexpr int ROAR_WAVE_NUM = 3;
	static constexpr float ROAR_WAVE_INTERVAL = 20.0f;

	// 突き上げの予兆の柱の太さ（体の太さ（半径 約1200）より少し太く。細いと避けたつもりで当たる）
	static constexpr float RISE_OMEN_RADIUS = 1300.0f * SIZE_RATE;

	// 前のフレームの状態（状態が変わった瞬間を見つける用）
	int fxPrevState = -1;

	// 咆哮に入ってからの時間と、出した衝撃波の数
	float roarFxTimer = 0.0f;
	int roarFxCount = 0;

	// 前のフレームの死亡・墜落
	bool fxPrevDie = false;
	bool fxPrevFlyEnd = false;

	// エフェクトの更新（SubUpdate の最後で呼ぶ）
	void UpdateEffects(void);

	// 頭の位置（背骨の先頭のボーン）
	Vector3 GetHeadPos(void) const;

#pragma endregion

#pragma region ステートから呼ぶ関数

	// 動きのパターン
	IceGeiraMoveState::MOVE_PATTERN movePattern;

	// 指定方向を向く
	void LookDir(const Vector3& dir);
	// プレイヤーの位置に体を向ける
	void LookPitch(float pitch);
	// 表示切り替え
	void SetVisible(bool visible);

	// 氷柱を生成
	bool ShotIcePillar(void);
	// 竜巻を生成
	void SpawnTornado(void);

	bool CanStartAttack(void) const;

	void OnAttackExit(void);

	void OnAttackEnd(void);

	// Move到着時：nextStateAfterMove へ遷移
	void OnMoveArrive(void);
	// Roar終了時：phaseを見て目的地と次の状態を決めてMoveへ
	void OnRoarEnd(void);
	// Warp終了時：プレイヤー付近を目的地にしてMoveへ（着いたらAttack）
	void OnWarpEnd(void);
	// React終了時：ボスの向きから座標分離れた場所にワープホールに行く
	void OnReactEnd(void);
#pragma endregion
};
