#pragma once

#include "../UiBase.h"

class IceGeira;

// ボスのHPバー（画面上部の中央）
// ・ダメージを受けた分は少し遅れて減る（残像バー）
// ・フェーズの切れ目に区切り線を入れる
class BossHpUi
	: public UiBase
{
public:

	/// <summary>
	/// コンストラクタ
	/// </summary>
	/// <param name="boss">HPを参照するボス</param>
	BossHpUi(const IceGeira& boss);

	// デストラクタ
	~BossHpUi(void)override = default;

private:

#pragma region 定数

	// ボスの名前
	const char* BOSS_NAME = "アイスゲイラ";

	// フェーズの数（区切り線の数 = PHASE_NUM - 1）
	// ※ IceGeira::PHASE_NUM と合わせる
	const int PHASE_NUM = 2;

	// バーの大きさ（ピクセル）
	const float BAR_WIDTH = 600.0f;
	const float BAR_HEIGHT = 14.0f;

	// バーの上端のY座標
	const float BAR_Y = 70.0f;

	// 枠の太さ
	const float FRAME = 3.0f;

	// 名前とバーの間
	const float NAME_SPACE = 8.0f;

	// 名前の文字サイズ
	const int NAME_SIZE = 26;

	// 残像バーが減り始めるまでのフレーム
	const int LAG_WAIT_FRAME = 30;

	// 残像バーが1フレームに減る割合
	const float LAG_SPEED = 0.01f;

	// 色
	const unsigned int COLOR_FRAME = 0x101010;	// 枠
	const unsigned int COLOR_BACK = 0x303030;	// 空の部分
	const unsigned int COLOR_LAG = 0xfff0c0;	// 残像
	const unsigned int COLOR_HP = 0xe04040;		// 残りHP
	const unsigned int COLOR_LINE = 0x101010;	// フェーズの区切り
	const unsigned int COLOR_NAME = 0xffffff;	// 名前
	const unsigned int COLOR_NAME_EDGE = 0x000000;

#pragma endregion

	// 参照するボス
	const IceGeira* boss;

	// 名前用のフォント
	int font;

	// 残りHPの割合（0.0〜1.0）
	float ratio;

	// 残像バーの割合（0.0〜1.0）
	float lagRatio;

	// 残像バーが減り始めるまでの残りフレーム
	int lagWait;

	// 追加初期化
	void SubInit(void)override;

	// 追加更新
	void SubUpdate(void)override;

	// 追加描画
	void SubDraw(void)override;

	// 追加解放
	void SubRelease(void)override;
};
