#pragma once

// Scene/Title/ に置く前提のパス
#include "../../Object/Common/CharacterBase/CharacterBase.h"

class Paraseil;

// タイトル画面でパラセール滑空し続けるプレイヤー
//
// ・Player と同じく CharacterBase を継承し、Load() で全部セットアップする
// ・入力 / コライダー / ステート / モーションコントローラーは持たない
// ・PhysicsBody は重力OFF。「バネ＋ダンパー」で基準位置に引き戻す
// ・ときどき突風を加えて、sin波だけでは出ない不規則な揺れを作る
// ・傾き（ロール/ピッチ）は PhysicsBody の速度から決める
class TitlePlayer : public CharacterBase
{
public:

	/// <param name="basePos">基準位置（バネで引き戻される中心）</param>
	/// <param name="baseYaw">向き（ラジアン）</param>
	TitlePlayer(const Vector3& basePos, float baseYaw = 0.0f);
	~TitlePlayer()override = default;

	// 読み込み（Player と同じくここでセットアップ全部）
	void Load(void)override;

	// 基準位置の変更（カメラ演出でゆっくり動かしたい時など）
	void SetBasePos(const Vector3& pos) { basePos = pos; }
	const Vector3& GetBasePos(void)const { return basePos; }

	// 外から突風を当てる（演出用）
	void AddWind(const Vector3& force) { windForce += force; }

private:

	// アニメーションタイプ
	// ※値は Player::ANIME_TYPE の並び（＝FBX内のアニメ番号）と一致させること
	enum class ANIME_TYPE
	{
		Hover = 21,
		Float = 22,
		Hang = 24,
	};

	// 使うアニメ（パラセールにぶら下がるアニメ）
	static constexpr ANIME_TYPE FLY_ANIME = ANIME_TYPE::Hang;
	static constexpr float FLY_ANIME_SPEED = 0.65f;

	// 初期化処理
	void SubInit(void)override;
	// 更新処理
	void SubUpdate(void)override;

	// スキンメッシュ用の頂点シェーダー（Player と同じ骨8本影響）
	SHADER_VERTEX_TYPE ShaderVertexType(void)const override { return SHADER_VERTEX_TYPE::Frame8; }

#pragma region 揺れ制御

	// バネの引っ張り先を sin でゆっくり動かす
	void UpdateAnchor(void);
	// 突風の発生と減衰
	void UpdateWind(void);
	// バネ＋ダンパー＋風の力を PhysicsBody に加える
	void UpdateSpring(void);
	// 速度から姿勢を決める
	void UpdateRotation(void);

	// 向きに対しての右方向
	Vector3 GetRight(void)const;

	// 揺れの中心
	Vector3 basePos;
	// バネが引っ張る先（basePos + sinの揺れ）
	Vector3 anchorPos;
	// 向き
	float baseYaw;

	// 今かかっている風の力（毎フレーム減衰）
	Vector3 windForce;
	// 次の突風までの残りフレーム
	float windTimer;

	// 左右の傾き
	float roll;
	// 機首の上げ下げ
	float pitch;

	// 経過フレーム
	float time;

#pragma endregion

	// パラセール
	Paraseil* paraseil;
};
