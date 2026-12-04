#pragma once
#include "hud/HudShape.h"
#include "hud/HudText.h"
#include "hud/JapaneseText.h"
#include "scene/MenuSelector.h"
#include "param/GameParam.h"

class InputManager;

/**
 * ポーズのメニュー（再開・やり直す（チェックポイントから）・設定・タイトルに戻る）。文字は日本語。ゲームの画面を暗くして、真ん中に並べる
 * 選ぶ・決めるだけを受け持ち、決めた後に何をするかは Game が決める。Game が持つ
 */
class PauseMenu
{
public:
	/** 選んだもの */
	enum class Choice : int
	{
		None,			///< まだ決めていない
		Resume,			///< 再開
		Checkpoint,		///< チェックポイントからやり直す
		Settings,		///< 設定画面を開く
		Title,			///< タイトルへ戻る
	};

	/** 文字と板を作る */
	void Init();
	/** 開いたときに呼ぶ（いちばん上の「再開」を選んだ状態にする） */
	void Open();
	/** 入力を見て選ぶ。決めたら、その Choice を返す（B・Start は「再開」） */
	Choice Update(const InputManager& input);
	/** 描く予約をする（毎フレーム、開いている間だけ Game の Render から呼ぶ） */
	void Draw(RenderContext& rc);

private:
	static constexpr int ITEM_NUM = 4;					///< 並べるものの数
	const HudParam& m_hudParam = nsGameParam::Get().hud;	///< 調整値（Assets/param/hud.json）

	MenuSelector m_selector;							///< 今どれを選んでいるか
	HudShape m_dim;										///< ゲームの画面を暗くする板（Assets/shader/hudFill.fx）
	HudShape m_cursor;									///< 選んでいるものの下の帯（チュートリアルの帯と同じ見た目）
	HudText m_header;									///< 「PAUSE」
	JapaneseText m_items[ITEM_NUM];						///< 「再開」「やり直す」「設定」「タイトルに戻る」
	JapaneseText m_guide;								///< 「[A] 決定　[B] 戻る」
};
