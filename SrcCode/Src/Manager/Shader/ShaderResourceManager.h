#pragma once

#include <map>
#include <string>

#include "ShaderTypeDefine.h"

class ShaderResourceManager
{
private:

	static ShaderResourceManager* ins;

	ShaderResourceManager() :
		vertexShaderList(),
		pixelShaderList()
	{
	}
	~ShaderResourceManager() = default;

public:

	static void CreateIns(void) { if (ins == nullptr)ins = new ShaderResourceManager(); }
	static ShaderResourceManager& GetIns(void) { return *ins; }
	static void DeleteIns(void) {
		if (ins != nullptr) {
			ins->ReleaseAllShader();
			delete ins;
			ins = nullptr;
		}
	}


	// 頂点シェーダーの生成
	void CreateVertexShader(VERTEX_SHADER_TYPE type);

	// 頂点シェーダーの取得
	int GetVertexShader(VERTEX_SHADER_TYPE type);

	// 頂点シェーダーの解放
	void ReleaseVertexShader(VERTEX_SHADER_TYPE type);

	// 頂点シェーダーを全て解放する
	void ReleaseAllVertexShader(void);


	// ピクセルシェーダーの生成
	void CreatePixelShader(PIXEL_SHADER_TYPE type);

	// ピクセルシェーダーの取得
	int GetPixelShader(PIXEL_SHADER_TYPE type);

	// ピクセルシェーダーの解放
	void ReleasePixelShader(PIXEL_SHADER_TYPE type);

	// ピクセルシェーダーを全て解放する
	void ReleaseAllPixelShader(void);


	// 全てのシェーダーの解放
	void ReleaseAllShader(void);

private:

	// シェーダーの名前をパスへ
	std::string ShaderNameToPath(const std::string& shaderName) {
		return "Data/Shader/" + shaderName + ".cso";
	}

	// 頂点シェーダーの名前テーブル
	const std::map<VERTEX_SHADER_TYPE, std::string> VERTEX_SHADER_NAME_TABLE = {

	#pragma region デフォルト
		{
			VERTEX_SHADER_TYPE::Default1Frame,
			"DefaultVS_1Frame"
		},
		{
			VERTEX_SHADER_TYPE::Default4Frame,
			"DefaultVS_4Frame"
		},
		{
			VERTEX_SHADER_TYPE::Default8Frame,
			"DefaultVS_8Frame"
		},
		{
			VERTEX_SHADER_TYPE::DefaultNMap1Frame,
			"DefaultVS_NMap1Frame"
		},
		{
			VERTEX_SHADER_TYPE::DefaultNMap4Frame,
			"DefaultVS_NMap4Frame"
		},
		{
			VERTEX_SHADER_TYPE::DefaultNMap8Frame,
			"DefaultVS_NMap8Frame"
		},
	#pragma endregion

	#pragma region リムライト
		{
			VERTEX_SHADER_TYPE::ModelDamageFlash1Frame,
			"ModelDamageFlashVS_1Frame"
		},
		{
			VERTEX_SHADER_TYPE::ModelDamageFlash4Frame,
			"ModelDamageFlashVS_4Frame"
		},
		{
			VERTEX_SHADER_TYPE::ModelDamageFlash8Frame,
			"ModelDamageFlashVS_8Frame"
		},
		{
			VERTEX_SHADER_TYPE::ModelDamageFlashNMap1Frame,
			"ModelDamageFlashVS_NMap1Frame"
		},
		{
			VERTEX_SHADER_TYPE::ModelDamageFlashNMap4Frame,
			"ModelDamageFlashVS_NMap4Frame"
		},
		{
			VERTEX_SHADER_TYPE::ModelDamageFlashNMap8Frame,
			"ModelDamageFlashVS_NMap8Frame"
		},
	#pragma endregion

	#pragma region ダメージ（モデル）
		{
			VERTEX_SHADER_TYPE::RimLight1Frame,
			"RimLightVS_1Frame"
		},
		{
			VERTEX_SHADER_TYPE::RimLight4Frame,
			"RimLightVS_4Frame"
		},
		{
			VERTEX_SHADER_TYPE::RimLight8Frame,
			"RimLightVS_8Frame"
		},
		{
			VERTEX_SHADER_TYPE::RimLightNMap1Frame,
			"RimLightVS_NMap1Frame"
		},
		{
			VERTEX_SHADER_TYPE::RimLightNMap4Frame,
			"RimLightVS_NMap4Frame"
		},
		{
			VERTEX_SHADER_TYPE::RimLightNMap8Frame,
			"RimLightVS_NMap8Frame"
		},
	#pragma endregion

	#pragma region ゴール
		{
			VERTEX_SHADER_TYPE::GoalField1Frame,
			"GoalFieldVS_1Frame"
		},
		{
			VERTEX_SHADER_TYPE::GoalField4Frame,
			"GoalFieldVS_4Frame"
		},
		{
			VERTEX_SHADER_TYPE::GoalField8Frame,
			"GoalFieldVS_8Frame"
		},
		{
			VERTEX_SHADER_TYPE::GoalFieldNMap1Frame,
			"GoalFieldVS_NMap1Frame"
		},
		{
			VERTEX_SHADER_TYPE::GoalFieldNMap4Frame,
			"GoalFieldVS_NMap4Frame"
		},
		{
			VERTEX_SHADER_TYPE::GoalFieldNMap8Frame,
			"GoalFieldVS_NMap8Frame"
		},
	#pragma endregion

		// ワープホール
		{
			VERTEX_SHADER_TYPE::WarpHole,
			"WarpHoleVS"
		},

		// 水面
		{
			VERTEX_SHADER_TYPE::Water,
			"WaterVS"
		},

		// スカイボックス
		{
			VERTEX_SHADER_TYPE::SkyBox,
			"SkyBoxVS"
		},
	};

	// 頂点シェーダー
	std::map<VERTEX_SHADER_TYPE, int> vertexShaderList;


	// ピクセルシェーダーの名前テーブル
	const std::map<PIXEL_SHADER_TYPE, std::string> PIXEL_SHADER_NAME_TABLE = {

		// デフォルト
		{
			PIXEL_SHADER_TYPE::Default,
			"DefaultPS"
		},

		// リムライト
		{
			PIXEL_SHADER_TYPE::RimLight,
			"RimLightPS"
		},

		// ダメージ（モデル）
		{
			PIXEL_SHADER_TYPE::ModelDamageFlash,
			"ModelDamageFlashPS"
		},

		// ゴール
		{
			PIXEL_SHADER_TYPE::GoalField,
			"GoalFieldPS"
		},

		// ワープホール
		{
			PIXEL_SHADER_TYPE::WarpHole,
			"WarpHolePS"
		},


		// ワープホールのディゾルブ処理
		{
			PIXEL_SHADER_TYPE::WarpDissolve,
			"WarpDissolvePS"
		},

		// 水面
		{
			PIXEL_SHADER_TYPE::Water,
			"WaterPS"
		},

	#pragma region ポストエフェクト

		// ブラウン管
		{
			PIXEL_SHADER_TYPE::CRT,
			"CRT_PS"
		},

		// 集中線
		{
			PIXEL_SHADER_TYPE::FocusLines,
			"FocusLinesPS"
		},

		// 集中線
		{
			PIXEL_SHADER_TYPE::UnderWater,
			"UnderWaterPS"
		},

		// ゴゴゴゴ…エフェクト
		{
			PIXEL_SHADER_TYPE::Menacing,
			"MenacingPS"
		},

		// 炎ポストエフェクト
		{
			PIXEL_SHADER_TYPE::PurpleFlame,
			"PurpleFlamePS"
		},

		// ダメージフラッシュポストエフェクト
		{
			PIXEL_SHADER_TYPE::DamageFlash,
			"DamageFlashPS"
		},

		// 時間停止ポストエフェクト
		{
			PIXEL_SHADER_TYPE::TimeFreeze,
			"TimeFreezePS"
		},

		// 照準ポストエフェクト
		{
			PIXEL_SHADER_TYPE::AimCrosshair,
			"AimCrosshairPS"
		},

	#pragma endregion

		// スカイボックス
		{
			PIXEL_SHADER_TYPE::SkyBox,
			"SkyBoxPS"
		},

	};

	// ピクセルシェーダー
	std::map<PIXEL_SHADER_TYPE, int> pixelShaderList;
};