#pragma once

#include <memory>
#include <vector>

#include "../UiBase.h"

#include "../../../Manager/Input/InputManager.h"

class Player;
class ButtonIcon;

// 画面下に出す操作ガイド（滑空中だけ）
// 　テキスト [ボタン]　テキスト [ボタン] ...
// ・プレイヤーアイコンは出さず、キーだけ
class BottomGuideUi
	: public UiBase
{
public:

	/// <summary>
	/// コンストラクタ
	/// </summary>
	/// <param name="player">状態を参照するプレイヤー</param>
	/// <param name="buttonIcon">ボタンのアイコン（UiManager で作ったものを共有）</param>
	BottomGuideUi(const Player& player, std::shared_ptr<ButtonIcon> buttonIcon);

	// デストラクタ
	~BottomGuideUi(void)override = default;

private:

	// ガイド1つ分
	struct ITEM
	{
		KEY_TYPE key;
		const char* text;
	};

#pragma region 定数

	// 左端のX座標
	const float START_X = 40.0f;

	// 画面の下端から、ガイドの中心までの距離
	const float BOTTOM_SPACE = 34.0f;

	// ボタンの大きさ
	const float BUTTON_SIZE = 30.0f;

	// テキストとボタンの間
	const float TEXT_GAP = 8.0f;

	// ガイド同士の間
	const float ITEM_GAP = 36.0f;

	// 文字サイズ
	const int FONT_SIZE = 20;

	// 背景の帯の高さ
	const float BAND_HEIGHT = 48.0f;

	// 帯の左右の余白
	const float BAND_PADDING = 20.0f;

	// 帯の不透明度（0〜255）
	const int BAND_ALPHA = 140;

	// 色
	const unsigned int COLOR_BAND = 0x000000;
	const unsigned int COLOR_TEXT = 0xffffff;
	const unsigned int COLOR_TEXT_EDGE = 0x000000;

#pragma endregion

	// 参照するプレイヤー
	const Player* player;

	// ボタンのアイコン
	std::shared_ptr<ButtonIcon> buttonIcon;

	// テキスト用のフォント
	int font;

	// 表示するガイド（左から順に並べる）
	std::vector<ITEM> items;

	// 追加初期化
	void SubInit(void)override;

	// 追加更新
	void SubUpdate(void)override;

	// 追加描画
	void SubDraw(void)override;

	// 追加解放
	void SubRelease(void)override;

	// 文字の幅
	float TextWidth(const char* text)const;
};
