#pragma once

#include <memory>

#include "../UiBase.h"

#include "../../../Common/Vector2.h"
#include "../../../Common/Vector3.h"

class Player;
class ButtonIcon;

// プレイヤーの横に出すスキルの操作プロンプト
// 　[ボタン] テキスト (プレイヤーアイコン)
// ・空中（滑空中）  ：ストーム（前進スキル）
// ・地上（待機・移動）：スカイライズ（上昇スキル）
// ・クールタイム中はボタンを暗くして、ボタンの周りに回復ゲージを出す
class SkillPromptUi
	: public UiBase
{
public:

	/// <summary>
	/// コンストラクタ
	/// </summary>
	/// <param name="player">状態を参照するプレイヤー</param>
	/// <param name="buttonIcon">ボタンのアイコン（UiManager で作ったものを共有）</param>
	SkillPromptUi(const Player& player, std::shared_ptr<ButtonIcon> buttonIcon);

	// デストラクタ
	~SkillPromptUi(void)override = default;

private:

	// 何のプロンプトを出しているか
	enum class MODE
	{
		None,		// 出さない
		SkyRise,	// 地上：上昇
		Storm,		// 空中：前進
	};

#pragma region 定数

	// プレイヤーアイコンの画像
	const char* ICON_PATH = "Data/Image/Ui/PlayerIcon.png";

	// 表示するテキスト
	const char* TEXT_STORM = "いくぞ！";
	const char* TEXT_SKYRISE = "上昇［長押し］";

	// プレイヤーの座標からプロンプトを出す高さまでのずれ（ワールド座標）
	const Vector3 HEAD_OFFSET = Vector3(0.0f, 20.0f, 0.0f);

	// 画面上でプレイヤーの横にずらす量（スタミナが左なので、こっちは右に出す）
	const Vector2 SCREEN_OFFSET = Vector2(60.0f, -10.0f);

	// 背景（角丸の帯）の高さ
	const float PILL_HEIGHT = 46.0f;

	// 帯の右端の位置（アイコンの中心からのずれ。マイナスで帯が短くなる）
	const float PILL_RIGHT = 0.0f;

	// ボタンの大きさ
	const float BUTTON_SIZE = 34.0f;

	// プレイヤーアイコンの大きさ
	const float ICON_SIZE = 64.0f;

	// 帯の左端からボタンまでの余白
	const float PADDING = 7.0f;

	// ボタンとテキストの間
	const float TEXT_GAP = 10.0f;

	// 文字サイズ
	const int FONT_SIZE = 24;

	// 画面の端からはみ出さないようにする余白
	const float SCREEN_MARGIN = 10.0f;

	// 帯の不透明度（0〜255）
	const int PILL_ALPHA = 170;

	// 出てくるときに横からスライドする距離と速さ（0.0〜1.0）
	const float SLIDE_DIST = 24.0f;
	const float SLIDE_RATE = 0.25f;

	// クールタイム中のボタンの明るさ（0〜255）
	const int COOL_BRIGHT = 90;

	// 回復ゲージの太さと、ボタンからの距離
	const float COOL_THICKNESS = 4.0f;
	const float COOL_RING_SPACE = 3.0f;

	// 円を何分割で描くか
	const int DIVISION = 40;

	// 色
	const unsigned int COLOR_PILL = 0x0c1418;		// 帯
	const unsigned int COLOR_TEXT = 0xffffff;		// テキスト
	const unsigned int COLOR_TEXT_COOL = 0x808080;	// クールタイム中のテキスト
	const unsigned int COLOR_TEXT_EDGE = 0x000000;	// テキストの縁
	const unsigned int COLOR_COOL_BACK = 0x303030;	// 回復ゲージの空の部分
	const unsigned int COLOR_COOL = 0x66ddff;		// 回復ゲージ

#pragma endregion

	// 参照するプレイヤー
	const Player* player;

	// ボタンのアイコン
	std::shared_ptr<ButtonIcon> buttonIcon;

	// プレイヤーアイコン
	int iconImage;

	// テキスト用のフォント
	int font;

	// 今の状態から決めたモード
	MODE mode;

	// 描画に使うモード（フェードアウト中も前の表示を残すため、None にはしない）
	MODE drawMode;

	// クールタイムの残り（0.0 = 使える、1.0 = 使った直後）
	float coolRate;

	// スライドの残り距離
	float slide;

	// 描画位置（スクリーン座標）
	Vector2 screenPos;

	// 画面に映る位置にあるか
	bool isOnScreen;

	// 追加初期化
	void SubInit(void)override;

	// 追加更新
	void SubUpdate(void)override;

	// 追加描画
	void SubDraw(void)override;

	// 追加解放
	void SubRelease(void)override;

	// プレイヤーの状態からモードとクールタイムを決める
	void UpdateMode(void);

	// プレイヤーの位置から描画位置を更新
	void UpdateScreenPos(void);

	/// <summary>
	/// 円の輪を割合ぶんだけ描く（真上から時計回り）
	/// </summary>
	/// <param name="center">中心</param>
	/// <param name="radius">半径（線の真ん中）</param>
	/// <param name="rate">描く割合（0.0〜1.0）</param>
	/// <param name="color">色</param>
	void DrawRing(const Vector2& center, float radius, float rate, unsigned int color)const;
};
