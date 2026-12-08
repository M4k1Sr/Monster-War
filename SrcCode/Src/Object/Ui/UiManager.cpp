#include "UiManager.h"

#include "UiBase.h"

#include "../Player/Player.h"

// 各UI（作ったら include を追加）
//#include "StaminaUi/StaminaUi.h"
//#include "HpUi/HpUi.h"
//#include "BossHpUi/BossHpUi.h"

UiManager::UiManager(const Player& player) :
	ActorBase(),
	player(&player),
	isInitialized(false)
{
	// マネージャー自身はモデルを持たないので、UI描画グループに入れておく
	// （最初の Update までの分。以降は DefaultDrawType() で維持される）
	SetDrawType(ACTOR_DRAW_TYPE::Ui);
}

void UiManager::Load(void)
{
	// 最初から表示しておくUIを生成
	// ※ 追加した順に更新・描画される（後に追加したものほど手前に描かれる）

	//AddChildActor(new StaminaUi(*player));
	//AddChildActor(new HpUi(*player));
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
	// ※ ActorBase::Init では SubInit のあとに子アクターの Init が呼ばれる
	isInitialized = true;
}
