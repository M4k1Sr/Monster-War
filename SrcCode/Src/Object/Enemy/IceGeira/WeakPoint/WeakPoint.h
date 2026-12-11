#pragma once

#include <functional>
#include <string>

#include "../../../Common/ActorBase/ActorBase.h"

class SphereCollider;

// ボスの弱点（核）：ボーン2本の中点に付く当たり判定
// 矢が当たるとHPが減り、0で壊れる。壊れたら判定が消える
class WeakPoint : public ActorBase
{
public:

	WeakPoint(
		const Transform& ownerTrans,
		const std::string& frameNameA,
		const std::string& frameNameB,
		float radius,
		int maxHp,
		std::function<void(void)> onHit,
		std::function<void(void)> onBroken
	);

	~WeakPoint()override = default;

	// 読み込み
	void Load(void)override;

	// 当たり判定の通知
	void OnCollision(COLLIDER_TAG ownTag, const ColliderBase& other, const CollisionResult& result)override;

	// 判定のON/OFF（ボスが消えている間など）
	void SetActive(bool active);

	// 復活（第2フェーズ用）
	void Revive(void);

	// 壊れているか
	bool IsBroken(void)const { return isBroken; }

	// 穴の向き（ワールド、長さ1）
	Vector3 GetHoleDir(void)const { return GetFrameAxis(HOLE_LOCAL_AXIS); }

	// 指定の位置から撃ったとき、穴に沿って当たる角度か
	bool IsAimableFrom(const Vector3& from)const;

private:

#pragma region 定数

	// 同じ矢を数えないためにその矢を無視するフレーム数
	static constexpr int SAME_ARROW_IGNORE_FRAME = 30;

	// 間に置くボーンの名前
	const std::string FRAME_NAME_A;
	const std::string FRAME_NAME_B;

	// 当たり判定の半径
	const float RADIUS;

	// 壊れるまでのヒット数
	const int MAX_HP;

	// 穴が開いている向き（ボーンのローカル軸）
	// デバッグ表示で穴を貫いている色を見て決める：赤=X、緑=Y、青=Z
	const Vector3 HOLE_LOCAL_AXIS = Vector3(0.0f, 1.0f, 0.0f);

	// 穴の向きとどれくらいずれていても当たりにするか（cos。0.7で約45度まで）
	static constexpr float HIT_COS = 0.55f;

	// ボーンの軸を表示するか（向きを決めたらfalseに）
	static constexpr bool DEBUG_DRAW_AXIS = true;

#pragma endregion

#pragma region 受け取る参照変数・関数

	// ボスのモデル制御情報（ボーンの位置を取る）
	const Transform& ownerTrans;

	// 矢が当たったときに呼ぶ
	const std::function<void(void)> onHit;

	// 壊れたときに呼ぶ
	const std::function<void(void)> onBroken;

#pragma endregion

	// ボーンの番号
	int frameA;
	int frameB;

	// 残りHP
	int hp;

	// 壊れたか
	bool isBroken;

	// 判定が有効か（ボスが見えているか）
	bool isActive;

	// 最後に当たった矢（同じ矢の連続ヒット防止）
	const ActorBase* lastHitArrow;

	// 最後に当たった矢を無視する残りフレーム（実フレーム）
	int lastHitTimer;

	// 当たり判定
	SphereCollider* collider;

	mutable float debugDot = 0.0f;

	// 初期化
	void SubInit(void)override;
	// 更新
	void SubUpdate(void)override;
	// 描画（デバッグ）
	void SubDraw(void)override;

	// 判定の有効/無効を今の状態に合わせる
	void UpdateJudge(void);

	// ボーンのローカル軸を、ワールドの向き（長さ1）にして返す
	Vector3 GetFrameAxis(const Vector3& localAxis)const;

	// 矢が穴の向きに沿って飛んできたか
	bool IsHitThroughHole(const ColliderBase& other)const;
};