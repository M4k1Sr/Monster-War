#pragma once

#include "../UiBase.h"

#include "../../../Common/Vector2.h"

class Player;

// プレイヤーのHP（ハート）
// ・ハート1つ = HP_PER_HEART 分。端数は画像を横に切って描く
// ・減った部分はしばらく点滅させる
class PlayerHpUi
	: public UiBase
{
public:

	/// <summary>
	/// コンストラクタ
	/// </summary>
	/// <param name="player">HPを参照するプレイヤー</param>
	PlayerHpUi(const Player& player);

	// デストラクタ
	~PlayerHpUi(void)override = default;

private:

#pragma region 定数

	// ハートの画像
	const char* IMAGE_PATH = "Data/Image/Ui/Heart.png";

	// ハート1つぶんのHP
	const int HP_PER_HEART = 20;

	// ハート1つの描画サイズ（ピクセル）
	const float HEART_SIZE = 40.0f;

	// ハート同士の間隔（ピクセル）
	const float HEART_SPACE = 4.0f;

	// 1行に並べるハートの数（超えたら次の行へ）
	const int HEARTS_PER_ROW = 10;

	// 1つめのハートの左上（スクリーン座標）
	const Vector2 START_POS = Vector2(30.0f, 30.0f);

	// 減った部分を点滅させるフレーム数
	const int FLASH_FRAME = 40;

	// 点滅の間隔（フレーム）
	const int FLASH_INTERVAL = 4;

	// 空のハートの明るさ（0〜255）
	const int EMPTY_BRIGHT = 60;

#pragma endregion

	// 参照するプレイヤー
	const Player* player;

	// ハートの画像
	int image;

	// 画像の元サイズ
	int imageW;
	int imageH;

	// 今のHP
	int hp;

	// 点滅させる範囲の上端（ダメージを受ける前のHP）
	int flashFromHp;

	// 点滅の残りフレーム
	int flashCounter;

	// 追加初期化
	void SubInit(void)override;

	// 追加更新
	void SubUpdate(void)override;

	// 追加描画
	void SubDraw(void)override;

	// 追加解放
	void SubRelease(void)override;

	/// <summary>
	/// ハートを横に切って一部だけ描く
	/// </summary>
	/// <param name="x">ハートの左上X</param>
	/// <param name="y">ハートの左上Y</param>
	/// <param name="fromRate">左端（0.0〜1.0）</param>
	/// <param name="toRate">右端（0.0〜1.0）</param>
	void DrawHeartPart(float x, float y, float fromRate, float toRate)const;

	/// <summary>
	/// HPから、指定したハートの埋まり具合を求める
	/// </summary>
	/// <param name="value">HP</param>
	/// <param name="index">何個目のハートか</param>
	/// <returns>0.0〜1.0</returns>
	float HeartRate(int value, int index)const;
};
