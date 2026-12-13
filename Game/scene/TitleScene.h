#pragma once
#include "hud/HudShape.h"
#include "hud/HudText.h"
#include "hud/JapaneseText.h"
#include "hud/SettingsMenu.h"
#include "scene/MenuSelector.h"
#include "scene/MoviePlayer.h"
#include "scene/TitleArms.h"
#include "system/GamePrefetcher.h"
#include "param/GameParam.h"
#include <array>

class Fade;
class Game;

/**
 * タイトル画面（企画書の「スタート」の絵）
 * 主人公の手（3D。骨入りの title_arms_anim.tkm。TitleArms）が持った携帯端末（3D。title_tablet.tkm）の画面にコードが流れ、グリッチしたロゴと「> PRESS ANY BUTTON_」が出る
 * カメラは主人公の目の位置（原点）。画面の中身は 2D なので、3D の端末の画面の四隅を画面の上の位置に直して、そこへ重ねる
 * どれかのボタンを押すと、右の手の親指が画面を下から上へスワイプし（アニメーション）、画面が「ゲームスタート・設定」のメニューに変わる
 * ゲームスタートを選ぶと親指で押し、画面へ寄っていき、画面が光って吸い込まれ、マゼンタの通路を落ちて（ダイブ）、ゲームが始まる
 * 設定を選ぶと、端末の画面が視界いっぱいになるまで寄り、画面の中に設定を出す（閉じると元の距離へ戻る）
 * 起動して最初の 1 回だけ、先にオープニング動画（Assets/movie/opening.mp4）を流す。動画は真っ白で終わり、そこから
 * 「端末の画面に寄りきった所」から引いて（Zoom の逆）、真っ白な画面がいつもの中身に戻りながら Idle に着く。どのボタンでも飛ばせる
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
		Opening,	///< オープニング動画を流している（起動して最初の 1 回だけ）
		OpeningPull,	///< 動画の後、端末の画面に寄りきった所から元の位置へ引いている（Zoom の逆）
		Idle,		///< 押されるのを待っている（ロゴの画面）
		Swipe,		///< 親指で画面を左へスワイプして、メニューの画面へ変えている
		Menu,		///< メニュー（ゲームスタート・設定）で選ぶのを待っている
		SwipeBack,	///< 親指で画面を右へスワイプして、ロゴの画面へ戻している（メニューで B）
		Settings,	///< 端末へ寄って、画面の中に設定を出している（閉じると元の距離へ戻ってから Menu へ）
		Tap,		///< 親指でゲームスタートを押している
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
	/** OpeningPull の間、カメラを Zoom の終わりの位置から元の位置へ引く。引ききったら true */
	bool UpdateOpeningPullCamera();
	/** オープニング動画を止めて（飛ばしたときも）、OpeningPull へ進む。isSkipped なら短く引き、動画の音も止める */
	void StartOpeningPull(const bool isSkipped);
	/** Settings の間、設定を開いていれば端末へ寄せ、閉じていれば元の距離へ戻す。戻りきったら true */
	bool UpdateSettingsZoom(const float dt);
	/** カメラを、目（原点）から端末の画面へ向かう線の上で moveDistance だけ前に置き、視野角を viewAngle（度）にする。画面が映る位置も出し直す */
	void MoveCamera(const float moveDistance, const float viewAngle);
	/** 目（原点）から端末の画面の表までの距離（cm） */
	float GetScreenDistance() const;
	/** メニューの index 番目の項目が、画面の上で映る位置（寄っていく間も合うように、毎フレーム出す） */
	Vector2 GetMenuItemPosition(const int index, const float panelScale) const;
	/**
	 * 端末の画面の中身（ロゴの画面とメニューの画面）を、今の Phase でどのくらい見せるかを出す
	 * Alpha は濃さ（0〜1）、Offset は縦にずらす量（ピクセル。寄る前の大きさ。上がプラス）
	 */
	void CalcPageLook(float& logoAlpha, float& logoOffset, float& menuAlpha, float& menuOffset) const;
	/** スワイプで中身を入れ替える瞬間か（グリッチの帯を出す） */
	bool IsSwipeGlitch() const;
	/** 今のスワイプ（Swipe か SwipeBack）の秒数。親指のアニメーションが画面に当たっている長さに合わせて、向きごとに決める */
	float GetSwipeTime() const;
	/** 今のスワイプの、中身を入れ替える進み（0〜1） */
	float GetSwipeSwitchRate() const;
	/** 今のスワイプの進み（0〜1） */
	float GetSwipeRate() const;
	/** 親指の先（骨）が映る位置を出し、画面に当たっていれば光の跡の点を置く。カメラを動かし終えた後に毎フレーム呼ぶ */
	void UpdateThumb(const float dt);
	/** phase に進み、その経過時間を 0 にする */
	void ChangePhase(const Phase phase);
	/** 画面の中のコードの文字を、時間に合わせて作り直す（打ち込むように 1 文字ずつ出す・数字を変える） */
	void UpdateCode();
	/** 端末の画面の中のコードを描く。alpha で全体を薄くする。panelScale で位置と大きさを大きくする（寄っていく間） */
	void DrawCode(const float alpha, const float panelScale);
	/** ロゴの画面（ロゴ・PRESS ANY BUTTON）を描く。offsetY で縦にずらす（スワイプ） */
	void DrawLogoPage(RenderContext& rc, const float alpha, const float offsetY, const float panelScale);
	/** メニューの画面（ゲームスタート・設定と、操作の案内）を描く。offsetY で縦にずらす */
	void DrawMenuPage(RenderContext& rc, const float alpha, const float offsetY, const float panelScale);
	/** 親指の輪と、スワイプの光の跡を描く */
	void DrawTouch(const float panelScale);
	/** 端末のまわりに浮かぶ数字を描く。panelScale で外へ広げる（寄っていく間、まわりの数字が後ろへ流れて見える）。alpha で薄くする */
	void DrawFloatingDigits(const float panelScale, const float alpha);
	/** ダイブ中に、真ん中から外へ飛んでいく数字を描く */
	void DrawDiveDigits();
	/** ダイブ中に落ちていく主人公の絵を描く。progress はダイブの進み（0〜1） */
	void DrawDiveHero(RenderContext& rc, const float progress);

private:
	static constexpr int CODE_LINE_NUM = 8;				///< 画面の中のコードの行の数（上に 4 行、下に 4 行）
	static constexpr int FLOAT_DIGIT_NUM = 6;			///< 端末のまわりに浮かぶ数字の数
	static constexpr int DIVE_DIGIT_NUM = 14;			///< ダイブ中に飛んでいく数字の数
	static constexpr int MENU_ITEM_NUM = 2;				///< メニューの項目の数（ゲームスタート・設定）
	static constexpr int TRAIL_POINT_NUM = 40;			///< スワイプの光の跡の点の数（swipeTrailLifeTime ÷ swipeTrailInterval より多くする）
	static constexpr int MENU_GAME_START = 0;			///< メニューの「ゲームスタート」の番号
	static constexpr int MENU_SETTINGS = 1;				///< メニューの「設定」の番号
	const TitleParam& m_param = nsGameParam::Get().title;	///< 調整値（Assets/param/title.json）
	const TitleParam::Menu& m_menuParam = m_param.menu;	///< スワイプ・メニュー・設定へ寄る値（title.json の menu）
	const TitleParam::Opening& m_openingParam = m_param.opening;	///< オープニングの値（title.json の opening）

	Fade* m_fade = nullptr;				///< 画面を黒くする係（main が作ったものを借りる）
	Phase m_phase = Phase::Idle;		///< 今どこまで進んだか
	float m_time = 0.0f;				///< 出てからの秒数
	float m_phaseTime = 0.0f;			///< 今の Phase になってからの秒数
	float m_codeRefreshTimer = 0.0f;	///< 変わる数字を作り直すまでの残り（秒）
	Game* m_game = nullptr;				///< ダイブ中に作り始めたゲーム（準備ができたか聞き、Begin を呼ぶ。消すのはゲーム自身）
	GamePrefetcher m_prefetcher;		///< ゲームで使う JSON と重い tkm を、タイトルの間に別スレッドで読んでおく係
	MoviePlayer m_movie;				///< オープニング動画を流す係
	float m_openingPullTime = 0.0f;		///< 今の OpeningPull で引く秒数（飛ばしたときは短い）

	/** titleBack.fx に渡す値（titleBack.fx の BackCb と同じ並び） */
	struct BackConstant
	{
		float time = 0.0f;			///< 経過時間（秒）
		float pad[3] = {};			///< 16 バイトにそろえるための詰め物
	};

	TitleArms m_arms;					///< 端末を持つ主人公の腕と手（骨入り。親指でスワイプするアニメーション）
	ModelRender m_tablet;				///< 端末（title_tablet.tkm。紺にシアンの縁。titleTablet.fx）
	ModelRender m_back;					///< 背景の板（title_back.tkm。titleBack.fx）
	BackConstant m_backConstant;		///< 背景に渡す値
	Vector2 m_panelCenter;				///< 端末の画面の中心が映る位置（ピクセル。画面の中央が 0,0）
	Vector2 m_panelSize;				///< 端末の画面が映る大きさ（ピクセル）
	Vector2 m_touchPosition;			///< 親指の先（骨）が映る位置（輪を出す。UpdateThumb で毎フレーム出す）
	float m_panelBaseHeight = 0.0f;		///< 寄る前の、端末の画面が映る高さ（ピクセル）。今の高さと比べて、2D の中身を何倍にするかを出す
	HudShape m_panel;					///< 端末の画面（Assets/shader/titlePanel.fx）
	HudShape m_touch;					///< 親指のまわりの輪（Assets/shader/titleTouch.fx）
	HudShape m_glitch;					///< ロゴに重ねる帯（Assets/shader/titleGlitch.fx）
	HudShape m_dive;					///< ダイブの通路（Assets/shader/titleDive.fx）
	std::array<HudShape, TRAIL_POINT_NUM> m_trailDots;	///< スワイプの光の跡の点（Assets/shader/titleSwipe.fx。1 つの板は 1 フレームに 1 回しか描けないので点の数だけ持つ）
	std::array<Vector2, TRAIL_POINT_NUM> m_trailPoints;	///< 光の跡の点の位置（親指の先が通った所）
	std::array<float, TRAIL_POINT_NUM> m_trailAges;		///< 光の跡の点を置いてからの秒数（swipeTrailLifeTime で消える）
	int m_trailNext = 0;				///< 次に光の跡の点を置く番号（いちばん古い点を上書きする）
	float m_trailTimer = 0.0f;			///< 次に光の跡の点を置くまでの残り（秒）
	HudShape m_menuCursor;				///< メニューの選んでいる項目の下の帯（ポーズと同じ hudTutorial.fx）
	std::array<JapaneseText, MENU_ITEM_NUM> m_menuItems;	///< 「ゲームスタート」「設定」
	JapaneseText m_menuGuide;			///< 「[A] 決定　[B] 戻る」
	MenuSelector m_menuSelector;		///< メニューで今どれを選んでいるか
	SettingsMenu m_settingsMenu;		///< 端末の画面の中に出す設定画面
	bool m_isSettingsOpen = false;		///< 設定を開いているか（閉じた後も、元の距離へ戻るまでは Settings のまま）
	float m_settingsZoom = 0.0f;		///< 設定を開くために寄った進み（0〜1。時間に比例）
	std::array<HudText, CODE_LINE_NUM> m_code;			///< 画面の中のコードの行
	std::array<std::string, CODE_LINE_NUM> m_codeText;	///< コードの行の、全部打ち終わったときの文字
	SpriteRender m_logo;				///< ロゴの本番の版（logo_final.DDS。画像生成 AI で作り、D:\my\05_Assets\02_OVERFLOW\logo\ai の black_to_alpha.py で黒を透明にした）
	SpriteRender m_logoGlitch;			///< ロゴのグリッチ版（logo_glitch.DDS。作り方は同じ）
	SpriteRender m_diveHero;			///< ダイブ中に落ちていく主人公の後ろ姿（dive_hero.DDS。D:\my\05_Assets\02_OVERFLOW\title\dive_chibi.py で作った）
	HudText m_press;					///< 「> PRESS ANY BUTTON_」
	std::array<HudText, FLOAT_DIGIT_NUM> m_floatDigits;	///< 端末のまわりに浮かぶ数字
	std::array<HudText, DIVE_DIGIT_NUM> m_diveDigits;	///< ダイブ中に飛んでいく数字
};
