#pragma once

#include "../UiBase.h"

#include "../../../Common/Vector2.h"

class Player;

class StaminaUi
	: public UiBase
{
public:

	/// <summary>
	/// コンストラクタ
	/// </summary>
	/// <param name="player">スタミナを参照するプレイヤー</param>
	StaminaUi(const Player& player);

	// デストラクタ
	~StaminaUi(void)override = default;

private:

#pragma region 定数

	// 円の半径
	const float RADIUS = 30.0f;

	// 円の線の太さ
	const int THICKNESS = 6;

	// 円を何分割で描くか（多いほどなめらか）
	const int DIVISION = 48;

	// 表示用の割合を実際の割合に近づける速さ（0.0〜1.0）
	const float FOLLOW_RATE = 0.2f;

	// 満タンになってから非表示にするまでのフレーム
	const int HIDE_WAIT_FRAME = 60;

	// プレイヤーの座標からゲージを出す高さまでのずれ（ワールド座標）
	const Vector3 HEAD_OFFSET = Vector3(0.0f, 20.0f, 0.0f);

	// 画面上でプレイヤーの横にずらす量（スクリーン座標・ピクセル）
	// ※ ワールド座標で横にずらすとカメラの向きで左右がずれるので、横は画面上でずらす
	const Vector2 SCREEN_OFFSET = Vector2(-50.0f, 0.0f);

	// 色
	const unsigned int COLOR_NORMAL = 0x33ff66; // 残りのスタミナ
	const unsigned int COLOR_TIRED = 0xff3333; // 息切れ
	const unsigned int COLOR_RESERVED = 0xffd0d8; // 今の構えで使っているぶん
	const unsigned int COLOR_BACK = 0x202020; // 空っぽの部分

	// 参照するプレイヤー
	const Player* player;

	// 実際の割合（0.0〜1.0）
	float ratio;

	// 予約分も含めた割合（0.0〜1.0）
	float reservedRatio;

	// 満タンになってからのフレーム数
	int fullCounter;

	// 息切れ状態か
	bool isTired;

	// 描画位置（スクリーン座標）
	Vector2 screenPos;

	// 画面に映る位置にあるか（カメラの後ろなら false）
	bool isOnScreen;

	// 追加初期化
	void SubInit(void)override;

	// 追加更新
	void SubUpdate(void)override;

	// 追加描画
	void SubDraw(void)override;

	// プレイヤーからスタミナの割合と息切れ状態を取得
	void UpdateRatio(void);

	// プレイヤーの位置から描画位置を更新
	void UpdateScreenPos(void);

	// 満タンが続いたら隠す・減ったら出す
	void UpdateVisible(void);

	/// <summary>
	/// 割合に応じた円弧を描く
	/// </summary>
	/// <param name="rate">描く割合（0.0〜1.0）</param>
	/// <param name="color">色</param>
	void DrawArc(float rate, unsigned int color)const;
};
