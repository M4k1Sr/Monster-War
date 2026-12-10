#pragma once

#include <vector>

#include "../../Object/Common/ActorBase/ActorBase.h"
#include "../../Common/Vector3.h"
#include "../TimeScale/TimeScale.h"

// 自作パーティクルの管理クラス（Effekseer は使わない）
// ・シーンに1つだけ AddActor する。どこからでも EffectManager::Get() で取れる
// ・パーティクル：Emit で出したら、あとは寿命まで勝手に動いて消える（撃ちっぱなし）
// ・形の描画　　：DrawGlow / DrawBeam / DrawFlat を毎フレーム呼ぶと、そのフレームだけ描かれる
// 　　　　　　　　（予兆のラインや弱点の光など、持ち主が毎フレーム位置を決めるもの用）
// ・TimeScale のグループごとの倍率でスローになる。ポーズ中は止まる（アクターの更新が止まるため）
// ・個々のエフェクトの中身は Effect.h（Effect::〇〇 関数）にまとめてある
class EffectManager
	: public ActorBase
{
public:

#pragma region 種類の定義

	// テクスチャ
	enum class TEX
	{
		Soft,	// ぼんやりした光
		Ring,	// 細い輪
		Wave,	// 太い輪（衝撃波）
		Disc,	// 塗りつぶしの円
		Flare,	// 十字の光
		Spark,	// 火花（進む向きに伸ばす）
		Line,	// 線（ビーム）
		Smoke,	// 煙・粉
		Shard,	// 氷の破片
		Flake,	// 雪の結晶

		Max
	};

	// 合成
	enum class BLEND
	{
		Add,	// 加算（光るもの）
		Alpha,	// 半透明（煙・破片）
	};

	// 形
	enum class SHAPE
	{
		Billboard,	// いつもカメラを向く板
		Stretch,	// 進む向きに伸びる板（火花・風の線）
		Flat,		// 決まった向きの板（地面の輪など）
	};

	// 色（0.0〜1.0）
	struct COLOR
	{
		float r = 1.0f;
		float g = 1.0f;
		float b = 1.0f;
		float a = 1.0f;

		COLOR(void) = default;
		COLOR(float r, float g, float b, float a) : r(r), g(g), b(b), a(a) {}

		// 0xRRGGBB と透明度から作る
		static COLOR Hex(unsigned int rgb, float a = 1.0f)
		{
			return COLOR(((rgb >> 16) & 0xff) / 255.0f, ((rgb >> 8) & 0xff) / 255.0f, (rgb & 0xff) / 255.0f, a);
		}

		// 透明度だけ変えたもの
		COLOR Alpha(float alpha)const { return COLOR(r, g, b, alpha); }
	};

	// パーティクル1つ分の設定（Emit に渡す）
	struct PARTICLE
	{
		Vector3 pos;
		Vector3 vel;

		// 寿命（フレーム）
		float life = 30.0f;

		// 大きさ（始め → 終わり）
		float sizeStart = 20.0f;
		float sizeEnd = 0.0f;

		// 色（始め → 終わり）
		COLOR colorStart;
		COLOR colorEnd = COLOR(1.0f, 1.0f, 1.0f, 0.0f);

		// 回転（ラジアン）と回転の速さ
		float rot = 0.0f;
		float rotSpeed = 0.0f;

		// 重力（1フレームに vel.y へ足す）
		float gravity = 0.0f;

		// 空気抵抗（1フレームに速さを何割減らすか 0.0〜1.0）
		float drag = 0.0f;

		// Stretch：速さに掛けて長さにする（長さ = 速さ × stretch + 大きさ）
		float stretch = 3.0f;

		// 出てから何フレームかけて見えるようになるか（0 ならすぐ見える）
		float fadeIn = 0.0f;

		// Flat：板の向き（面の法線）
		Vector3 normal = Vector3(0.0f, 1.0f, 0.0f);

		TEX tex = TEX::Soft;
		BLEND blend = BLEND::Add;
		SHAPE shape = SHAPE::Billboard;

		// どのグループのスローを受けるか
		TimeScale::GROUP group = TimeScale::GROUP::Other;

#pragma region 渦巻き（竜巻のまわりを回る動き）

		// true にすると pos / vel の代わりに、中心のまわりを回りながら上がる
		bool isSwirl = false;
		Vector3 swirlCenter;
		float swirlAngle = 0.0f;		// 今の角度
		float swirlRadius = 100.0f;		// 今の半径
		float swirlHeight = 0.0f;		// 中心からの高さ
		float swirlAngleSpeed = 0.05f;	// 1フレームに回る角度
		float swirlRadiusSpeed = 0.0f;	// 1フレームに広がる半径
		float swirlRiseSpeed = 0.0f;	// 1フレームに上がる高さ

#pragma endregion
	};

#pragma endregion

	// コンストラクタ
	EffectManager(void);

	// デストラクタ
	~EffectManager(void)override;

	// 読み込み（テクスチャ）
	void Load(void)override;

	// シーンにいるエフェクト管理を取得（いなければ nullptr）
	static EffectManager* Get(void) { return ins; }

#pragma region 出す（どれも Get() が nullptr なら何もしない）

	// パーティクルを1つ出す
	static void Emit(const PARTICLE& p);

	/// <summary>
	/// このフレームだけ、カメラを向く光を描く
	/// </summary>
	static void DrawGlow(const Vector3& pos, float size, const COLOR& color, TEX tex = TEX::Soft, float rot = 0.0f);

	/// <summary>
	/// このフレームだけ、2点を結ぶ帯（カメラ側を向く）を描く
	/// </summary>
	static void DrawBeam(const Vector3& from, const Vector3& to, float width, const COLOR& color, TEX tex = TEX::Line);

	/// <summary>
	/// このフレームだけ、決まった向きの板を描く（地面の輪など）
	/// </summary>
	static void DrawFlat(const Vector3& center, const Vector3& normal, float size, const COLOR& color, TEX tex = TEX::Ring, float rot = 0.0f);

	// 雪を降らせるか
	static void SetSnow(bool flg) { if (ins != nullptr) { ins->isSnow = flg; } }

	// 今あるパーティクルを全部消す
	static void Clear(void);

#pragma endregion

#pragma region 乱数（エフェクトを作るとき用）

	// min〜max のランダムな小数
	static float Rand(float min, float max);

	// 長さ1のランダムな向き
	static Vector3 RandDir(void);

	// 指定の向きに垂直な、長さ1のランダムな向き
	static Vector3 RandPerp(const Vector3& axis);

#pragma endregion

private:

#pragma region 定数

	// テクスチャのフォルダ
	static constexpr const char* TEX_DIR = "Data/Image/Effect/";

	// パーティクルの最大数（超えたら出さない）
	static constexpr int PARTICLE_MAX = 6000;

	// 雪：1フレームに出す数、出す範囲（カメラからの距離）、寿命
	static constexpr int SNOW_PER_FRAME = 3;
	static constexpr float SNOW_RANGE = 2500.0f;
	static constexpr float SNOW_LIFE = 300.0f;

#pragma endregion

	// 形の描画の予約（1フレーム分）
	struct SHAPE_REQUEST
	{
		SHAPE shape;
		TEX tex;
		Vector3 a;		// 位置 / 始点 / 中心
		Vector3 b;		// 終点 / 法線
		float size;		// 大きさ / 太さ
		float rot;
		COLOR color;
	};

	// 動いているパーティクル
	struct LIVE
	{
		PARTICLE p;
		float age;
	};

	// 自分（どこからでも使えるように）
	static inline EffectManager* ins = nullptr;

	// テクスチャ
	int textures[static_cast<int>(TEX::Max)];

	// 動いているパーティクル
	std::vector<LIVE> particles;

	// 形の予約（更新中に受け付けている分）
	std::vector<SHAPE_REQUEST> pending;

	// 形の予約（描画に使う分。ポーズ中は前の分をそのまま描き続ける）
	std::vector<SHAPE_REQUEST> drawList;

	// 前の描画のあとに更新されたか（ポーズ中は形の予約を消さずに残すため）
	bool isUpdated;

	// 雪を降らせるか
	bool isSnow;

	// 追加初期化
	void SubInit(void)override;

	// 追加更新
	void SubUpdate(void)override;

	// 追加描画
	void SubDraw(void)override;

	// 追加解放
	void SubRelease(void)override;

	// 雪を出す
	void UpdateSnow(void);

	// 1つ分の描画
	void DrawOne(SHAPE shape, TEX tex, const Vector3& pos, const Vector3& vecOrNormal, float size, float rot, float stretch, const COLOR& color, BLEND blend)const;

	// カメラを向く板
	void DrawBillboardQuad(const Vector3& pos, float size, float rot, int handle)const;

	// 2点を結ぶ帯
	void DrawBeamQuad(const Vector3& from, const Vector3& to, float width, int handle, const COLOR& color)const;

	// 決まった向きの板
	void DrawFlatQuad(const Vector3& center, const Vector3& normal, float size, float rot, int handle, const COLOR& color)const;

	// 合成と色を設定する
	void ApplyBlend(BLEND blend, const COLOR& color)const;

protected:

	// 半透明の描画のタイミングで描く
	ACTOR_DRAW_TYPE DefaultDrawType(void)const override { return ACTOR_DRAW_TYPE::Alpha; }

	// モデル用のシェーダーは使わない
	void DefaultCreateShader(void)override {}
};

using Fx = EffectManager;
