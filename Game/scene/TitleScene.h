#pragma once
#include "hud/HudShape.h"
#include "hud/HudText.h"
#include "system/GamePrefetcher.h"
#include "param/GameParam.h"
#include <array>

class Fade;
class Game;

/**
 * タイトル画面（企画書の「スタート」の絵）
 * 主人公の手（3D。title_arms.tkm）が持った携帯端末（3D。title_tablet.tkm）の画面にコードが流れ、グリッチしたロゴと「> PRESS ANY BUTTON_」が出る
 * カメラは主人公の目の位置（原点）。画面の中身は 2D なので、3D の端末の画面の四隅を画面の上の位置に直して、そこへ重ねる
 * どれかのボタンを押すと親指で画面を押し、画面へ寄っていき、画面が光って吸い込まれ、マゼンタの通路を落ちて（ダイブ）、ゲームが始まる
 * main が最初に作り、リザルトとポーズからも戻ってくる
 */
class TitleScene : public IGameObject
{
public:
	bool Start() override;
	void Update() override;
	void Render(RenderContext& rc) override;

private:
	/** 今どこまで進んだか */
	enum class Phase : int
	{
		Idle,		///< 押されるのを待っている
		Tap,		///< 親指で押している
		Zoom,		///< 画面へ寄っていく
		Flash,		///< 画面が白く光る
		Dive,		///< 通路を落ちていく
		Leave,		///< 黒くしてゲームへ移る
	};

	/** カメラとライトを決め、腕・端末・背景の 3D モデルを作る */
	void InitModels();
	/** 3D の端末の画面が、画面の上のどこに映るかを出す（2D の中身をそこへ重ねるため）。カメラを決めた後に呼ぶ */
	void CalcPanelRect();
	/** Zoom の間、カメラを端末の画面へ前進させる。毎フレーム呼ぶ */
	void UpdateZoomCamera();
	/** phase に進み、その経過時間を 0 にする */
	void ChangePhase(const Phase phase);
	/** 画面の中のコードの文字を、時間に合わせて作り直す（打ち込むように 1 文字ずつ出す・数字を変える） */
	void UpdateCode();
	/** 端末の画面の中（コード・ロゴ・PRESS ANY BUTTON）を描く。alpha で全体を薄くする。panelScale で位置と大きさを大きくする（寄っていく間） */
	void DrawPanel(RenderContext& rc, const float alpha, const float panelScale);
	/** 端末のまわりに浮かぶ数字を描く。panelScale で外へ広げる（寄っていく間、まわりの数字が後ろへ流れて見える） */
	void DrawFloatingDigits(const float panelScale);
	/** ダイブ中に、真ん中から外へ飛んでいく数字を描く */
	void DrawDiveDigits();
	/** ダイブ中に落ちていく主人公の絵を描く。progress はダイブの進み（0〜1） */
	void DrawDiveHero(RenderContext& rc, const float progress);

private:
	static constexpr int CODE_LINE_NUM = 8;				///< 画面の中のコードの行の数（上に 4 行、下に 4 行）
	static constexpr int FLOAT_DIGIT_NUM = 6;			///< 端末のまわりに浮かぶ数字の数
	static constexpr int DIVE_DIGIT_NUM = 14;			///< ダイブ中に飛んでいく数字の数
	const TitleParam& m_param = nsGameParam::Get().title;	///< 調整値（Assets/param/title.json）

	Fade* m_fade = nullptr;				///< 画面を黒くする係（main が作ったものを借りる）
	Phase m_phase = Phase::Idle;		///< 今どこまで進んだか
	float m_time = 0.0f;				///< 出てからの秒数
	float m_phaseTime = 0.0f;			///< 今の Phase になってからの秒数
	float m_codeRefreshTimer = 0.0f;	///< 変わる数字を作り直すまでの残り（秒）
	Game* m_game = nullptr;				///< ダイブ中に作り始めたゲーム（準備ができたか聞き、Begin を呼ぶ。消すのはゲーム自身）
	GamePrefetcher m_prefetcher;		///< ゲームで使う JSON と重い tkm を、タイトルの間に別スレッドで読んでおく係

	/** titleBack.fx に渡す値（titleBack.fx の BackCb と同じ並び） */
	struct BackConstant
	{
		float time = 0.0f;			///< 経過時間（秒）
		float pad[3] = {};			///< 16 バイトにそろえるための詰め物
	};

	ModelRender m_arms;					///< 端末を持つ主人公の腕と手（title_arms.tkm。Blender でポーズを付けた静止モデル。titleArms.fx）
	ModelRender m_tablet;				///< 端末（title_tablet.tkm。紺にシアンの縁。titleTablet.fx）
	ModelRender m_back;					///< 背景の板（title_back.tkm。titleBack.fx）
	BackConstant m_backConstant;		///< 背景に渡す値
	Vector2 m_panelCenter;				///< 端末の画面の中心が映る位置（ピクセル。画面の中央が 0,0）
	Vector2 m_panelSize;				///< 端末の画面が映る大きさ（ピクセル）
	Vector2 m_touchPosition;			///< 親指の先が映る位置（輪を出す）
	float m_panelBaseHeight = 0.0f;		///< 寄る前の、端末の画面が映る高さ（ピクセル）。今の高さと比べて、2D の中身を何倍にするかを出す
	HudShape m_panel;					///< 端末の画面（Assets/shader/titlePanel.fx）
	HudShape m_touch;					///< 親指のまわりの輪（Assets/shader/titleTouch.fx）
	HudShape m_glitch;					///< ロゴに重ねる帯（Assets/shader/titleGlitch.fx）
	HudShape m_dive;					///< ダイブの通路（Assets/shader/titleDive.fx）
	std::array<HudText, CODE_LINE_NUM> m_code;			///< 画面の中のコードの行
	std::array<std::string, CODE_LINE_NUM> m_codeText;	///< コードの行の、全部打ち終わったときの文字
	SpriteRender m_logo;				///< ロゴの本番の版（logo_final.DDS。画像生成 AI で作り、D:\my\05_Assets\02_OVERFLOW\logo\ai の black_to_alpha.py で黒を透明にした）
	SpriteRender m_logoGlitch;			///< ロゴのグリッチ版（logo_glitch.DDS。作り方は同じ）
	SpriteRender m_diveHero;			///< ダイブ中に落ちていく主人公の後ろ姿（dive_hero.DDS。D:\my\05_Assets\02_OVERFLOW\title\dive_chibi.py で作った）
	HudText m_press;					///< 「> PRESS ANY BUTTON_」
	std::array<HudText, FLOAT_DIGIT_NUM> m_floatDigits;	///< 端末のまわりに浮かぶ数字
	std::array<HudText, DIVE_DIGIT_NUM> m_diveDigits;	///< ダイブ中に飛んでいく数字
};
