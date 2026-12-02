#pragma once
#include "controller/BreachController.h"
#include "hud/HudText.h"

class BattleCharacter;
class IController;
class GameCamera;
class SpeedAura;
class GiantFirewall;

/**
 * 巨大ファイアウォールの突破の演出の進行役。Game が持つ
 * 判定の線を越えたら（GiantFirewall::IsReached）、入力を止め（BreachController）、プレイヤーを少し上へまっすぐ突撃させ（DashState）、カメラを横からの構図にする
 * - 線で OVERDRIVE だった: 炎のオーラをまとって突き破り、そのまま画面の外へ飛び抜ける。「GOAL」を出す
 * - そうでなかった: 弾き返されて止まる。「ACCESS DENIED」を出す（失敗）
 * どちらも少し見せてから、リザルトへ移ってよいことにする（Game が IsFinished を見る）
 */
class FirewallBreach
{
public:
	/**
	 * 使う相手を受け取り、文字を作る（どれも借りているだけ）
	 * playerController: ふだんのプレイヤーの Controller（最初からやり直すときに戻す）
	 */
	void Init(BattleCharacter* player, IController* playerController, GameCamera* camera, SpeedAura* speedAura, const GiantFirewall* firewall);
	/** 線を越えたら演出を始め、突破・失敗を見て段階を進める（GiantFirewall の Update の後に呼ぶ） */
	void Update();
	/** 「GOAL」「ACCESS DENIED」を出す */
	void Draw();
	/** 演出をやめて、プレイヤーの Controller とカメラを戻す（最初からやり直すとき） */
	void Reset();
	/** 演出中か（HUD を隠し、ポーズとやり直しを止める） */
	bool IsActive() const { return m_phase != Phase::None; }
	/** 結果を見せ終わって、リザルトへ移ってよいか */
	bool IsFinished() const;
	/** 突破したか（リザルトで成功か失敗かを分ける） */
	bool IsCleared() const { return m_phase == Phase::Goal; }

private:
	/** 演出の段階 */
	enum class Phase : int
	{
		None,		///< 演出の前（遊んでいる）
		Run,		///< 線を越えて、壁へ走っている
		Goal,		///< 突き破って、走り抜けている
		Fail,		///< 弾き返された
	};

	/** 演出を始める（入力を止めて突撃させ、カメラを横からにする。OVERDRIVE ならオーラを出す） */
	void Begin();

private:
	static constexpr float GOAL_TO_RESULT_TIME = 3.0f;	///< 突き破ってから、リザルトへ移り始めるまでの秒数（飛び抜けて画面から消え、GOAL を見せる）
	static constexpr float FAIL_TO_RESULT_TIME = 2.5f;	///< 弾き返されてから、リザルトへ移り始めるまでの秒数
	static constexpr float TEXT_HEIGHT = 110.0f;		///< 「GOAL」「ACCESS DENIED」の文字の高さ（ピクセル）
	static constexpr float TEXT_Y = 100.0f;				///< 画面の真ん中からの高さ

	BattleCharacter* m_player = nullptr;			///< プレイヤー（借りているだけ）
	IController* m_playerController = nullptr;		///< ふだんのプレイヤーの Controller（借りているだけ。やり直すときに戻す）
	GameCamera* m_camera = nullptr;					///< カメラ（借りているだけ）
	SpeedAura* m_speedAura = nullptr;				///< 炎のオーラ（借りているだけ）
	const GiantFirewall* m_firewall = nullptr;		///< 巨大ファイアウォール（借りているだけ）
	BreachController m_controller;					///< 演出の間、入力の代わりに前への命令を出す（突撃の向きになる）
	HudText m_goalText;								///< 「GOAL」
	HudText m_failText;								///< 「ACCESS DENIED」
	Phase m_phase = Phase::None;					///< 今の段階
	float m_timer = 0.0f;							///< 突破・失敗してからの秒数
};
