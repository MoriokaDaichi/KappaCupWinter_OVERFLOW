#pragma once

/**
 * 遊ぶ人が設定画面で変える値（音量・カメラ・画面演出・デッドゾーン）
 * 開発者が決める調整値（nsGameParam。Assets/param）とは分ける。こちらはゲームの中で書き換えて、ファイル（settings.json）に保存する
 * どの値も「段階」の整数で持ち、使う所へ渡すときだけ nsSettings の Get〜Rate で割合に直す（段階のまま保存すると、ファイルの数字が画面の数字と同じになる）
 */
struct GameSettings
{
	int bgmVolume = 10;			///< BGM の音量（0〜VOLUME_MAX）
	int seVolume = 10;			///< 効果音の音量（0〜VOLUME_MAX）。メニューの音も入る
	int cameraSpeedX = 10;		///< カメラの横の速さ（CAMERA_SPEED_MIN〜MAX。10 で camera.json のまま）
	int cameraSpeedY = 10;		///< カメラの縦の速さ（同上）
	int isInvertY = 0;			///< カメラの上下反転（0 で反転しない、1 で反転。メニューの表でほかの値と同じに扱うため int にしている）
	int effectStrength = 10;	///< 画面演出の強さ（0〜EFFECT_MAX。10 で 100%）
	int deadZone = 24;			///< スティックのデッドゾーン（%。DEAD_ZONE_MIN〜MAX）
};

namespace nsSettings
{
	constexpr int VOLUME_MAX = 10;			///< 音量の段階の上限
	constexpr int CAMERA_SPEED_MIN = 5;		///< カメラの速さの下限（0.5 倍）
	constexpr int CAMERA_SPEED_MAX = 20;	///< カメラの速さの上限（2 倍）
	constexpr int CAMERA_SPEED_UNIT = 10;	///< カメラの速さの、1 倍にあたる段階
	constexpr int EFFECT_MAX = 10;			///< 画面演出の強さの上限（100%）
	constexpr int DEAD_ZONE_MIN = 24;		///< デッドゾーンの下限（%）。エンジン（GamePad.cpp の INPUT_DEADZONE）が 24% より内側を 0 にしているので、これより狭くはできない
	constexpr int DEAD_ZONE_MAX = 40;		///< デッドゾーンの上限（%）
	constexpr int DEAD_ZONE_STEP = 2;		///< デッドゾーンを 1 回で変える量（%）

	/** settings.json を読む。ないとき・壊れているときは初期値にする（止めない）。2 回目からは何もしない（タイトルに戻るたびに読み直さない） */
	void Load();
	/** 今の値を settings.json に書く。書けなくても止めない（次に起動したとき初期値になるだけ） */
	void Save();
	/** 今の値 */
	const GameSettings& Get();
	/** 値を入れ替える。範囲の外の値は範囲に収める。使う所は毎フレーム Get で読むので、すぐ効く */
	void Set(const GameSettings& settings);

	/** BGM の音量の割合（0〜1。sound.json の音量に掛ける） */
	float GetBgmRate();
	/** 効果音の音量の割合（0〜1） */
	float GetSeRate();
	/** カメラの横の速さの倍率（camera.json の rotateSpeedX に掛ける） */
	float GetCameraSpeedRateX();
	/** カメラの縦の速さの倍率。上下反転のときはマイナスになる */
	float GetCameraSpeedRateY();
	/** 画面演出の強さ（0〜1。集中線・画面の光・視野角のキックに掛ける） */
	float GetEffectRate();
	/** スティックのデッドゾーン（0〜1。倒した量がこれより小さければ 0 にする） */
	float GetDeadZone();
}
