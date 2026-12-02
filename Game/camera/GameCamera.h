#pragma once
#include "camera/CameraCollisionSolver.h"
#include "param/GameParam.h"

class BattleCharacter;
class InputManager;

/** プレイヤーに追従するばねカメラ。プレイヤーの速度によって後ろへ引く・視野角がかわる・スイング中は高さを遅れて追う・壁走りで傾ける */
class GameCamera : public IGameObject
{
public:
	bool Start() override;
	void Update() override;

public:
	/** 追いかける相手を受け取る */
	void SetTarget(const BattleCharacter* player) { m_player = player; }
	/** 入力を受け取る */
	void SetInput(const InputManager* input) { m_input = input; }
	/**
	 * 巨大ファイアウォールの突破の構図に切り替える（FirewallBreach が、判定の線を越えた瞬間に 1 回呼ぶ）
	 * プレイヤーの横（+X 側）に並んで追いかけ（高さは追わない）、stopZ まで来たらカメラだけ止まる。プレイヤーは画面の右上へ抜けていく
	 */
	void StartBreachView(const float stopZ);
	/** 突破の構図をやめて、ふだんの後ろからのカメラに戻す（最初からやり直すとき） */
	void EndBreachView() { m_isBreachView = false; }

private:
	/** スティックでカメラの向きを回す */
	void Rotate();
	/** 速さの割合を出し（引く距離にも使う）、視野角を決める。速度 Lv が上がった瞬間は、一瞬広げて戻す */
	void UpdateSpeedRate();
	/** 注視点と位置を計算してカメラに渡す */
	void UpdatePosition();
	/** 壁走り中は壁から離れる側へ傾け、それ以外はまっすぐに戻す */
	void UpdateRoll();
	/** 壁走り中の壁が、画面の左右どちらにあるかを調べて m_wallSide に入れる（傾きと肩で使う） */
	void UpdateWallSide();
	/** カメラの右の向き（水平。m_yaw で回したもの）を返す */
	Vector3 GetCameraRight() const;
	/** 肩の位置を決める。壁走り中は壁の反対の肩、それ以外はボタンで選んだ肩へ、shoulderSwapTime 秒で動かす */
	void UpdateShoulder();
	/** 突破の構図の位置・注視点・視野角を決めてカメラに渡す（スティックでは回さない） */
	void UpdateBreachView();

private:
	const CameraParam& m_param = nsGameParam::Get().camera;	///< 調整用の値（Assets/param/camera.json）

	CameraCollisionSolver m_collisionSolver;			///< カメラが壁にめり込まないように手前に寄せる
	const BattleCharacter* m_player = nullptr;		///< 追いかける相手
	const InputManager* m_input = nullptr;	///< 右スティックを読むため

	static constexpr float SHOULDER_WALL_MARGIN = 5.0f;		///< 肩の点が壁に当たったとき、体の中心の方へ戻す量
	static constexpr float CAMERA_MIN_DISTANCE = 1.0f;		///< カメラと注視点がこれより近いときは、この距離だけ離す

	Vector3 m_toCameraPos = Vector3::Zero;	///< 注視点からカメラまでのベクトル。スティックでこれを回す
	float m_speedRate = 0.0f;				///< 速さの割合（0〜1）。少しずつ近づける。視野角と引く距離に使う
	float m_pitch = 0.0f;					///< 上下の角度（度）。プラスで見上げる。pitchMin〜pitchMax に収める
	float m_yaw = 0.0f;						///< 左右の角度（度）。0 でプレイヤーの後ろ（-Z 側）から見る
	float m_kickTimer = 0.0f;				///< Lv アップで広げた視野角が戻るまでの残り時間（秒）
	int m_lastLevel = 0;					///< 前のフレームの速度 Lv（上がった瞬間を知るため）
	float m_defeatKickTimer = 0.0f;			///< 撃破で広げた視野角が戻るまでの残り時間（秒）
	float m_downKickTimer = 0.0f;			///< Lv ダウンで狭めた視野角が戻るまでの残り時間（秒）
	int m_lastDefeatCount = 0;				///< 前のフレームで見た、倒した回数（倒した瞬間を知るため）
	float m_pivotY = 0.0f;					///< 注視点の高さ。プレイヤーの高さを少し遅れて追う
	int m_lastWarpCount = 0;				///< 前のフレームで見たワープの回数
	float m_roll = 0.0f;					///< 今の傾き（度）。プラスで右へ傾く
	int m_wallSide = 0;						///< 壁走り中の壁の側（画面の右 +1、左 -1、壁走りでないか壁がなければ 0）
	int m_shoulderSide = 1;					///< ボタンで選んだ肩（右 +1 ／ 左 -1）。最初は +1
	float m_shoulder = 1.0f;				///< 今の肩の位置（-1〜+1）。目標へ少しずつ動く
	bool m_isBreachView = false;			///< 突破の構図か
	float m_breachStopZ = 0.0f;				///< 突破の構図で、カメラが止まる Z
	float m_breachX = 0.0f;					///< 突破の構図の、プレイヤーの横の位置（構図が左右にぶれないように、切り替えた瞬間の X に固定する）
	float m_breachPivotY = 0.0f;			///< 突破の構図の注視点の高さ（切り替えた瞬間に決めて、追わない）
};
