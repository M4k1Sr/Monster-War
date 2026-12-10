#pragma once

// ゲームのポーズ状態
// ・Request で止めて、Release で戻す（呼んだ回数を数えるので、複数から止めても大丈夫）
// ・ポーズ中は SceneBase::Update で、IsUpdateWhilePaused() が true のアクターだけ更新される
class PauseState
{
public:

	// ポーズを要求する
	static void Request(void) { count++; }

	// ポーズの要求を取り消す
	static void Release(void) { if (count > 0) { count--; } }

	// ポーズ中か
	static bool IsPaused(void) { return count > 0; }

	// 強制的に解除する（シーン切り替え時など）
	static void Reset(void) { count = 0; }

private:

	// ポーズを要求している数
	static inline int count = 0;
};
