#include "Stage.h"

#include "../../Utility/Utility.h"

#include "../Common/Collider/BoxCollider.h"
#include "../Common/Collider/MeshCollider.h"

#include "../Common/Shader/DefaultShader.h"
#include "../Common/Shader/RimLightShader.h"
#include "../Common/Shader/WaterShader.h"

Stage::Stage()
{
}

void Stage::Load(void)
{
#pragma region オブジェクト設定

	// 動的オブジェクトとしての処理を有効にする
	SetColliderMobility(COLLIDER_MOBILITY::Static);

	// 当たり判定による押し出しを有効にする
	SetContactResponseEnabled(true);

#pragma endregion


#pragma region モデル設定

	// モデルの読み込み
	trans.LoadModel("Stage/Stage");

	// モデルのスケール設定
	trans.scale.x = 6.0f;
	trans.scale.z = 6.0f;

	// モデルの中心点のズレの補正
	trans.centerDiff = Vector3(0.0f, -688.0f, 0.0f) * trans.scale;

	// モデルの角度のズレの補正
	trans.SetLocalRotation(Quaternion::FromRotationY(Deg2Rad(180.0f)));

#pragma endregion

#pragma region コライダーの生成

	AddCollider(new BoxCollider(COLLIDER_TAG::Stage, Vector3(20000, 1000, 20000), Vector3::Yonly(-1148.0f)));

	// 壁（判定専用フレーム「Col_Wall」）
	const int wallFrame = MV1SearchFrame(trans.model, "Col_Wall");
	if (wallFrame >= 0) {

		MV1SetFrameVisible(trans.model, wallFrame, false);
		// 壁フレームのみを対象にメッシュコライダーを生成
		MeshCollider* wall = new MeshCollider(COLLIDER_TAG::Stage, trans.model, wallFrame);

		// ここで三角形とBVHを作る（InitBuildChunksより前に済ませる）
		if (!wall->SetupFromModel(trans.model, wallFrame)) {
			printfDx("Stage: Col_Wall の三角形が取得できません\n");
		}

		AddCollider(wall);

	}
	else {
		// フレームが見つからない＝モデル差し替え忘れ or 名前違い
		printfDx("Stage: Col_Wall フレームが見つかりません\n");
	}

#pragma endregion

}

void Stage::SubUpdate(void)
{
}