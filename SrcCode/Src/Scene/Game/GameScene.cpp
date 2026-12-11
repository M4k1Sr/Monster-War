#include "GameScene.h"

#include "../../Utility/Utility.h"

#include "../../Application/Application.h"

#include "../../Manager/TimeScale/TimeScale.h"
#include "../../Manager/Input/InputManager.h"
#include "../../Manager/Sound/SoundManager.h"
#include "../../Manager/Font/FontManager.h"

#include "../../Manager/Collision/CollisionManager.h"

#include "../../Manager/Camera/FollowRemote/FollowRemoteCamera.h"
#include "../../Manager/Camera/FollowAction/FollowActionCamera.h"
#include "../../Manager/Camera/FollowYaw/FollowYawCamera.h"

#include "../SceneManager.h"

#include "../ActorUseDefine.h"

#include "../Common/PostEffect/CRTPostEffect/CRTPostEffect.h"
#include "../Common/PostEffect/FocusLinesPostEffect/FocusLinesPostEffect.h"

#include "../../Object/Common/DebugObject/BoxDebugObject.h"
#include "../../Object/Common/DebugObject/SphereDebugObject.h"
#include "../../Object/Common/DebugObject/CapsuleDebugObject.h"
#include "../../Object/Common/DebugObject/MeshDebugObject.h"

#include "../../Object/Player/Player.h"

#include "../../Object/Enemy/Enemymanager.h"

#include "../../Object/Stage/Stage.h"

#include "../../Object/Stage/Wind/WindMill.h"
#include "../../Object/Stage/Wind/WindZone.h"
#include "../../Object/Stage/Wind/WindInfo.h"

#include "../../Object/Water.h"

#include "../../Object/Ui/UiManager.h"
#include "../../Manager/Effect/EffectManager.h"

GameScene::GameScene() : SceneBase()
{
}

void GameScene::SubPostLoad(void)
{
	Snd::GetIns().ChangeScene("Game");

	//AddActor(new BoxDebugObject(Vector3(20000, 0, 20000), Vector3::Yonly(-500), false));

	//AddActor(new CapsuleDebugObject(Vector3(50, 0, 0), Vector3(-50, 0, 0), 50.0f, Vector3(), true, true, true, 50, true));

	AddActor(new Stage);

	// 敵の生成
	AddActor(new EnemyManager);

	// プレイヤー
	operatorObject = new Player();
	AddActor(operatorObject);

	// プレイヤー座標渡し
	ActorSerch<EnemyManager>(actors)->SetPlayerPos(&operatorObject->GetTrans().pos);

	// プレイヤーに敵管理クラスを渡す（これを追加）
	ActorSerch<Player>(actors)->SetEnemyManager(ActorSerch<EnemyManager>(actors));

	// プレイヤーに真下レイの関数を渡す（追加）
	ActorSerch<Player>(actors)->SetGroundRay(
		[this](const Vector3& origin, float length) {
			GroundInfo info;

			CollisionManager* col = GetCollision();
			if (col == nullptr) { return info; }

			// 真下へレイを飛ばす（プレイヤー自身のコライダーは判定対象外）
			const RaycastHit hit = col->Raycast(origin, Vector3::Yonly(-1.0f), length);
			if (!hit.IsHit()) { return info; }

			info.hit = true;
			info.distance = hit.distance;
			info.point = hit.point;
			info.normal = hit.normal;
			info.tag = hit.collider->GetTag();
			return info;
		}
	);

	// 風を起こすための風車
	const WindMillParam windMills[] = {

		{Vector3{-5000.0f,-610.0f,-4400.0f},Vector3{},0.15f,20000.0f,3000.0f },
		{Vector3{6200.0f,-610.0f,3400.0f},Vector3{},0.15f,20000.0f,3000.0f },
		{Vector3{-5000.0f,-610.0f,3400.0f},Vector3{},0.15f,20000.0f,3000.0f },
		{Vector3{6200.0f,-610.0f,-4400.0f},Vector3{},0.15f,20000.0f,3000.0f }, 
	};

	for (const auto& p : windMills) {
		WindMill* windMill = new WindMill(p);

		AddActor(windMill);

		// 風車が出している風を受け取る
		WindZone* windZone = windMill->GetWindZone();
		if (windZone != nullptr) { windZones.push_back(windZone); }
	}

	// ストームも受け取る
	WindZone* stormWind = ActorSerch<Player>(actors)->GetStormWind();
	if (stormWind != nullptr) { windZones.push_back(stormWind); }

	// スカイライズの上昇気流も、風の問い合わせに入れる
	WindZone* skyRiseWind = ActorSerch<Player>(actors)->GetSkyRiseWind();
	if (skyRiseWind != nullptr) { windZones.push_back(skyRiseWind); }

	// プレイヤーに「この座標でどれだけ風を受けるか」を聞く関数を渡す
	ActorSerch<Player>(actors)->SetWindQuery(
		[this](const Vector3& pos)
		{
			WindInfo info;

			for (WindZone* zone : windZones)
			{
				if (zone == nullptr) { continue; }
				if (!zone->IsInside(pos)) { continue; }

				info.force += zone->GetWindForce(pos);
				info.maxRiseSpeed = (std::max)(info.maxRiseSpeed, zone->GetMaxRiseSpeed());
				info.isInside = true;
			}

			return info;
		}
	);

	// エフェクト（パーティクル）管理
	AddActor(new EffectManager);

	AddActor(new UiManager(actors));

//
//#ifdef _DEBUG
//	// 物理挙動の確認用オブジェクト（Debugビルドのみ）
//	// プレイヤーの前方に置く。体当たりして、押し出し・質量差・摩擦を確認できる
//	AddActor(new BoxDebugObject(Vector3(120.0f), Vector3(-300.0f, 200.0f, -600.0f)));      // 動く箱（質量10）
//	AddActor(new BoxDebugObject(Vector3(300.0f, 200.0f, 300.0f), Vector3(300.0f, 300.0f, -800.0f)));  // 大きい箱
//	AddActor(new SphereDebugObject(80.0f, Vector3(0.0f, 300.0f, -900.0f)));                // 転がる球
//	AddActor(new BoxDebugObject(Vector3(800.0f, 300.0f, 60.0f), Vector3(0.0f, 0.0f, -1400.0f))); // 動かない壁
//#endif

	//AddActor(new Water);

	//for (int i = 0; i < 50; i++) {
	//	AddActor(new SphereDebugObject(50.0f, Vector3::Xonly(10.0f * 25 - (10.0f * i))));
	//	AddActor(new SphereDebugObject(50.0f, Vector3::Zonly(10.0f * 25 - (10.0f * i))));
	//}
}

void GameScene::SubPostInit(void)
{
	//AddPostEffect(new FocusLinesPostEffect(1.5f, 18.0f, 100.0f));

	// BGM再生（SubPostLoadは非同期ロード中なので、ロード完了後のここで鳴らす）
	Snd::GetIns().Play("BGM");
}

void GameScene::SubPostUpdate(void)
{
	// ゲーム終了処理
	if (Input::GetIns().GetInfo(KEY_TYPE::End).down) {
		SceneManager::GetIns().ChangeSceneFade(SCENE_ID::Title);
	}

	// 決定
	if (CheckHitKey(KEY_INPUT_RSHIFT) == 1) {
		SceneManager::GetIns().ChangeSceneFade(SCENE_ID::GameClear);
	}
}

void GameScene::SubUiDraw(void)
{
	DrawStringToHandle(0, 0, "ゲーム", 0xffffff, Font::GetIns().GetFont(FontKinds::Marumiya40));

}

void GameScene::CreateCamera(void)
{
	camera = new FollowActionCamera(&ActorSerch<Player>(actors)->GetTrans().pos);
}