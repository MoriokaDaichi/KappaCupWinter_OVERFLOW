#pragma once
#include "param/GameParam.h"

class BattleCharacter;

/**
 * 速さの画面の演出（集中線と、画面の端の色）。速度 Lv が上がるほど濃くなる（Lv3 の手前から出る）。Game が持つ
 * どちらも画像（スプライト）で描く。画像は D:\my\05_Assets\02_OVERFLOW\hud\speed\gen_speed_sprites.ps1 で作った
 * 集中線: 線の場所が違う 4 枚を次々に切り替え、1 枚ごとに大きめから縮めて、線が真ん中へ流れて見せる。速いほど 2 枚目も重ねる
 * 端の色: 真ん中が透明で端ほど濃い白い画像に、色を掛ける。ふだんは暗いマゼンタ、OVERDRIVE 中は暗いシアン
 */
class SpeedLines
{
public:
	/** 見るプレイヤーを受け取り、画像を読む（借りているだけ） */
	void Init(const BattleCharacter* player);
	/** 強さを決め、絵を切り替える（毎フレーム Game の Update から呼ぶ） */
	void Update();
	/** 描く（毎フレーム Game の Render から、HUD より前に呼ぶ） */
	void Draw(RenderContext& rc);
	/** 演出を消す（最初からやり直すとき） */
	void Reset();

private:
	/** 集中線の 1 枚を、今の大きさ・向き・色で更新する */
	void UpdateLine(SpriteRender& sprite, const float phase, const bool isFlipped, const float alpha);

	static constexpr int FRAME_COUNT = 4;					///< 集中線の画像の枚数（speed_lines_0〜3.DDS）
	const HudParam& m_hudParam = nsGameParam::Get().hud;	///< 調整値（Assets/param/hud.json）
	static constexpr float FLIP_DEGREE = 180.0f;			///< 裏返すときに回す角度（同じ絵が続いても違って見えるように）

	const BattleCharacter* m_player = nullptr;				///< 見るプレイヤー（借りているだけ）
	std::array<SpriteRender, FRAME_COUNT> m_lines;			///< 集中線の画像（1 枚目の重ねにも 2 枚目の重ねにも使う）
	SpriteRender m_vignette;								///< 端の色の画像
	float m_strength = 0.0f;								///< 強さ（0〜1。速さの目標へゆっくり近づける）
	float m_overdrive = 0.0f;								///< OVERDRIVE の色にする割合（0〜1）
	float m_frameTimer = 0.0f;								///< 今の集中線を出してからの秒数
	float m_frameTime = m_hudParam.speedLines.slowFrameTime;					///< 今の切り替える間隔（秒）
	int m_frame = 0;										///< 1 枚目の重ねに使う集中線の番号
	bool m_isFlipped = false;								///< 今の集中線を裏返しているか
	bool m_isVisible = false;								///< 今のフレームで描くか
};
