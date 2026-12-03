#pragma once
#include "hud/HudShape.h"
#include "hud/HudText.h"
#include "hud/JapaneseText.h"
#include "param/GameParam.h"

class BattleCharacter;

/**
 * 各要素が初めて出る場所で、短い案内を画面の上のほうに数秒出す（tutorial.json）。Hud が持つ
 * 斜めに切った紺の帯が左から伸び、日本語の文字が 1 文字ずつ打ち出される。帯の左上に小さな帯（タブ）を付け、「GUIDE 3/8」を出す
 * 案内は z の小さい順に並んでいる（起動時に GameParam が確かめる）ので、「次の案内」を 1 つ見ていれば足りる
 */
class TutorialHud
{
public:
	/** 見るプレイヤーを受け取る（借りているだけ） */
	void Init(const BattleCharacter* player);
	/** プレイヤーが次の案内の場所を越えたら出し、出している時間を進める（毎フレーム Hud の Update から呼ぶ） */
	void Update();
	/** 出している間だけ描く（毎フレーム Hud の Draw から呼ぶ） */
	void Draw(RenderContext& rc);
	/** 最初の案内からやり直す（最初からやり直すとき）。チェックポイントへ戻すときは呼ばない（同じ案内を二度出さないため） */
	void Reset();

private:
	const HudParam& m_hudParam = nsGameParam::Get().hud;	///< 調整値（Assets/param/hud.json）
	static constexpr int LABEL_LENGTH = 11;				///< 「GUIDE 10/10」までの文字数

	const BattleCharacter* m_player = nullptr;			///< 見るプレイヤー（借りているだけ）
	int m_nextIndex = 0;								///< まだ出していない案内のうち、いちばん手前のものの番号
	int m_shownIndex = -1;								///< 今出している案内の番号（-1 なら出していない）
	float m_elapsed = 0.0f;								///< 今の案内を出してからの秒数
	HudShape m_panel;									///< 帯（Assets/shader/hudTutorial.fx）
	HudShape m_tab;										///< 「GUIDE 3/8」を載せるタブ（帯と同じシェーダー）
	JapaneseText m_text;								///< 案内の文字（日本語）
	HudText m_label;									///< 「GUIDE 3/8」
};
