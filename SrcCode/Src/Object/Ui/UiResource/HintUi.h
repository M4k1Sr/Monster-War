#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "../UiBase.h"

#include "../../../Manager/Input/InputManager.h"

class ButtonIcon;

// 初回だけ出すヒント（チュートリアル）のウィンドウ
// ・出ている間はゲームをポーズする（PauseState）
// ・左に説明文、右に画像、下にページ番号と操作ボタン
// ・説明文の中を * で囲むと、その部分が強調色になる（例：画面左下の*マップ*を見ましょう）
// ・一度見たヒントは、リトライしても出ない（static で覚えておく）
class HintUi
	: public UiBase
{
public:

	// ヒントの種類
	enum class HINT_ID
	{
		SkyRise,	// スカイライズ
		Storm,		// 前進スキル
		Bow,		// 弓

		Max
	};

	// 1ページ分の内容
	struct PAGE
	{
		// 説明文（1行ずつ。空文字 "" で1行あける）
		std::vector<std::string> lines;

		// 右側の画像のパス（空なら画像の枠だけ）
		std::string imagePath;

		// 説明文の下に出す操作（KEY_TYPE::None なら出さない）
		KEY_TYPE key = KEY_TYPE::None;

		// 操作の説明（例："長押しで上昇"）
		std::string keyText;
	};

	/// <summary>
	/// コンストラクタ
	/// </summary>
	/// <param name="buttonIcon">ボタンのアイコン（UiManager で作ったものを共有）</param>
	HintUi(std::shared_ptr<ButtonIcon> buttonIcon);

	// デストラクタ
	~HintUi(void)override = default;

	/// <summary>
	/// ヒントを登録する（登録した順に優先される）
	/// </summary>
	/// <param name="id">ヒントの種類</param>
	/// <param name="title">タイトル</param>
	/// <param name="pages">ページ</param>
	/// <param name="condition">出す条件（毎フレーム呼ばれる。true を返したら出す）</param>
	void AddHint(HINT_ID id, const std::string& title, const std::vector<PAGE>& pages, std::function<bool()> condition);

	// ヒントを表示中か
	bool IsOpen(void)const { return isOpen; }

	// 指定のヒントを見たことがあるか
	static bool IsSeen(HINT_ID id) { return isSeen[static_cast<int>(id)]; }

	// 見たかどうかを全部リセットする（デバッグ用）
	static void ResetSeen(void) { for (bool& seen : isSeen) { seen = false; } }

private:

	// 登録したヒント
	struct HINT
	{
		HINT_ID id;
		std::string title;
		std::vector<PAGE> pages;
		std::function<bool()> condition;

		// ページごとの画像ハンドル（pages と同じ数）
		std::vector<int> images;
	};

#pragma region 定数

	// ウィンドウの大きさ
	const float PANEL_W = 1000.0f;
	const float PANEL_H = 420.0f;

	// タイトルの帯の大きさ
	const float TITLE_W = 320.0f;
	const float TITLE_H = 36.0f;

	// 説明文の場所（ウィンドウの左上から）
	const float TEXT_X = 40.0f;
	const float TEXT_Y = 50.0f;
	const float TEXT_W = 440.0f;

	// 説明文の1行の高さ
	const float LINE_H = 40.0f;

	// 画像の場所と大きさ（ウィンドウの左上から）
	const float IMAGE_X = 520.0f;
	const float IMAGE_Y = 46.0f;
	const float IMAGE_W = 440.0f;
	const float IMAGE_H = 280.0f;

	// 下の段（ページ番号・ボタン）の、ウィンドウ下端からの距離
	const float FOOTER_SPACE = 36.0f;

	// 下の段のボタンの大きさ
	const float BUTTON_SIZE = 28.0f;

	// 操作説明のボタンの大きさ
	const float KEY_BUTTON_SIZE = 34.0f;

	// 文字サイズ
	const int TITLE_SIZE = 22;
	const int BODY_SIZE = 22;
	const int FOOTER_SIZE = 20;

	// フォント（FontManager で登録済みのもの）
	const char* FONT_NAME = "DelaSukoGothicOne";

	// 開いてから入力を受け付けるまでのフレーム（開いた瞬間のボタンで閉じないように）
	const int INPUT_WAIT_FRAME = 20;

	// 開くときに下から上がってくる距離と速さ（0.0〜1.0）
	const float SLIDE_DIST = 30.0f;
	const float SLIDE_RATE = 0.25f;

	// 背景を暗くする濃さ（0〜255）
	const int DIM_ALPHA = 130;

	// ウィンドウの不透明度（0〜255）
	const int PANEL_ALPHA = 225;

	// 強調の目印にする文字（* で囲んだところが強調色になる）
	// ※ * は Shift-JIS の2バイト目に出てこない文字なので、日本語の中でも安全に探せる
	static constexpr char HIGHLIGHT_MARK = '*';

	// 色
	const unsigned int COLOR_PANEL = 0x0a0a0a;			// ウィンドウ
	const unsigned int COLOR_FRAME_OUT = 0x6a6450;		// 外枠
	const unsigned int COLOR_FRAME_IN = 0x2a2a2a;		// 内枠
	const unsigned int COLOR_TITLE_BACK = 0x1c3550;		// タイトルの帯
	const unsigned int COLOR_TITLE_FRAME = 0xb8a878;	// タイトルの枠
	const unsigned int COLOR_TEXT = 0xffffff;			// 文字
	const unsigned int COLOR_TEXT_EDGE = 0x000000;		// 文字の縁
	const unsigned int COLOR_EMPHASIS = 0xff8c2a;
	const unsigned int COLOR_LINE = 0x3a3a3a;			// 行の区切り線
	const unsigned int COLOR_IMAGE_BACK = 0x1a1a1a;		// 画像がないときの背景
	const unsigned int COLOR_IMAGE_FRAME = 0x505050;	// 画像の枠
	const unsigned int COLOR_ARROW_ON = 0xffffff;		// ページ矢印（めくれる）
	const unsigned int COLOR_ARROW_OFF = 0x404040;		// ページ矢印（めくれない）

#pragma endregion

	// 見たかどうか（シーンをまたいで残すので static）
	static inline bool isSeen[static_cast<int>(HINT_ID::Max)] = {};

	// ボタンのアイコン
	std::shared_ptr<ButtonIcon> buttonIcon;

	// 登録したヒント
	std::vector<HINT> hints;

	// 表示中（またはフェードアウト中）のヒントの番号（-1 ならまだ一度も出していない）
	int current;

	// 開いているか（閉じたあとのフェードアウト中は false）
	bool isOpen;

	// 表示中のページ
	int page;

	// 開いてからのフレーム数
	int openFrame;

	// 下から上がってくる残り距離
	float slide;

	// ポーズを要求しているか
	bool isPauseRequested;

	// フォント
	int titleFont;
	int bodyFont;
	int footerFont;

	// 追加初期化
	void SubInit(void)override;

	// 追加更新
	void SubUpdate(void)override;

	// 追加描画
	void SubDraw(void)override;

	// 追加解放
	void SubRelease(void)override;

	// 出す条件を満たしたヒントを探して開く
	void CheckOpen(void);

	// 表示中の入力（ページ送り・閉じる）
	void UpdateInput(void);

	// ヒントを開く
	void Open(int index);

	// ヒントを閉じる
	void Close(void);

	// ポーズの要求・取り消し
	void RequestPause(void);
	void ReleasePause(void);

#pragma region 描画の部品

	// ウィンドウの枠と背景
	void DrawPanel(float left, float top)const;

	// タイトル
	void DrawTitle(float left, float top, const std::string& title)const;

	// 説明文
	void DrawBody(float left, float top, const PAGE& pageData)const;

	// 画像
	void DrawImage(float left, float top, int image)const;

	// 下の段（ページ番号・ボタン）
	void DrawFooter(float left, float top, int pageNum)const;

	/// <summary>
	/// 強調つきの1行を描く（* で囲んだ部分を強調色にする）
	/// </summary>
	/// <param name="x">左端</param>
	/// <param name="y">上端</param>
	/// <param name="line">1行の文字列</param>
	void DrawLineWithHighlight(float x, float y, const std::string& line)const;

	// 文字の幅
	float TextWidth(const std::string& text, int font)const;

#pragma endregion
};
