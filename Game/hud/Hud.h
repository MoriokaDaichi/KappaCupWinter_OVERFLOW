#pragma once
#include "hud/HudShape.h"
#include "hud/HudText.h"
#include "hud/HitMarker.h"
#include "hud/SpeedMeter.h"
#include "hud/TutorialHud.h"
#include "param/GameParam.h"

class BattleCharacter;
class Checkpoint;
class GiantFirewall;

/**
 * ゲーム中の HUD（企画書の下書き「ゲーム画面」の配置）。Game が持つ
 * 左上にタイム、右上にチェックポイント、真ん中に照準、右下にスピードメーター、ロックしたアンカーに角カッコ、上のほうに案内を出す
 */
class Hud
{
public:
	/** 使う相手を覚える（軽い。部品の準備は InitNextPart でする） */
	void Init(const BattleCharacter* player, const Checkpoint* checkpoint, const GiantFirewall* giantFirewall);
	/**
	 * 部品を 1 まとまりずつ準備する。全部終わったら true
	 * 読み込みでは 1 フレームに 1 回呼ぶ（シェーダーの準備が重いので、1 フレームに集めないため）
	 */
	bool InitNextPart();
	/** 案内を進め、タイムを進める。タイムは巨大ファイアウォールの手前の判定の線を越えたら止める（毎フレーム Game の Update から呼ぶ） */
	void Update();
	/** タイムを 0 に戻し、案内を最初からにし、メーターの Lv の演出を止める（最初からやり直すとき） */
	void Reset() { m_time = 0.0f; m_levelTimeSum = 0.0f; m_historyTimer = 0.0f; m_levelHistory.clear(); m_tutorial.Reset(); m_hitMarker.Reset(); m_speedMeter.Reset(); }
	/** 経過時間（秒）を返す。判定の線を越えたら止まるので、クリアのタイムになる（リザルトに渡す） */
	float GetTime() const { return m_time; }
	/** タイムが進んでいた間の、速度 Lv の平均を返す（リザルトのランクに使う） */
	float GetAverageLevel() const { return (m_time > 0.0f) ? m_levelTimeSum / m_time : 1.0f; }
	/**
	 * タイムが進んでいた間の速度 Lv を、hud.json の hud.historyInterval 秒ごとに記録したものを返す（リザルトの速度グラフに使う）
	 * 値は Lv に針の割合を足したもの（Lv2 の針が半分なら 2.5。振り切ると 6）
	 */
	const std::vector<float>& GetLevelHistory() const { return m_levelHistory; }
	/** スピードメーターの縁を光らせ、針を少し跳ねさせる（撃破の光がメーターに届いたとき） */
	void PulseSpeedMeter() { m_speedMeter.Pulse(); }
	/** 全部を描く（毎フレーム Game の Render から呼ぶ。全員が動いた後の位置に出すため） */
	void Draw(RenderContext& rc);

private:
	/** 左上のタイムと、右上のチェックポイントを描く */
	void DrawInfo();
	/** ロックしたアンカーを角カッコで囲み、「[RB] GRAPPLE」を出す */
	void DrawGrappleMarker();
	/** 落ちてチェックポイントへ戻るまでの間、画面を暗くして赤い「SIGNAL LOST」を出す（企画書の失敗の絵） */
	void DrawSignalLost();

private:
	/** InitNextPart で準備する部品のまとまり（並べた順に準備する） */
	enum class EnInitPart : int
	{
		SpeedMeter,		///< スピードメーター
		Tutorial,		///< チュートリアルの案内
		Aim,			///< ヒットマーカー・照準・角カッコ・グラップルの帯
		Text,			///< TIME・CHECKPOINT・[RB] GRAPPLE の文字
		SignalLost,		///< 落ちたときの SIGNAL LOST
		Num,			///< 全部終わった
	};
	EnInitPart m_initPart = EnInitPart::SpeedMeter;	///< 次に準備するまとまり

private:
	const HudParam& m_hudParam = nsGameParam::Get().hud;	///< 調整値（Assets/param/hud.json）
	static constexpr float SECONDS_PER_MINUTE = 60.0f;	///< 1 分の秒数
	static constexpr int TIME_LENGTH = 8;				///< タイムの文字数（00:00.00）
	static constexpr int CHECKPOINT_LENGTH = 5;			///< チェックポイントの文字数（10/10 まで）

	const BattleCharacter* m_player = nullptr;			///< 見るプレイヤー（借りているだけ）
	const Checkpoint* m_checkpoint = nullptr;			///< 今のチェックポイントを聞く相手（借りているだけ）
	const GiantFirewall* m_giantFirewall = nullptr;		///< 判定の線を越えたかを聞く相手（借りているだけ）
	float m_time = 0.0f;								///< 経過時間（秒）。判定の線を越えたら止まる
	float m_levelTimeSum = 0.0f;						///< 速度 Lv × 経過時間 の合計（タイムで割ると平均の Lv）
	float m_historyTimer = 0.0f;						///< 前に速度 Lv を記録してからの秒数
	std::vector<float> m_levelHistory;					///< hud.json の hud.historyInterval 秒ごとの速度 Lv（針の割合を足したもの）

	SpeedMeter m_speedMeter;							///< 右下のスピードメーター
	TutorialHud m_tutorial;								///< 上のほうの案内
	HitMarker m_hitMarker;								///< 弾が当たったときに照準のまわりに出す×
	HudShape m_crosshair;								///< 真ん中の照準（Assets/shader/hudCrosshair.fx）
	HudShape m_grappleTab;								///< 「[RB] GRAPPLE」の下の紺の帯（チュートリアルの帯と同じ見た目）
	HudShape m_bracket;									///< ロックしたアンカーを囲む角カッコ（Assets/shader/hudBracket.fx）
	HudText m_timeLabel;								///< 「TIME」
	HudText m_timeValue;								///< タイムの数字
	HudText m_checkpointLabel;							///< 「CHECKPOINT」
	HudText m_checkpointValue;							///< チェックポイントの「3/6」
	HudShape m_signalLostScreen;						///< 落ちたときの暗い画面と赤い乱れ（Assets/shader/hudSignalLost.fx）
	HudText m_signalLostText;							///< 「SIGNAL LOST」
	HudText m_signalLostGhost;							///< 「SIGNAL LOST」の後ろに重ねる暗い赤（ずらしてグリッチに見せる）
	HudText m_grappleText;								///< 「[RB] GRAPPLE」
};
