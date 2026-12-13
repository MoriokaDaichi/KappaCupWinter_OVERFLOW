#pragma once

/** ゲームで使う音の種類（番号はエンジンの WaveFileBank に登録するときにも使う） */
enum class EnSound : int
{
	Bgm,			///< BGM（くり返す）
	Run,			///< 走っている間の音（くり返す）
	Jump,			///< ジャンプ
	Shoot,			///< 射撃
	Hit,			///< 着弾（プレイヤーの弾が敵に当たった）
	Defeat,			///< 撃破
	Explosion,		///< 爆発弾（敵を巻き込んだ）
	Damage,			///< 被弾（プレイヤー）
	FirewallBreak,	///< 巨大ファイアウォールを突き破る
	GrappleShoot,	///< グラップルのワイヤーを撃つ
	GrappleHook,	///< グラップルがアンカーに刺さる
	Swing,			///< スイング中の「シュィーン」（くり返す）
	DashPad,		///< ダッシュ板に乗った
	FenceShock,		///< 電気柵で感電した
	LaserHit,		///< レーザーに当たった
	BgmLv1,			///< BGM の Lv1〜2 の層（bgm.wav の高い音を削ったもの。同じ長さで Bgm と同時に鳴らし、音量だけ入れ替える）
	BgmLv3,			///< BGM の Lv3〜4 の層（同上。Lv1 より明るい）
	TitleBgm,		///< タイトルの BGM（くり返す）
	ResultBgm,		///< リザルトの BGM（くり返す）
	LevelUp,		///< 速度 Lv が上がった
	LevelDown,		///< 速度 Lv が下がった
	OverdriveStart,	///< OVERDRIVE に入った
	OverdriveLoop,	///< OVERDRIVE の間ずっと鳴るうなり（くり返す）
	SignalLost,		///< 落ちて SIGNAL LOST が出た
	TitleDive,		///< タイトルで画面に吸い込まれる
	UiCursor,		///< メニューのカーソルを動かした
	UiDecide,		///< メニューで決めた
	UiCancel,		///< メニューを閉じた
	PauseOpen,		///< ポーズを開いた
	ResultCount,	///< リザルトの数え上げの「カチカチ」
	ResultRank,		///< リザルトのランクを押した
	LockOn,			///< 敵をロックした
	EnemyCharge,	///< 敵が狙い始めた（予告線が出た）
	LaserHum,		///< ついているレーザーの壁のうなり（近いほど大きい。くり返す）
	Goal,			///< 巨大ファイアウォールを突破してゴールした
	Opening,		///< タイトルのオープニング動画の音（くり返す音として鳴らし、終わったら止める。止めるまでくり返さないよう、動画と引きより長くしてある）
	Num				///< 種類の数（いちばん最後に置く）
};

/**
 * 音の読み込みと再生。音量は Assets/param/sound.json（F5 で読み直すと、次に鳴らす音から変わる）に、設定画面の音量（nsSettings。BGM と効果音で別）を掛ける
 * 距離で音量が変わらない 2D の音だけを使う。遠くの音（敵の射撃など）は鳴らさない
 */
namespace nsSound
{
	/** すべての音を読む。タイトルの Start で呼ぶ（2 回目からは何もしない）。読めなかった音は鳴らさない（止めない） */
	void Load();
	/** 1 回鳴らす。鳴り終わったら SoundSource が自分で消える */
	void Play(const EnSound id);
	/**
	 * くり返す音を鳴らすか止めるかを決める。同じ音は 1 つしか鳴らさないので、毎フレーム呼んでよい
	 * @param isPlaying		true で鳴らす（鳴っていれば何もしない）、false で止める
	 * @param volumeRate	sound.json の音量に掛ける割合（速さで大きさを変えるときに使う）
	 * @param pitchRate		音の高さの割合（1 でそのまま、2 で 1 オクターブ上。2 まで）
	 */
	void SetLoop(const EnSound id, const bool isPlaying, const float volumeRate = 1.0f, const float pitchRate = 1.0f);
	/** 鳴っているくり返す音（BGM など）の音量を、今の設定で掛け直す。設定画面で音量を変えたときに呼ぶ（ポーズ中は SetLoop が呼ばれないため） */
	void RefreshVolumes();
	/** くり返す音を全部止めて消す。Game が消えるときに呼ぶ（くり返す音は自分で消えないため） */
	void StopAllLoops();
}
