#pragma once
#include "hud/HudShape.h"
#include "param/GameParam.h"

class BattleCharacter;

/**
 * 速度 Lv が変わった瞬間の画面の演出。Game が持つ
 * 上がったら画面をシアンで一瞬光らせ、下がったら画面の端を赤くにじませて乱す（被弾・落下で減速したのを伝える）
 * メーターの数字・光・衝撃波は SpeedMeter が出す
 */
class LevelUpFlash
{
public:
	/** 見るプレイヤーを受け取り、光の絵を作る（借りているだけ） */
	void Init(const BattleCharacter* player);
	/** Lv が変わったら演出を始め、少しずつ消す（毎フレーム Game の Update から呼ぶ） */
	void Update();
	/** 出ている間だけ描く（毎フレーム Game の Render から、HUD より前に呼ぶ） */
	void Draw(RenderContext& rc);
	/** 演出を消して、今の Lv を覚え直す（最初からやり直すとき。Lv が 1 に戻っても Lv ダウンの演出を出さないように） */
	void Reset();

private:
	const HudParam& m_hudParam = nsGameParam::Get().hud;	///< 調整値（Assets/param/hud.json）

	const BattleCharacter* m_player = nullptr;		///< 見るプレイヤー（借りているだけ）
	SpriteRender m_flash;							///< 画面いっぱいの光
	HudShape m_downEdge;							///< Lv ダウンの画面の端の赤いにじみ（Assets/shader/hudLevelDown.fx）
	float m_flashTimer = 0.0f;						///< 光が消えるまでの残り時間（秒）
	float m_downTimer = 0.0f;						///< 赤いにじみが消えるまでの残り時間（秒）
	int m_lastLevel = 0;							///< 前のフレームの Lv（変わった瞬間を知るため）
};
