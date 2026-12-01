#pragma once
#include "hud/HudShape.h"
#include "hud/HudText.h"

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
	static constexpr float PULSE_TIME = 0.6f;			///< 光った縁が消えるまでの秒数（縁から根元へ走る光の波もこの時間で走る）
	static constexpr float PULSE_NEEDLE_KICK = 0.2f;	///< 光った瞬間に針を跳ねさせる量（針の割合に足す）
	static constexpr float LEVEL_DOWN_DIM = 0.6f;		///< Lv ダウンで光った瞬間に、メーターを暗くする強さ
	static constexpr float GLITCH_TIME = 0.5f;			///< Lv が変わってから、数字のグリッチが終わるまでの秒数
	static constexpr float GLITCH_SWAP_TIME = 0.25f;	///< 古い数字と新しい数字を入れ替えて見せる秒数（この後は新しい数字だけ）
	static constexpr float GLITCH_STEP = 0.04f;			///< 数字を入れ替える・ずらす向きを変える間隔（秒）
	static constexpr float GLITCH_JITTER = 18.0f;		///< 数字を左右にずらす幅（ピクセル。だんだん小さく）
	static constexpr float GLITCH_GHOST = 10.0f;		///< 後ろに重ねる色ずれの数字のずれ（ピクセル）
	static constexpr float LEVEL_UP_POP = 0.45f;		///< Lv アップの瞬間に数字を大きくする量（1 に足す）
	static constexpr float SHOCK_TIME = 0.6f;			///< Lv アップの衝撃波が広がりきるまでの秒数
	static constexpr float FLAME_PLATE_RATE = 1.5f;		///< 炎の板の大きさ（メーターの大きさに対する割合。hudMeterFlame.fx の PLATE_RATE と同じ）
	static constexpr float FLAME_OVERDRIVE_RATE = 6.0f;	///< 炎が OVERDRIVE の色へ近づく速さ（1 秒あたりに差を縮める割合）
	static constexpr float SHOCK_SIZE = 3200.0f;		///< 衝撃波の板の大きさ（ピクセル。半分が広がりきったときの半径。画面の左上まで届く）
	static constexpr float METER_SIZE = 420.0f;			///< メーターの大きさ（4 分円の半径。ピクセル）
	static constexpr float SCREEN_MARGIN = 24.0f;		///< 画面の端からの空き（ピクセル）
	static constexpr float LEVEL_X_RATE = 0.15f;		///< Lv の数字の位置（右下の角から左へ、メーターの大きさに対する割合）
	static constexpr float LEVEL_Y_RATE = 0.60f;		///< Lv の数字の位置（右下の角から上へ）
	static constexpr float LEVEL_HEIGHT = 110.0f;		///< Lv の数字の高さ（ピクセル）
	static constexpr float LABEL_HEIGHT = 24.0f;		///< 「Lv」「OVERDRIVE」の文字の高さ（ピクセル）
	static constexpr float LABEL_GAP = 8.0f;			///< 「Lv」の文字の右端と、Lv の数字の左端の空き（ピクセル）
	static constexpr float LABEL_Y_RATE = 0.50f;		///< 「Lv」の文字の高さの位置（右下の角から上へ。内側の丸い計器の上の端より上にする）
	static constexpr float SPEED_X_RATE = 0.30f;		///< 速度の数字の位置（hudSpeedMeter.fx の DIAL_CENTER と同じにする）
	static constexpr float SPEED_Y_RATE = 0.26f;		///< 速度の数字の位置（同上）
	static constexpr float SPEED_HEIGHT = 38.0f;		///< 速度の数字の高さ（ピクセル。4 桁が丸の帯の内側に収まる大きさ）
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
