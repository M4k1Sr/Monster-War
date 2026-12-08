#pragma once

#include "../Common/ActorBase/ActorBase.h"

class Player;
class UiBase;

// UIをまとめて管理するクラス
// ・各UIは子アクター（AddChildActor）として持つ
// ・シーンには UiManager を1つ AddActor するだけでOK
class UiManager
	: public ActorBase
{
public:

	/// <summary>
	/// コンストラクタ
	/// </summary>
	/// <param name="player">UIが参照するプレイヤー</param>
	UiManager(const Player& player);

	// デストラクタ
	~UiManager(void)override = default;

	// 読み込み処理（ここで最初から出しておくUIを生成する）
	void Load(void)override;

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

	// UIが参照するプレイヤー
	const Player* player;

	// Init が済んでいるか（済んだあとに追加したUIは個別に Init する）
	bool isInitialized;

	// 追加初期化
	void SubInit(void)override;

protected:

	// 描画タイプは常に Ui（ActorBase::Update で毎フレーム戻されるため）
	ACTOR_DRAW_TYPE DefaultDrawType(void)const override { return ACTOR_DRAW_TYPE::Ui; }

	// マネージャー自身は何も描かないのでシェーダーを生成しない
	void DefaultCreateShader(void)override {}
};
