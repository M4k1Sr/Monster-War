#pragma once

#include <vector>

#include "../SceneBase.h"

// ゲームクリア画面
// ボスを倒した後にフェード付きで切り替わる、普通の（全画面の）シーン
class GameClearScene : public SceneBase
{
public:
	GameClearScene();
	~GameClearScene()override = default;

private:

	// 演出の段階
	enum class PHASE
	{
		Title,		// 「GAME CLEAR」が浮かび上がる
		Message,	// 「THANK YOU FOR PLAYING」が出る
		Wait,		// 「PRESS ENTER」点滅、入力待ち
		Decided,	// 決定済み（シーン遷移待ち）
	};

	// 背景で降る雪の粒
	struct Snow
	{
		float x = 0.0f;
		float y = 0.0f;
		float speed = 0.0f;		// 落ちる速さ
		float radius = 0.0f;	// 大きさ
		float swayPhase = 0.0f;	// 横揺れのずれ（粒ごとにバラバラに揺らす）
	};

#pragma region 定数

	// 各演出にかけるフレーム数
	static constexpr int TITLE_FRAME = 60;
	static constexpr int MESSAGE_FRAME = 45;

	// 文字が下から上がってくる距離（ピクセル）
	static constexpr int TEXT_RISE = 30;

	// 「PRESS ENTER」の点滅周期（フレーム）
	static constexpr int BLINK_PERIOD = 60;

	// 「GAME CLEAR」の文字サイズ
	static constexpr int TITLE_FONT_SIZE = 110;

	// 表示位置（画面中央からのずらし量）
	static constexpr int TITLE_OFFSET_Y = -160;
	static constexpr int MESSAGE_OFFSET_Y = 0;
	static constexpr int PRESS_OFFSET_Y = 180;

	// 雪の数
	static constexpr int SNOW_NUM = 120;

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

	// 雪の粒を作り直す（isRandomY = trueなら画面のどこか、falseなら画面の上から）
	void ResetSnow(Snow& snow, bool isRandomY);

	// 雪の更新と描画
	void UpdateSnow(void);
	void DrawSnow(void);

	// 浮き上がり演出付きで、画面の横中央に文字を描く（rate：0.0〜1.0）
	void DrawRiseText(int baseY, float rate, const char* str, unsigned int color, int fontHandle);

	// 画面の横中央に文字を描く
	void DrawStringCenter(int y, const char* str, unsigned int color, int fontHandle, unsigned int edgeColor = 0x000000);

	// frame / max を 0.0〜1.0 に収めて返す
	float Rate(int frame, int max)const;

	// 今の段階
	PHASE phase;

	// 今の段階に入ってからの経過フレーム
	int phaseFrame;

	// シーン開始からの経過フレーム（点滅・雪の揺れ用）
	int totalFrame;

	// 「GAME CLEAR」用のフォント（このシーンで作って、このシーンで消す）
	int titleFont;

	// その他の文字用のフォント（FontManagerの物を借りるだけ。消さない）
	int messageFont;

	// 雪
	std::vector<Snow> snows;
};
