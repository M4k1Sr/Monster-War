#pragma once

#include <vector>

#include "../../../Manager/Input/InputManager.h"

// 操作ボタンのアイコン画像をまとめて持つクラス
// ・最後に触った入力機器（パッド / キーボード）に合わせて画像を切り替える
// ・キーの割り当ては InputManager::Init と合わせておくこと
// ・複数のUIで共有するので、UiManager で1つだけ作って shared_ptr で渡す
class ButtonIcon
{
public:

	// コンストラクタ（ここで画像を読み込む）
	ButtonIcon(void);

	// デストラクタ（ここで画像を解放する）
	~ButtonIcon(void);

	// 画像ハンドルを持つのでコピー禁止
	ButtonIcon(const ButtonIcon&) = delete;
	ButtonIcon& operator=(const ButtonIcon&) = delete;

	/// <summary>
	/// 指定キーのアイコンを描く（幅は画像の縦横比から自動で決まる）
	/// </summary>
	/// <param name="key">描きたいキー</param>
	/// <param name="centerX">中心X（スクリーン座標）</param>
	/// <param name="centerY">中心Y（スクリーン座標）</param>
	/// <param name="height">描く高さ（ピクセル）</param>
	/// <returns>描いた幅（画像がなければ 0）</returns>
	float Draw(KEY_TYPE key, float centerX, float centerY, float height)const;

	/// <summary>
	/// 指定の高さで描いたときの幅を取得する
	/// </summary>
	/// <param name="key">キー</param>
	/// <param name="height">描く高さ（ピクセル）</param>
	/// <returns>幅（画像がなければ 0）</returns>
	float GetWidth(KEY_TYPE key, float height)const;

private:

	// 1つのキーに対応するアイコン
	struct ICON
	{
		KEY_TYPE key;

		// パッド用の画像
		int padHandle;

		// キーボード用の画像
		int keyHandle;
	};

	// 画像のフォルダ
	static constexpr const char* DIR = "Data/Image/Ui/Button/";

	// 登録したアイコン
	std::vector<ICON> icons;

	/// <summary>
	/// アイコンを登録する
	/// </summary>
	/// <param name="key">キー</param>
	/// <param name="padFile">パッド用の画像ファイル名</param>
	/// <param name="keyFile">キーボード用の画像ファイル名</param>
	void Add(KEY_TYPE key, const char* padFile, const char* keyFile);

	// 今の入力機器に合わせた画像ハンドルを取得（見つからなければ -1）
	int GetHandle(KEY_TYPE key)const;
};
