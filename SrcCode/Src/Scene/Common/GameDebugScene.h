#pragma once

#include "../../pch.h"

#include<functional>

#include"../SceneBase.h"

#include"../SceneManager.h"

#include "../../Manager/Camera/MultifuncCamera/MultifuncCamera.h"

#include"../../Manager/Input/InputManager.h"
#include"../../Manager/Sound/SoundManager.h"

#include "../../Utility/Utility.h"

class GameDebugScene : public SceneBase
{
public:
	GameDebugScene(MultifuncCamera& camera, std::function<void(void)>CameraReset, std::function<void(void)>TopUpdate) : SceneBase(),
		camera(camera),
		TopUpdate(std::move(TopUpdate)),
		CameraReset(std::move(CameraReset))
	{
	}
	~GameDebugScene() = default;

private:

#pragma region 主要関数再定義
	// 初期化
	void SubPostInit(void)override {
		camera.ChangeModeFree(Deg2Rad(2.0f), 10.0f, camera.GetPos(), camera.GetAngle());

		// 止めるのではなく一時停止（抜けるときにPausePlayで再開できるように）
		Snd::GetIns().Pause();
	}

	// 更新
	void SubPostUpdate(void)override {

		const auto& topUpdateKey = Key::GetIns().GetInfo(KEY_TYPE::DEBUG_MODE_TOPUPDATE);

		// 押した瞬間に再開、押している間は下のシーンを更新、離した瞬間に一時停止
		if (topUpdateKey.down) { Snd::GetIns().PausePlay(); }
		if (topUpdateKey.now) { TopUpdate(); }
		if (topUpdateKey.up) { Snd::GetIns().Pause(); }

		camera.Update();

		if (
			Key::GetIns().GetInfo(KEY_TYPE::DEBUG_MODE_SWITCH).down ||
			Key::GetIns().GetInfo(KEY_TYPE::PAUSE).down
			) {
			SceneManager::GetIns().PopScene();
		}
	}
	// 終了
	void SubPreRelease(void) { CameraReset(); Snd::GetIns().PausePlay(); }
#pragma endregion

	bool IsUseLoadingScreen(void)const { return false; }

	// 当たり判定管理は使用しない
	bool UseCollisionManager(void)const override { return false; }

	MultifuncCamera& camera;

	std::function<void(void)>TopUpdate;
	std::function<void(void)>CameraReset;
};