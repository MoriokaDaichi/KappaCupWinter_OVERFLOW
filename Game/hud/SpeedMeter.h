#pragma once
#include "hud/HudShape.h"
#include "hud/HudText.h"
#include "param/GameParam.h"

class BattleCharacter;
class SpeedSystem;

/**
 * 画面右下の 4 分円のスピードメーター。針は今の Lv の中の進み具合で、振り切ると Lv が上がって根元に戻る
 * Lv5 で振り切ると OVERDRIVE になり、針が張り付いて縁と目盛りがシアンで光る。Hud が持つ
 * 内側の丸い計器の中に、プレイヤーの実際の速さ（移動速度の横の長さ）を数字で出す
 */
class SpeedMeter
{
public:
	/** 見るプレイヤーを受け取る（借りているだけ） */
	void Init(const BattleCharacter* player);
	/** 毎フレーム Hud の Draw から呼ぶ。Lv が変わった瞬間を見つけて、Lv アップ・ダウンの演出も出す */
	void Draw();
	/** 縁をマゼンタに光らせ、針を跳ねさせる（撃破の光がメーターに届いたとき。DefeatBurst） */
	void Pulse();
	/** Lv の演出を止めて、今の Lv を覚え直す（最初からやり直すとき。Lv が 1 に戻っても Lv ダウンの演出を出さないように） */
	void Reset();
	/** メーターの板の中心（画面の中央が 0,0、ピクセル）。撃破の光が向かう先 */
	static Vector2 GetMeterCenter();

private:
	/** メーター全体を color で光らせる（dim はその間メーターを暗くする強さ。Lv ダウンだけ使う） */
	void StartPulse(const Vector4& color, const float dim);
	/** Lv が変わった瞬間を見つけて、演出を始める */
	void CheckLevelChange(const int level);
	/** Lv アップの衝撃波を描く（メーターより先に描いて、メーターの下に敷く） */
	void DrawShockwave(const Vector2& corner);
	/** 外の縁から立ちのぼる炎を描く（メーターより先に描いて、メーターの下に敷く）。速いほど高く濃い */
	void DrawFlame(const Vector2& corner, const SpeedSystem& speed, const float dt);
	/** Lv の数字を描く。変わった直後は、古い数字と新しい数字を入れ替えながら左右にずらす（グリッチ） */
	void DrawLevel(const int level, const Vector2& levelPos, const float pulse);

private:
	const HudParam& m_hudParam = nsGameParam::Get().hud;	///< 調整値（Assets/param/hud.json）
	static constexpr float FLAME_PLATE_RATE = 1.5f;		///< 炎の板の大きさ（メーターの大きさに対する割合。hudMeterFlame.fx の PLATE_RATE と同じ）
	static constexpr float SPEED_X_RATE = 0.30f;		///< 速度の数字の位置（hudSpeedMeter.fx の DIAL_CENTER と同じにする）
	static constexpr float SPEED_Y_RATE = 0.26f;		///< 速度の数字の位置（同上）
	static constexpr float SPEED_MAX_SHOW = 9999.0f;	///< 出せる速度の上限（SPEED_LENGTH 桁に収める）
	static constexpr int LEVEL_LENGTH = 1;				///< Lv の数字の文字数
	static constexpr int LABEL_LENGTH = 9;				///< 「OVERDRIVE」の文字数
	static constexpr int SPEED_LENGTH = 4;				///< 速度の数字の桁数

	const BattleCharacter* m_player = nullptr;			///< 見るプレイヤー（借りているだけ）
	float m_pulseTimer = 0.0f;							///< 光った縁が消えるまでの残り時間（秒）
	Vector4 m_pulseColor = Vector4::White;				///< 光る色（撃破はマゼンタ、Lv アップはシアン、Lv ダウンは赤）。a は暗くする強さ
	int m_lastLevel = 0;								///< 前のフレームの Lv（変わった瞬間を知るため）
	int m_oldLevel = 0;									///< 変わる前の Lv（グリッチで入れ替えて見せる）
	bool m_isLevelUp = false;							///< 最後の Lv の変化が上がったほうか
	float m_glitchTimer = 0.0f;							///< 数字のグリッチが終わるまでの残り時間（秒）
	float m_shockTimer = 0.0f;							///< 衝撃波が広がりきるまでの残り時間（秒）
	HudShape m_meter;									///< 縁・目盛り・針・内側の丸い計器（Assets/shader/hudSpeedMeter.fx）
	HudShape m_shockwave;								///< Lv アップの衝撃波（Assets/shader/hudShockwave.fx）
	HudShape m_flame;									///< 外の縁から立ちのぼる炎（Assets/shader/hudMeterFlame.fx）
	float m_flameStrength = 0.0f;						///< 炎の強さ（0〜1。速さの目標へゆっくり近づける）
	float m_flameOverdrive = 0.0f;						///< 炎を OVERDRIVE の色にする割合（0〜1）
	HudText m_levelText;								///< Lv の数字
	HudText m_levelGhost;								///< Lv の数字の後ろに重ねる色ずれ（グリッチの間だけ）
	HudText m_labelText;								///< 「Lv」の文字（OVERDRIVE 中は「OVERDRIVE」）。Lv の数字の左に右端をそろえて出す
	HudText m_speedText;								///< 内側の丸い計器の中の、実際の速さ（横の速さ。デバッグ表示の「横の速さ」と同じ）
};
