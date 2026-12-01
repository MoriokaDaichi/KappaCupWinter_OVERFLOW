#pragma once
#include "hud/HudText.h"

/**
 * リザルトの速度グラフ（横がタイム、縦が速度 Lv）。線は左から右へ伸びながら描かれる
 * 形はシェーダー（Assets/shader/resultGraph.fx）が描くので、点の値だけを渡す
 * 左に Lv の目盛り（LV1〜LV5）、下に時間の目盛り（0:00〜クリアのタイム）を文字で出す
 */
class ResultSpeedGraph : public IRenderer
{
public:
	/** 板と目盛りの文字を作る。width・height は画面の上での大きさ（ピクセル）。SetHistory の後に呼ぶ（時間の目盛りに使う） */
	void Init(const float width, const float height);
	/**
	 * 記録した速度 Lv（Hud::GetLevelHistory）を、グラフの点にする。totalTime は記録した長さ（秒。クリアのタイム）
	 * 点の数が SAMPLE_COUNT より多ければ、区間ごとの平均にまとめる
	 */
	void SetHistory(const std::vector<float>& levelHistory, const float totalTime);
	/** screenPos は画面の中央を 0,0 とした中心の位置。revealRate は線をどこまで描くか（0〜1） */
	void Update(const Vector2& screenPos, const float revealRate);
	/** 描く予約をする（毎フレーム呼ぶ。呼ばなかったフレームは出ない） */
	void Draw();

private:
	/** 2D の描画のときに呼ばれる */
	void OnRender2D(RenderContext& rc) override { m_sprite.Draw(rc); }

private:
	static constexpr int SAMPLE_COUNT = 64;			///< グラフの点の数（resultGraph.fx の values の数 × 4 と同じ）
	static constexpr float MIN_LEVEL = 1.0f;		///< グラフの下の端の Lv
	static constexpr float MAX_LEVEL = 6.0f;		///< グラフの上の端の Lv（Lv5 の針が振り切った所）
	static constexpr float PAD_RATE = 0.08f;		///< 板の端からグラフまでの空き（板の高さに対する割合。resultGraph.fx の PAD と同じ値にする）
	static constexpr int LEVEL_LABEL_COUNT = 5;		///< Lv の目盛りの数（LV1〜LV5）
	static constexpr int TIME_LABEL_COUNT = 5;		///< 時間の目盛りの数（0・1/4・半分・3/4・最後）
	static constexpr float AXIS_TEXT_HEIGHT = 20.0f;	///< 目盛りの文字の高さ（ピクセル）
	static constexpr float LEVEL_LABEL_GAP = 10.0f;	///< 板の左端から Lv の目盛りの右端までの空き（ピクセル）
	static constexpr float TIME_LABEL_GAP = 16.0f;	///< 板の下端から時間の目盛りの中心までの空き（ピクセル）
	static constexpr float SECONDS_PER_MINUTE = 60.0f;	///< 1 分の秒数

	/** シェーダーに渡す値（resultGraph.fx の GraphCb と同じ並び。16 バイトずつにそろえる） */
	struct GraphData
	{
		float values[SAMPLE_COUNT] = {};	///< 点の高さ（0 で Lv1、1 で振り切り）
		float revealRate = 0.0f;			///< 線をどこまで描くか（0〜1）
		float time = 0.0f;					///< 経過時間（秒）。先頭の点の明滅に使う
		float sampleCount = 0.0f;			///< 使っている点の数
		float aspect = 1.0f;				///< 板の幅÷高さ（線の太さをそろえるのに使う）
	};
	// cbuffer は 16 バイトずつ読むので、大きさを 16 の倍数にする（足りなければ padding を足す）
	static_assert(sizeof(GraphData) % 16 == 0, "cbuffer size must be a multiple of 16 (add padding)");

	Sprite m_sprite;					///< グラフを描く板
	GraphData m_graphData;				///< m_sprite がここを毎回シェーダーへ送る（Init の後は動かさない）
	float m_width = 0.0f;				///< 板の幅（ピクセル）
	float m_height = 0.0f;				///< 板の高さ（ピクセル）
	float m_totalTime = 0.0f;			///< 横の右端の時間（秒）
	std::array<HudText, LEVEL_LABEL_COUNT> m_levelLabels;	///< 左の「LV1」〜「LV5」
	std::array<HudText, TIME_LABEL_COUNT> m_timeLabels;		///< 下の「0:00」〜クリアのタイム
};
