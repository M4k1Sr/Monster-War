#include "UiManager.h"

#include "UiBase.h"

#include "../../Scene/ActorUseDefine.h"

#include "../Player/Player.h"

#include <memory>

#include "../Enemy/EnemyManager.h"
#include "../Enemy/IceGeira/IceGeira.h"

#include "UiResource/StaminaUi.h"
#include "UiResource/PlayerHpUi.h"
#include "UiResource/BossHpUi.h"
#include "UiResource/ButtonIcon.h"
#include "UiResource/SkillPromptUi.h"
#include "UiResource/BottomGuideUi.h"
#include "UiResource/HintUi.h"

UiManager::UiManager(std::vector<ActorBase*>& actors) :
	ActorBase(),
	actors(actors),
	isInitialized(false)
{
	SetDrawType(ACTOR_DRAW_TYPE::Ui);
}

void UiManager::AddUi(UiBase* ui)
{
	if (ui == nullptr) { return; }

	// 子アクターとして登録（この中で Load が呼ばれる）
	AddChildActor(ui);

	// すでに Init が終わっているなら、このUIだけ個別に初期化
	if (isInitialized) { ui->Init(); }
}

void UiManager::SubInit(void)
{
	// Ui生成
	CreateUis();

	isInitialized = true;
}

void UiManager::CreateUis(void)
{
	// 操作ボタンのアイコン（プロンプト・下部ガイド・ヒントで共有する）
	auto buttonIcon = std::make_shared<ButtonIcon>();

	const Player* player = ActorSerch<Player>(actors);

#pragma region プレイヤー関連

	if (player != nullptr) {
		AddChildActor(new StaminaUi(*player));
		AddChildActor(new PlayerHpUi(*player));
		AddChildActor(new SkillPromptUi(*player, buttonIcon));
		AddChildActor(new BottomGuideUi(*player, buttonIcon));
	}

#pragma endregion

#pragma region ボス関連

	// エネミーマネージャーの子アクターからボスを探す
	if (EnemyManager* enemyManager = ActorSerch<EnemyManager>(actors)) {
		for (ActorBase* enemy : enemyManager->GetChildActors()) {
			if (const IceGeira* boss = dynamic_cast<IceGeira*>(enemy)) {
				AddChildActor(new BossHpUi(*boss));
				break;
			}
		}
	}

#pragma endregion

#pragma region ヒント（ほかのUIより上に描くので最後に追加する）

	if (player != nullptr) {
		HintUi* hint = new HintUi(buttonIcon);
		AddChildActor(hint);
		RegisterHints(*hint, *player);
	}

#pragma endregion
}

void UiManager::RegisterHints(HintUi& hint, const Player& player)
{
	using ID = HintUi::HINT_ID;
	using PAGE = HintUi::PAGE;

	// ※ 説明文の中を * で囲むと強調色になる
	// ※ 説明文は1ページ6行まで（それ以上だと下の段と重なる）

#pragma region スカイライズ（地上で使える状態が少し続いたら）

	hint.AddHint(
		ID::SkyRise,
		"スカイライズ",
		{
			PAGE{
				{
					"地上で*スカイライズ*を使うと、",
					"足元に上昇気流を起こして",
					"一気に空高く舞い上がれます。",
					"",
					"上昇しきったら*パラセール*を開いて",
					"空中から戦いましょう。",
				},
				"Data/Image/Ui/Hint/SkyRise.png",
				KEY_TYPE::PlayerSkyRise,
				"長押しで上昇",
			},
		},
		// frame は呼ばれるたびに数える（mutable で中身を書き換えられるようにする）
		[&player, frame = 0]() mutable {
			frame = (player.IsGroundFree() && player.IsSkyRiseReady()) ? frame + 1 : 0;
			return frame >= SKYRISE_HINT_WAIT;
		}
	);

#pragma endregion

#pragma region 前進スキル（初めて滑空したら）

	hint.AddHint(
		ID::Storm,
		"前進スキル",
		{
			PAGE{
				{
					"滑空中に*前進スキル*を使うと、",
					"背後から突風を起こして",
					"向いている方向へ一気に進めます。",
					"",
					"ボスに近づきたいときや",
					"攻撃をかわしたいときに使いましょう。",
				},
				"Data/Image/Ui/Hint/Storm.png",
				KEY_TYPE::PlayerStorm,
				"前進スキル",
			},
		},
		[&player, frame = 0]() mutable {
			frame = player.IsGliding() ? frame + 1 : 0;
			return frame >= STORM_HINT_WAIT;
		}
	);

#pragma endregion


	hint.AddHint(
		ID::Bow,
		"弓矢",
		{
			PAGE{
				{
					"滑空中でも*弓*を構えて",
					"矢を放つことができます。",
					"",
					"長く引き絞るほど",
					"*強い矢*を放てます。",
				},
				"Data/Image/Ui/Hint/Bow.png",
				KEY_TYPE::PlayerBow,
				"長押しで構える・離して放つ",
			},
			PAGE{
				{
					"ボスの体にある*弱点*を狙いましょう。",
					"",
					"弱点は穴の*正面*から撃たないと",
					"矢が当たりません。",
					"回り込んで、穴がこちらを向いた",
					"瞬間を狙いましょう。",
				},
				"Data/Image/Ui/Hint/BowWeakPoint.png",
			},
		},
		[&player, frame = 0]() mutable {
			const bool ok = HintUi::IsSeen(HintUi::HINT_ID::Storm) && player.IsGliding();
			frame = ok ? frame + 1 : 0;
			return frame >= BOW_HINT_WAIT;
		}
	);

}
