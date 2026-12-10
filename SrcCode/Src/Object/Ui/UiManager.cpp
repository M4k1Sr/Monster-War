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
#pragma region プレイヤー関連

	if (const Player* player = ActorSerch<Player>(actors)) {

		// 操作ボタンのアイコン（プロンプトと下部ガイドで共有する）
		auto buttonIcon = std::make_shared<ButtonIcon>();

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

	// 他のアクターを参照するUIもここに足していく
	// 例）if (const EnemyManager* enemy = ActorSerch<EnemyManager>(actors)) { ... }
}
