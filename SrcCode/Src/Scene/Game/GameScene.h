#pragma once

#include"../SceneBase.h"

class WindZone;

class GameScene : public SceneBase
{
public:
	GameScene();
	~GameScene()override = default;

private:

#pragma region 主要関数再定義

	// 読み込み
	void SubPostLoad(void)override;

	// 初期化
	void SubPostInit(void)override;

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

	// 捜索対象
	ActorBase* targetObject;

	// 風の情報
	std::vector<WindZone*> windZones;

};