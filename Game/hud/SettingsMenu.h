#pragma once
#include "hud/HudShape.h"
#include "hud/HudText.h"
#include "hud/JapaneseText.h"
#include "scene/MenuSelector.h"
#include "param/GameParam.h"
#include <array>

class InputManager;

/**
 * 設定画面（音量・カメラ・画面演出・デッドゾーン・初期値に戻す）。上下で項目を選び、左右で値を変える。B で閉じる（閉じるときに保存する）
 * 値は変えたその場で nsSettings に入れるので、すぐ効く（音量は鳴っている BGM にも掛け直す）
 * どこに描くかは知らない。描く人が中心と大きさを渡す（ポーズは画面いっぱい、タイトルは端末の画面の中）
 * Game（ポーズ）と TitleScene が 1 つずつ持つ
 */
class SettingsMenu
{
public:
	/** 文字と板を作る */
	void Init();
	/** 開いたときに呼ぶ（いちばん上の項目を選んだ状態にする） */
	void Open();
	/** 入力を見て、選ぶ・値を変える。閉じたら（B か Start）true を返す */
	bool Update(const InputManager& input);
	/**
	 * 描く予約をする（毎フレーム、開いている間だけ呼ぶ）
	 * @param center	画面の上での中心の位置（画面の中央が 0,0）
	 * @param scale		大きさ（1 で 1920×1080 の画面に合わせた大きさ）
	 * @param alpha		濃さ（0〜1。出てくる・消えるときに薄くする）
	 * @param isDimBack	後ろの画面を暗くするか（ポーズから開いたとき）
	 */
	void Draw(RenderContext& rc, const Vector2& center, const float scale, const float alpha, const bool isDimBack);

private:
	/** 項目の数（SettingsMenu.cpp の ROWS の数と同じ） */
	static constexpr int ROW_NUM = 8;
	/** 値の文字の、いちばん長いときの文字数（「< 100% >」など） */
	static constexpr int VALUE_TEXT_LENGTH = 10;
	/** 色 color の a に alpha を掛ける */
	static Vector4 MulAlpha(const Vector4& color, const float alpha);
	/** row 番目の項目の値を、画面に出す文字にする（「< 7 >」「< 1.5X >」「< ON >」など。端まで行った側の矢印は出さない） */
	static std::string MakeValueText(const int row);

private:
	const SettingsMenuParam& m_param = nsGameParam::Get().settingsMenu;	///< 見た目の値（Assets/param/settings_menu.json）

	MenuSelector m_selector;							///< 今どの項目を選んでいるか・左右の入力
	HudShape m_dim;										///< 後ろの画面を暗くする板（Assets/shader/hudFill.fx）
	HudShape m_cursor;									///< 選んでいる項目の下の帯（ポーズと同じ hudTutorial.fx）
	HudText m_header;									///< 「SETTINGS」
	std::array<JapaneseText, ROW_NUM> m_labels;			///< 項目の名前
	std::array<HudText, ROW_NUM> m_values;				///< 値（英数字のフォント）
	JapaneseText m_guide;								///< 「[←→] 変える　[A] 決定　[B] 戻る」
};
