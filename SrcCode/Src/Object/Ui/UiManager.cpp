#include "UiManager.h"

#include "UiBase.h"

#include "../../Scene/ActorUseDefine.h"

#include "../Player/Player.h"

#include "UiResource/StaminaUi.h"
//#include "HpUi/HpUi.h"
//#include "BossHpUi/BossHpUi.h"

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
		AddChildActor(new StaminaUi(*player));
		//AddChildActor(new HpUi(*player));
	}

#pragma endregion

	// 他のアクターを参照するUIもここに足していく
	// 例）if (const EnemyManager* enemy = ActorSerch<EnemyManager>(actors)) { ... }
}
