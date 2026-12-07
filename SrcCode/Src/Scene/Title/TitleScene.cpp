#include "TitleScene.h"

#include "../../Utility/Utility.h"

#include "../../Application/Application.h"

#include "../../Manager/Input/InputManager.h"
#include "../../Manager/Sound/SoundManager.h"
#include "../../Manager/Font/FontManager.h"

#include "../../Manager/Camera/TitleCamera/TitleCamera.h"

#include "TitlePlayer.h"

#include "../../Object/Stage/Wind/WindMill.h"

#include "../../Object/Stage/Stage.h"

#include "../SceneManager.h"

#include "../ActorUseDefine.h"

namespace
{
	// タイトルのプレイヤーが飛ぶ位置（ステージに合わせて調整してね）
	const Vector3 TITLE_PLAYER_POS = Vector3(150.0f, 1300.0f, 0.0f);

	// プレイヤーの向き（ラジアン）
	const float TITLE_PLAYER_YAW = Deg2Rad(0.0f);

	// カメラが向く方向（プレイヤーの向き＋この角度。180で真正面から撮る）
	const float TITLE_CAMERA_YAW = TITLE_PLAYER_YAW + Deg2Rad(180.0f);
	// 注視点からカメラまでの距離
	const float TITLE_CAMERA_DISTANCE = 200.0f;
	// 注視点からのカメラの高さ
	const float TITLE_CAMERA_HEIGHT = 0.0f;
}

TitleScene::TitleScene() : SceneBase()
{
}

void TitleScene::SubPostLoad(void)
{
	// 音声のシーン切り替え
	Snd::GetIns().ChangeScene("Title");

	imgTitle = LoadGraph("Data/Image/Title.png");

	imgTitleLogo = LoadGraph("Data/Image/TitleLogo.png");

	AddActor(new Stage);

	// タイトル用プレイヤー（入力なし・重力なし・バネで浮いてる）
	operatorObject = new TitlePlayer(TITLE_PLAYER_POS, TITLE_PLAYER_YAW);
	AddActor(operatorObject);

	//// 背景の風車（見た目用。タイトルでは風の問い合わせはしない）
	//const WindMillParam windMills[] = {

	//	{Vector3{-2500.0f,-610.0f,-2200.0f},Vector3{},0.15f,10000.0f,1500.0f },
	//	{Vector3{3100.0f,-610.0f,1700.0f},Vector3{},0.15f,10000.0f,1500.0f },
	//	{Vector3{-2500.0f,-610.0f,1700.0f},Vector3{},0.15f,10000.0f,1500.0f },
	//	{Vector3{3100.0f,-610.0f,-2200.0f},Vector3{},0.15f,10000.0f,1500.0f },
	//};

	//for (const auto& p : windMills) {
	//	AddActor(new WindMill(p));
	//}
}

void TitleScene::SubPostUpdate(void)
{
	// ゲーム終了処理
	if (Input::GetIns().GetInfo(KEY_TYPE::End).down) {
		App::GetIns().GameEnd();
	}

	// 決定
	if (Input::GetIns().GetInfo(KEY_TYPE::Enter).down) {
		SceneManager::GetIns().ChangeSceneFade(SCENE_ID::StageSelect);
	}
}

void TitleScene::SubUiDraw(void)
{
	DrawStringToHandle(0, 0, "タイトル", 0xffffff, Font::GetIns().GetFont(FontKinds::Marumiya40));

	//DrawRotaGraph(Application::SCREEN_SIZE_X_HALF, Application::SCREEN_SIZE_Y_HALF,1,0, imgTitle, true);
	DrawRotaGraph(Application::SCREEN_SIZE_X_HALF + 500, Application::SCREEN_SIZE_Y_HALF/1.5, 1, 0, imgTitleLogo, true);
}

void TitleScene::CreateCamera(void)
{
	// プレイヤー本体じゃなくて「揺れの中心」を追う、入力なしのタイトル専用カメラ
	TitleCamera* titleCamera = new TitleCamera(
		&ActorSerch<TitlePlayer>(actors)->GetBasePos(),
		TITLE_CAMERA_YAW,
		TITLE_CAMERA_DISTANCE,
		TITLE_CAMERA_HEIGHT
	);

	// プレイヤーを画面の右下寄りに映す
	titleCamera->SetScreenOffset(100.0f, -50.0f);

	camera = titleCamera;
}
