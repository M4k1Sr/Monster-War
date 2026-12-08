#pragma once

#include "../Common/ActorBase/ActorBase.h"

struct Vector2;

// UIの中間基底クラス
// ・描画タイプを Ui にする
// ・3D用のデフォルトシェーダーを使わない
// ・透明度（フェードイン／フェードアウト）を共通で管理する
class UiBase
	: public ActorBase
{
protected:

	// ※ コンストラクタは protected：UiBase 単体では new できず、派生クラスからのみ生成できる

	// デフォルトコンストラクタ
	UiBase(void);
	// パラメーターを外部から読み込む場合に使うコンストラクタ
	UiBase(const std::string& parameterPath);

public:

	// デストラクタ
	~UiBase(void)override = default;

	// 読み込み処理（モデルを使わないUIが多いので空にしておく。必要なら派生でoverride）
	void Load(void)override {}

#pragma region 表示・非表示

	// フェードインで表示する
	void Show(void) { targetAlpha = ALPHA_MAX; }

	// フェードアウトで非表示にする
	void Hide(void) { targetAlpha = 0; }

	/// <summary>
	/// フェードなしで透明度をすぐに変える
	/// </summary>
	/// <param name="value">0〜255</param>
	void SetAlphaImmediate(int value);

	// 現在の透明度を取得
	int GetAlpha(void)const { return alpha; }

	// 少しでも見えているか（alpha が 0 より大きいか）
	bool IsVisible(void)const { return alpha > 0; }

#pragma endregion

protected:

#pragma region 定数

	// 透明度の最大値
	static constexpr int ALPHA_MAX = 255;

	// フェード速度の初期値（1フレームに変化する透明度）
	static constexpr int DEFAULT_FADE_SPEED = 15;

#pragma endregion

	// 描画タイプは常に Ui
	// （ActorBase::Update で毎フレーム DefaultDrawType() に戻されるため、override で固定する）
	ACTOR_DRAW_TYPE DefaultDrawType(void)const override { return ACTOR_DRAW_TYPE::Ui; }

	// UIは3Dモデル用のデフォルトシェーダーを使わないので生成しない
	void DefaultCreateShader(void)override {}

	/// <summary>
	/// 目標の透明度を設定する（この値に向かってフェードする）
	/// </summary>
	/// <param name="value">0〜255</param>
	void SetTargetAlpha(int value);

	/// <summary>
	/// フェード速度を設定する
	/// </summary>
	/// <param name="speed">1フレームに変化する透明度（1以上）</param>
	void SetFadeSpeed(int speed);

	// 透明度を適用したブレンドを開始する（派生クラスの SubDraw の最初で呼ぶ）
	void BeginBlend(void)const;

	// ブレンドを元に戻す（派生クラスの SubDraw の最後で必ず呼ぶ）
	void EndBlend(void)const;

	/// <summary>
	/// ワールド座標をスクリーン座標に変換する
	/// </summary>
	/// <param name="worldPos">変換したいワールド座標</param>
	/// <param name="outScreenPos">変換後のスクリーン座標（戻り値が false のときは更新しない）</param>
	/// <returns>true = 画面に映る位置、false = カメラの後ろ・描画範囲外</returns>
	bool WorldToScreen(const Vector3& worldPos, Vector2& outScreenPos)const;

private:

	// 現在の透明度（0〜255）
	int alpha;

	// 目標の透明度（0〜255）
	int targetAlpha;

	// 1フレームに変化する透明度
	int fadeSpeed;

	// 中間基底クラス用の追加更新（フェード処理）
	void BaseUpdate(void)override;
};
