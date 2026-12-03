#pragma once
#include "hud/HudShape.h"
#include "param/GameParam.h"

class BattleCharacter;

/**
 * 撃破で妨害が外れる演出（先生の宿題の答え）。Game が持つ
 * 敵を倒した直後、プレイヤーのまわりに六角形の網の球「抵抗の殻」（敵の妨害）が一瞬現れ、すぐ割れて外へ飛び散る
 * 破片の光が右下のスピードメーターへ流れ込む。先頭の光が届いた瞬間を IsArrived で知らせ、Game がメーターを光らせる
 * ふだんは殻を出さない（狙いのじゃまにならないように）
 */
class DefeatBurst
{
public:
	/** 見るプレイヤーを受け取り、殻と光の絵を作る（借りているだけ） */
	void Init(const BattleCharacter* player);
	/** 倒した回数が増えたら殻を割って光を出し、光を進める（毎フレーム Game の Update から呼ぶ） */
	void Update();
	/** このフレームに、光がメーターへ届いたか（届いたら Game がメーターを光らせる） */
	bool IsArrived() const { return m_isArrived; }
	/** 殻を描く（毎フレーム Game の Render から、HUD より前に呼ぶ。全員が動いた後の位置に出すため） */
	void DrawShell();
	/** 光を描く（毎フレーム Game の Render から、HUD より後に呼ぶ。メーターの上に重ねるため） */
	void DrawSparks();
	/** 殻を戻し、光を消して、数え直す（最初からやり直すとき） */
	void Reset();

private:
	/** 光の粒 1 つ */
	struct Spark
	{
		Vector2 start = Vector2::Zero;		///< 出る位置（殻の縁）
		Vector2 control = Vector2::Zero;	///< 曲線を外へふくらませる点（2 次ベジェ曲線の真ん中の点）
		float delay = 0.0f;					///< 出てから動き始めるまでの秒数（粒ごとにずらして列にする）
		float elapsed = 0.0f;				///< 出てからの秒数
		bool isActive = false;				///< 飛んでいる途中か
		bool isLead = false;				///< 1 回の撃破の中で先頭の粒か（届いたらメーターを光らせる）
	};

	/** 倒した瞬間に、殻の縁から光の粒を SPARK_PER_BURST 個出す（殻が割れるまで待ってから動き出す） */
	void SpawnSparks();
	/** 光の粒を進め、先頭の粒がメーターに届いたら m_isArrived を立てる */
	void UpdateSparks(const float dt);

private:
	const HudParam& m_hudParam = nsGameParam::Get().hud;	///< 調整値（Assets/param/hud.json）
	static constexpr float SHELL_RING_RATE = 0.62f;		///< 殻の球の半径（板の半分に対する割合。hudShell.fx の SPHERE_RADIUS と同じ）
	static constexpr int SPARK_PER_BURST = 6;			///< 1 回の撃破で出す光の粒の数
	static constexpr int SPARK_COUNT = SPARK_PER_BURST * 4;	///< 光の粒の数の上限（続けて 4 体倒しても足りるように）

	const BattleCharacter* m_player = nullptr;			///< 見るプレイヤー（借りているだけ）
	HudShape m_shell;									///< 抵抗の殻（Assets/shader/hudShell.fx）
	std::array<HudShape, SPARK_COUNT> m_sparkShapes;	///< 光の粒の絵（Assets/shader/hudSpark.fx）
	std::array<Spark, SPARK_COUNT> m_sparks;			///< 光の粒の動き
	int m_nextSpark = 0;								///< 次に使う粒の番号（足りなければ古い粒から使い直す）
	float m_shellElapsed = 0.0f;						///< 殻が現れてからの秒数
	bool m_isShellActive = false;						///< 殻が出ている（現れている途中か、割れている途中）か
	int m_lastDefeatCount = 0;							///< 前のフレームで見た、倒した回数
	bool m_isArrived = false;							///< このフレームに光がメーターへ届いたか
};
