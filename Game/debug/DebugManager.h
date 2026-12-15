#pragma once
#include "param/GameParam.h"

class BattleCharacter;

/**
 * デバッグ画面（エンジンの ImGui に「Game > OVERFLOW」のパネルを出す）。Game が持つ
 * 速度の表示と書き換え、Lv の強制変更、ワープ、JSON の読み直しを行う。F1 で画面ごと隠せる（PV の撮影用）
 */
class DebugManager
{
public:
	/** パネルを登録する。プレイヤーを作った後に、Game の Start から呼ぶ */
	void Init(BattleCharacter* player);
	/** 毎フレーム Game の Update から呼ぶ（F5 の読み直しと、速度の固定） */
	void Update();
	/** 「最初からやり直す」が押されたか。押されていたら true を返し、押された印を消す（Game が見る） */
	bool ConsumeResetRequest();
	/** PV の撮影用に HUD を隠しているか（Game の Render が見る） */
	bool IsHudHidden() const
	{
		return m_isHudHidden;
	}

private:
	/** パネルの中身を描く。ボタンやスライダーを動かしたときの処理もここで行う */
	void DrawPanel();
	/** 速度の表示・書き換え・Lv の強制変更 */
	void DrawSpeed();
	/** 状態・位置・速さの表示 */
	void DrawPlayer();
	/** ワープのボタン */
	void DrawWarp();
	/** JSON の読み直しのボタン */
	void DrawParam();
	/** PV の撮影用（HUD・FPS を隠す、スロー） */
	void DrawMovie();
	/** 撮影用のキー（F6 でスロー、F7 で HUD）を見る。ImGui を F1 で隠したままでも切り替えられるように */
	void UpdateMovieKeys();
	/** スローの間は、1 フレームの時間を「本当の時間 × 倍率」に固定する。やめたら固定を外す */
	void UpdateSlow();
	/** 速度を決めて、固定しているなら固定する値も変える */
	void SetSpeed(const float base, const float bonus);

private:
	const DebugParam& m_param = nsGameParam::Get().debug;	///< ワープ先など（debug.json）
	const SpeedParam& m_speedParam = nsGameParam::Get().speed;	///< 速度の範囲と Lv の境目（speed.json）

	BattleCharacter* m_player = nullptr;			///< 調べる・書き換える相手（借りているだけ。消すのは Game）
	DebugGuiPanel m_panel;				///< パネルの登録。このクラスが消えると自動で外れる
	bool m_isReloadKeyDown = false;		///< 前のフレームで F5 を押していたか（押した瞬間だけ読み直すため）
	bool m_isDrawCollision = false;		///< 当たり判定の線を出すか
	bool m_isSpeedLocked = false;		///< 速度を固定しているか（地上で上乗せが減らないようにする）
	float m_lockedBase = 0.0f;			///< 固定している基礎速度
	float m_lockedBonus = 0.0f;			///< 固定している上乗せ
	bool m_isResetRequested = false;	///< 「最初からやり直す」が押されたか（パネルは描画中に動くので、やり直しは Game の Update でする）
	bool m_isHudHidden = false;			///< HUD を隠すか（PV の撮影用）
	bool m_isFpsHidden = false;			///< 左上の FPS の文字を隠すか（PV の撮影用。Debug ビルドだけ出る）
	bool m_isSlow = false;				///< スローにしているか（PV の撮影用）
	bool m_wasSlow = false;				///< 前のフレームでスローにしていたか（やめた瞬間に時間の固定を外すため）
	float m_slowRate = DEFAULT_SLOW_RATE;	///< スローの速さの倍率（1 で普通）
	bool m_isSlowKeyDown = false;		///< 前のフレームで F6 を押していたか（押した瞬間だけ切り替えるため）
	bool m_isHudKeyDown = false;		///< 前のフレームで F7 を押していたか（同上）

	static constexpr float DEFAULT_SLOW_RATE = 0.25f;	///< スローの倍率の初期値
	static constexpr float MIN_SLOW_RATE = 0.05f;		///< スローの倍率の下限（0 だと止まってしまう）
};
