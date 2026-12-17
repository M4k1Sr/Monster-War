#pragma once

#include "../SceneBase.h"

// ゲームオーバー画面
// ゲームシーンの上にPushして重ねる「オーバーレイ型」のシーン。
// 下のゲームシーンは描画だけ続けて、更新は止める（＝画面が止まったまま暗くなる）
class GameOverScene : public SceneBase
{
public:
	GameOverScene();
	~GameOverScene()override = default;

#pragma region シーンスタック設定

	// 下のゲームシーンを描画する（死んだリンクが後ろに見えたまま）
	bool IsLowerSceneDraw(void)const override { return true; }

	// 下のゲームシーンは更新しない（敵も時間も止まる）
	bool IsLowerSceneUpdate(void)const override { return false; }

	// 軽いシーンなのでローディング画面は使わない（Pushした瞬間に表示される）
	bool IsUseLoadingScreen(void)const override { return false; }

#pragma endregion

private:

	// 演出の段階
	enum class PHASE
	{
		Darken,		// 画面がじわっと暗くなる
		Text,		// 「GAME OVER」が浮かび上がる
		Select,		// 選択肢
		Decided,	// 決定済み（シーン遷移待ち）
	};

	// 選択肢
	enum class MENU
	{
		Continue,	// その場からやり直す（ゲームシーンを作り直す）
		Title,		// タイトルへ戻る

		Max,
	};

#pragma region 定数

	// 暗くなるのにかけるフレーム数
	static constexpr int DARKEN_FRAME = 60;
	// 暗幕の最大の濃さ（255だと真っ黒。少し残すと後ろが見えてゼルダっぽい）
	static constexpr int DARKEN_ALPHA_MAX = 170;

	// 文字が浮かび上がるのにかけるフレーム数
	static constexpr int TEXT_FRAME = 45;
	// 文字が下から上がってくる距離（ピクセル）
	static constexpr int TEXT_RISE = 30;

	// 選択中の項目が点滅する周期（フレーム）
	static constexpr int BLINK_PERIOD = 60;

	// 「GAME OVER」の文字サイズ
	static constexpr int TITLE_FONT_SIZE = 96;

	// 表示位置（画面中央からのずらし量）
	static constexpr int TITLE_OFFSET_Y = -150;
	static constexpr int MENU_OFFSET_Y = 60;
	static constexpr int MENU_SPACE_Y = 60;

#pragma endregion

#pragma region 主要関数再定義

	// 読み込み
	void SubPostLoad(void)override;

	// 更新
	void SubPostUpdate(void)override;

	// UI描画
	void SubUiDraw(void)override;

	// 解放
	void SubPostRelease(void)override;

#pragma endregion

	// 当たり判定管理は使用しない
	bool UseCollisionManager(void)const override { return false; }

	// 段階を切り替える（経過フレームも0に戻す）
	void ChangePhase(PHASE next);

	// 選択肢の更新
	void UpdateSelect(void);

	// 決定したときの処理
	void Decide(void);

	// 画面の横中央に文字を描く
	void DrawStringCenter(int y, const char* str, unsigned int color, int fontHandle, unsigned int edgeColor = 0x000000);

	// frame / max を 0.0〜1.0 に収めて返す
	float Rate(int frame, int max)const;

	// 今の段階
	PHASE phase;

	// 今の段階に入ってからの経過フレーム
	int phaseFrame;

	// シーン開始からの経過フレーム（点滅用）
	int totalFrame;

	// 選んでいる項目
	int selectIndex;

	// 「GAME OVER」用のフォント（このシーンで作って、このシーンで消す）
	int titleFont;

	// 選択肢用のフォント（FontManagerの物を借りるだけ。消さない）
	int menuFont;
};
