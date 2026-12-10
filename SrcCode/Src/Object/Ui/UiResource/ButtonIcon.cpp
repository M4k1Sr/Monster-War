#include "ButtonIcon.h"

#include <DxLib.h>
#include <string>

ButtonIcon::ButtonIcon(void)
{
	// ※ InputManager::Init のキー割り当てと合わせること
	//    （割り当てを変えたら、ここの画像も変える）
	Add(KEY_TYPE::PlayerSkyRise, "Pad_X.png", "Key_Space.png");	// スカイライズ / パラセール開閉
	Add(KEY_TYPE::PlayerStorm, "Pad_B.png", "Key_R.png");			// ストーム（空中の前進スキル）
	Add(KEY_TYPE::PlayerBow, "Pad_RT.png", "Key_E.png");			// 弓
	Add(KEY_TYPE::PlayerFastDash, "Pad_A.png", "Key_Shift.png");	// 全力ダッシュ
	Add(KEY_TYPE::Enter, "Pad_B.png", "Key_Space.png");			// 決定（ヒントの「次へ」）
	Add(KEY_TYPE::Cancel, "Pad_A.png", "Key_Esc.png");			// キャンセル（ヒントの「閉じる」）
}

ButtonIcon::~ButtonIcon(void)
{
	for (const ICON& icon : icons) {
		if (icon.padHandle != -1) { DeleteGraph(icon.padHandle); }
		if (icon.keyHandle != -1) { DeleteGraph(icon.keyHandle); }
	}
	icons.clear();
}

float ButtonIcon::Draw(KEY_TYPE key, float centerX, float centerY, float height)const
{
	const int handle = GetHandle(key);
	if (handle == -1) { return 0.0f; }

	const float width = GetWidth(key, height);
	if (width <= 0.0f) { return 0.0f; }

	DrawExtendGraphF(
		centerX - width * 0.5f, centerY - height * 0.5f,
		centerX + width * 0.5f, centerY + height * 0.5f,
		handle, TRUE
	);

	return width;
}

float ButtonIcon::GetWidth(KEY_TYPE key, float height)const
{
	const int handle = GetHandle(key);
	if (handle == -1) { return 0.0f; }

	int w = 0, h = 0;
	GetGraphSize(handle, &w, &h);
	if (h <= 0) { return 0.0f; }

	// 縦横比を保ったまま高さを合わせる
	return height * static_cast<float>(w) / static_cast<float>(h);
}

void ButtonIcon::Add(KEY_TYPE key, const char* padFile, const char* keyFile)
{
	const std::string dir = DIR;

	ICON icon;
	icon.key = key;
	icon.padHandle = LoadGraph((dir + padFile).c_str());
	icon.keyHandle = LoadGraph((dir + keyFile).c_str());

	icons.push_back(icon);
}

int ButtonIcon::GetHandle(KEY_TYPE key)const
{
	// 最後に触ったのがパッドならパッドの画像（true = コントローラー）
	const bool isPad = Input::GetIns().LastInputKinds();

	for (const ICON& icon : icons) {
		if (icon.key != key) { continue; }
		return isPad ? icon.padHandle : icon.keyHandle;
	}
	return -1;
}
