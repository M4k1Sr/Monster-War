#pragma once

#include "../SceneBase.h"

class WindZone;

class TitleScene : public SceneBase
{
public:

	TitleScene();
	~TitleScene()override = default;

private:

#pragma region 主要関数再定義

	// 読み込み
	void SubPostLoad(void)override;

	// 更新
	void SubPostUpdate(void)override;

	// UI描画
	void SubUiDraw(void)override;

#pragma endregion

	void CreateCamera(void)override;

	// スカイボックスを使用する
	bool UseSkyBox(void)const override { return true; }

	// 操作対象
	ActorBase* operatorObject;

	// 風の情報
	std::vector<WindZone*> windZones;

	// タイトル画像
	int imgTitle;

	// タイトルロゴ
	int imgTitleLogo;

	// 当たり判定管理は使用しない
	bool UseCollisionManager(void)const override { return false; }
};