#pragma once

// 頂点シェーダーの種類
enum class VERTEX_SHADER_TYPE
{
    // デフォルト
    Default1Frame,
    Default4Frame,
    Default8Frame,
    DefaultNMap1Frame,
    DefaultNMap4Frame,
    DefaultNMap8Frame,

    // リムライト
    RimLight1Frame,
    RimLight4Frame,
    RimLight8Frame,
    RimLightNMap1Frame,
    RimLightNMap4Frame,
    RimLightNMap8Frame,

    // ダメージ（モデル）
    ModelDamageFlash1Frame,
    ModelDamageFlash4Frame,
    ModelDamageFlash8Frame,
    ModelDamageFlashNMap1Frame,
    ModelDamageFlashNMap4Frame,
    ModelDamageFlashNMap8Frame,

    // ゴール
    GoalField1Frame,
    GoalField4Frame,
    GoalField8Frame,
    GoalFieldNMap1Frame,
    GoalFieldNMap4Frame,
    GoalFieldNMap8Frame,

    // 水面
    Water,


    // スカイボックス
    SkyBox,

    // ワープホール
    WarpHole,
};

// ピクセルシェーダーの種類
enum class PIXEL_SHADER_TYPE
{
    // デフォルト
    Default,

    // リムライト
    RimLight,

    // ダメージ（モデル）
    ModelDamageFlash,

    // ゴール
    GoalField,

    // 水面
    Water,

    // ワープホール
    WarpHole,

    // ワープ吸い込み
    WarpDissolve,

#pragma region ポストエフェクト

    // グレースケールポストエフェクト
    GrayScale,

    // ブラウン管ポストエフェクト
    CRT,

    // 集中線ポストエフェクト
    FocusLines,

    // 水中ポストエフェクト
    UnderWater,

    // ゴゴゴゴ…エフェクト
    Menacing,

    // 炎ポストエフェクト
    PurpleFlame,

    // ダメージフラッシュポストエフェクト
    DamageFlash,

	// 時間停止ポストエフェクト
    TimeFreeze,

	// 照準ポストエフェクト
    AimCrosshair,

#pragma endregion

    // スカイボックス
    SkyBox,
};

// 頂点タイプ
enum SHADER_VERTEX_TYPE
{
    Frame1,
    Frame4,
    Frame8,
    NMapFrame1,
    NMapFrame4,
    NMapFrame8,
};