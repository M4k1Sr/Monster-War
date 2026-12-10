#pragma once

#include <vector>

#include "../Common/ActorBase/ActorBase.h"

class UiBase;
class HintUi;
class Player;

// UIをまとめて管理するクラス
// ・各UIは子アクター（AddChildActor）として持つ
// ・シーンのアクター一覧を受け取り、Init のタイミングで必要なアクターを探してUIを生成する
//   （Init 時点ではシーンの全アクターが追加済みなので、AddActor の順番に依存しない）
class UiManager
	: public ActorBase
{
public:

	/// <summary>
	/// コンストラクタ
	/// </summary>
	/// <param name="actors">シーンのアクター一覧（UIが参照するアクターを探すのに使う）</param>
	UiManager(std::vector<ActorBase*>& actors);

	// デストラクタ
	~UiManager(void)override = default;

	// 読み込み処理（UIの生成は SubInit で行うのでここでは何もしない）
	void Load(void)override {}

	/// <summary>
	/// 途中からUIを追加する（ボス戦開始時のボスHPなど）
	/// </summary>
	/// <param name="ui">追加するUI（new したもの。解放は UiManager が行う）</param>
	void AddUi(UiBase* ui);

	/// <summary>
	/// 指定した型のUIを取得する
	/// </summary>
	/// <returns>見つからなければ nullptr</returns>
	template<class T>
	T* GetUi(void)const
	{
		for (ActorBase* child : GetChildActors()) {
			if (T* ui = dynamic_cast<T*>(child)) { return ui; }
		}
		return nullptr;
	}

private:

	// シーンのアクター一覧
	std::vector<ActorBase*>& actors;

	// Init が済んでいるか（済んだあとに AddUi したUIは個別に Init する）
	bool isInitialized;

	// 追加初期化（ここでUIを生成する）
	void SubInit(void)override;

	// 各UIの生成
	void CreateUis(void);

	// ヒントの登録
	void RegisterHints(HintUi& hint, const Player& player);

	// ヒントを出すまでの待ちフレーム
	static constexpr int SKYRISE_HINT_WAIT = 60;	// 地上で使える状態が続いたら
	static constexpr int STORM_HINT_WAIT = 30;		// 滑空が続いたら
	static constexpr int BOW_HINT_WAIT = 180;		// 前進スキルのヒントを見たあと、滑空が続いたら

protected:

	// ポーズ中（ヒント表示中など）もUIは動かす
	bool IsUpdateWhilePaused(void)const override { return true; }

	// 描画タイプは常に Ui（ActorBase::Update で毎フレーム戻されるため）
	ACTOR_DRAW_TYPE DefaultDrawType(void)const override { return ACTOR_DRAW_TYPE::Ui; }

	// マネージャー自身は何も描かないのでシェーダーを生成しない
	void DefaultCreateShader(void)override {}
};
