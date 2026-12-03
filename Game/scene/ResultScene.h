#pragma once
#include "hud/HudShape.h"
#include "hud/HudText.h"
#include "scene/ResultSpeedGraph.h"
#include "param/GameParam.h"

class Fade;

/**
 * リザルト画面（企画書の「成功」の絵）。演出は カウントアップ → 速度グラフ → ランク の順
 * タイム・平均速度 Lv・倒した数を 1 行ずつ出して 0 から数え上げ、速度グラフを左から描き、最後に金の枠の RANK を押す
 * ランクはタイムの点と平均速度 Lv の点を混ぜて決める（境目は result.json）。A（Start）でタイトルへ戻る
 * 巨大ファイアウォールに弾き返されたとき（失敗）は、見出しの下を「ACCESS DENIED // BREACH FAILED」にし、ランクを F にする
 * 演出の途中で A を押すと、ランクを押すところまで飛ばす
 * Game がゴールの後に作り、SetResult で結果を渡す
 */
class ResultScene : public IGameObject
{
public:
	bool Start() override;
	void Update() override;
	void Render(RenderContext& rc) override;

public:
	/**
	 * 結果を受け取る（NewGO の直後、Start より前に呼ぶ）
	 * isCleared: 巨大ファイアウォールを突破したか（false なら失敗の表示にする）
	 */
	void SetResult(const float clearTime, const float averageLevel, const int defeatCount, const std::vector<float>& levelHistory, const bool isCleared);

private:
	/** タイムと平均速度 Lv から、ランクの文字（S・A・B・C）を決める。失敗したときは F */
	char CalcRank() const;
	/** row 行目（0 から）の数え上げの進み具合（0〜1）。終わりに近いほどゆっくりになる */
	float CalcCountRate(const int row) const;
	/** 数え上げの途中の値を、文字にして入れ直す。数え終わった行があれば音を鳴らす */
	void UpdateCountUp();
	/** 見出しと値を 1 行出す。appearTime 秒から出し始める */
	void DrawRow(HudText& label, HudText& value, const float y, const float appearTime);

private:
	const ResultParam::Screen& m_screenParam = nsGameParam::Get().result.screen;	///< 画面の動きと配置（Assets/param/result.json の screen）
	static constexpr int ROW_COUNT = 3;					///< 数え上げる行の数（タイム・平均速度 Lv・倒した数）
	static constexpr float MIN_LEVEL = 1.0f;			///< 速度 Lv のいちばん下
	static constexpr float MAX_LEVEL = 5.0f;			///< 速度 Lv のいちばん上

	Fade* m_fade = nullptr;				///< 画面を黒くする係（main が作ったものを借りる）
	bool m_isLeaving = false;			///< ボタンが押され、黒くしている途中か
	bool m_isStamped = false;			///< ランクを押したか（押した瞬間に音を鳴らすため）
	float m_time = 0.0f;				///< 出てからの秒数
	float m_clearTime = 0.0f;			///< クリアしたタイム（秒）
	float m_averageLevel = 1.0f;		///< 平均の速度 Lv
	int m_defeatCount = 0;				///< 倒した敵の数
	bool m_isCleared = true;			///< 巨大ファイアウォールを突破したか（false なら失敗）
	char m_rank = 'C';					///< ランクの文字
	int m_countedRows = 0;				///< 数え終わった行の数（数え終わった瞬間に音を鳴らすため）
	float m_countTickTimer = 0.0f;		///< 次に「カチ」と鳴らすまでの秒数
	HudShape m_back;					///< 背景（Assets/shader/sceneBack.fx）
	HudShape m_rankBox;					///< ランクの金の枠（Assets/shader/resultRank.fx）
	HudText m_header;					///< 「RESULT」
	HudText m_sub;						///< 「FIREWALL BREACHED」（失敗したときは「ACCESS DENIED // BREACH FAILED」）
	HudText m_timeLabel;				///< 「TIME」
	HudText m_timeValue;				///< タイムの数字
	HudText m_levelLabel;				///< 「AVG SPEED LV」
	HudText m_levelValue;				///< 平均の速度 Lv
	HudText m_defeatLabel;				///< 「DEFEATS」
	HudText m_defeatValue;				///< 倒した数
	HudText m_graphLabel;				///< 「SPEED LV」
	ResultSpeedGraph m_graph;			///< 速度グラフ
	HudText m_rankLabel;				///< 「RANK」
	HudText m_rankLetter;				///< ランクの文字
	HudText m_press;					///< 「PRESS [A] TITLE」
};
