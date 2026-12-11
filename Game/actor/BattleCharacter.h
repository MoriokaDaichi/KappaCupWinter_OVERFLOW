#pragma once
#include "actor/Character.h"
#include "actor/CharacterCommand.h"
#include "actor/CharacterAnimation.h"
#include "actor/AimPose.h"
#include "actor/HandBones.h"
#include "actor/CharacterOutline.h"
#include "actor/characterState/BattleCharacterState.h"
#include "actor/characterState/CharacterStateId.h"
#include "actor/characterState/TransitionTable.h"
#include "grapple/Grapple.h"
#include "weapon/Gun.h"
#include "weapon/GunModel.h"
#include "weapon/EnemyGun.h"
#include "weapon/TurretModel.h"
#include "speed/SpeedSystem.h"
#include "param/GameParam.h"
#include "state/StateMachine.h"
#include <array>
#include <memory>
#include <vector>

class IController;

/** 待ち時間の種類 */
enum class EnCooldown : int
{
	WallRun,		///< 壁走り：離れてから、もう一度張り付けるまで
	Num				///< 種類の数（いちばん最後に置く）
};

/**
 * 戦うキャラ。プレイヤーも敵もこのクラス 1 つで作る（Player・Enemy という子クラスはない）
 * 違いは 2 つだけ: 渡す設定（キャラの JSON）と、渡す Controller（PlayerController か AIController か）
 * このクラスがするのは「部品を持つこと」と「毎フレームの呼ぶ順番」だけ。動きの中身は State と能力に書く
 */
class BattleCharacter : public Character
{
public:
	BattleCharacter();
	/** 体に付けたアンカーを消す（アンカーは別の GameObject なので、一緒には消えない） */
	~BattleCharacter() override;
	/** 設定に書いた部品（アニメーション・手の骨・State・能力・銃の見た目）を作る */
	bool Start() override;

public:
	/** コマンドを作る係を設定する */
	void SetController(IController* controller) { m_controller = controller; }
	/** 設定を渡す（NewGO の直後、Start より前に呼ぶ） */
	void SetParam(const CharacterParam& param) { m_param = &param; }
	/** 狙えるか（Start が済んでいて、まだ倒されていない）。Start の前は位置が決まっていないので狙わない */
	bool CanBeTargeted() const { return IsStart() && !IsDead() && IsActive(); }
	/**
	 * damage だけ体力を減らす。0 以下になったら倒れて（Defeat）true を返す。体力を持たないキャラは、代わりに基礎速度が減る
	 * by: 攻撃したキャラ（倒したときに撃破ブーストを受け取る）。いなければ nullptr
	 */
	bool TakeDamage(const float damage, BattleCharacter* by = nullptr);
	/** 倒れたときに消さず、隠しておくようにする（湧き直す敵に使う。作り直すとモデルの準備でゲームが止まるため） */
	void SetReuseOnDefeat(const bool isReuse) { m_isReuseOnDefeat = isReuse; }
	/** 隠しておいた体を position に戻す。体力・速さも最初に戻す */
	void Respawn(const Vector3& position);
	/**
	 * 線分 start〜end（太さの半径 extraRadius）が、弾の当たり判定のカプセル（設定の hitRadius・hitHeight）に当たるかを調べる
	 * 当たったら、線分の上で体に一番近い点を hitPoint に入れる
	 */
	bool IsHitBySegment(const Vector3& start, const Vector3& end, const float extraRadius, Vector3& hitPoint) const;
	/** 出てくる位置（足元）を決める（Start より前に呼ぶ） */
	void SetStartPosition(const Vector3& position) { m_startPosition = position; }
	/** 設定を返す（State も読む） */
	const CharacterParam& GetParam() const { return *m_param; }
	/**
	 * しびれさせる。knockback の速さではじき、しばらく動けなくする（電気柵・レーザー用）
	 * Stun の State を持たないキャラは何もしない
	 */
	void Stun(const Vector3& knockback);
	/** position へ瞬間移動する。速さを 0 にして空中の状態から始める（リセット（Respawn）・デバッグ画面・チェックポイント用） */
	void Warp(const Vector3& position);
	/** ワープした回数を返す。ワープしたことを知りたいクラス（GameCamera）が見る */
	int GetWarpCount() const { return m_warpCount; }
	/** 自分の攻撃が敵に当たった回数を返す。当たったことを知りたいクラス（HitMarker）が、前の値と比べて見る */
	int GetHitCount() const { return m_hitCount; }
	/** 自分が敵を倒した回数を返す（弾でも、グラップルで刺しても数える。HitMarker・DefeatFlash が見る） */
	int GetDefeatCount() const { return m_defeatCount; }

public:
	/** このフレームのコマンドを返す（State や能力が読む） */
	const CharacterCommand& GetCommand() const { return m_command; }
	/** ジャンプが押されたか */
	bool IsJumpTrigger() const;
	/** スティックが倒れているか */
	bool IsMoveInput() const;
	/** スティックとカメラから決めた進行方向を返す */
	Vector3 GetMoveDirection() const;
	/** グラップルが押されたか */
	bool IsGrappleTrigger() const;
	/** グラップルを離したか */
	bool IsGrappleRelease() const;
	/** 射撃ボタンを押しているか */
	bool IsShootPress() const;
	/** エイムボタンを押しているか */
	bool IsAimPress() const;
	/** 待ち時間を始める（seconds 秒たつまで使えなくする） */
	void StartCooldown(const EnCooldown id, const float seconds);
	/** 待ち時間が終わったか */
	bool IsCooldownOver(const EnCooldown id) const;
	/** 速度を返す（HUD やデバッグ表示で読む） */
	const SpeedSystem& GetSpeedSystem() const { return m_speed; }
	/** 速度を返す（書き換えられる。デバッグ画面用） */
	SpeedSystem& GetSpeedSystem() { return m_speed; }
	/** グラップルを持っているか */
	bool HasGrapple() const { return m_grapple != nullptr; }
	/** グラップルの能力を返す（持っているときだけ呼ぶ） */
	Grapple& GetGrapple() { return *m_grapple; }
	/** ロック中のアンカーを返す。グラップルがない・候補がないときは nullptr */
	Anchor* GetLockedAnchor() const { return m_grapple ? m_grapple->GetLockedAnchor() : nullptr; }
	/** スイングを始められるか */
	bool CanStartSwing() const { return GetLockedAnchor() != nullptr; }
	/** 銃を持っているか */
	bool HasGun() const { return m_gun != nullptr; }
	/** 銃を返す（持っているときだけ呼ぶ） */
	Gun& GetGun() { return *m_gun; }
	const Gun& GetGun() const { return *m_gun; }
	/** 敵用の銃を持っているか */
	bool HasEnemyGun() const { return m_enemyGun != nullptr; }

//stateが呼ぶ関数
public:
	/** スティックの向きに移動し、進む方向に体を向ける */
	void Move();
	/** 空中での移動。スティックの向きへ少しずつ曲がる（離すと勢いのまま） */
	void AirMove();
	/** 止まるまで減速する（Idle から呼ぶ） */
	void Decelerate();
	/** ジャンプする（上向きの速さを入れて、回数を1増やす） */
	void Jump();
	/** まだジャンプできるか（跳んだ回数が上限より少ないか） */
	bool CanJump() const { return m_jumpCount < m_param->jump.maxCount; }
	/** ジャンプの回数を 0 に戻す */
	void ResetJumpCount();
	/** ジャンプの回数を 1 増やす */
	void AddJumpCount();
	/** 地上のジャンプを使ったことにする（まだ跳んでいなければ回数を 1 にする） */
	void ConsumeGroundJump();
	/** 壁走りを始められるか */
	bool CanStartWallRun() const;
	/** 胸の位置を返す。ロープの手元と、銃口を決める基準に使う */
	Vector3 GetChestPosition() const;
	/** 弾を出す位置を返す。砲身があれば砲口、なければ胸 */
	Vector3 GetMuzzlePosition() const;

public:
	/** 状態を切り替える（ふつうは切り替え表が呼ぶ。ワープのように表の外から変えたいときだけ直接呼ぶ） */
	void ChangeState(const EnCharacterState id);
	/** 今の状態を返す（デバッグ画面の表示用） */
	EnCharacterState GetCurrentState() const { return m_stateMachine.GetCurrentState(); }
	/** id の状態を持っているか（設定の states に書いてあるか） */
	bool HasState(const EnCharacterState id) const { return m_stateMachine.HasState(id); }

protected:
	/** 1 フレームの行動。コマンド → ロック → 切り替え表と State → 体の傾き・アニメーション → 速さ → 構え → 射撃 の順に動かす */
	void UpdateAction() override final;
	/** 体を動かした後（骨の位置が決まった後）に、ワイヤーの手元と銃の見た目を手に合わせ、砲身を体の上に置く */
	void OnBodyUpdated() override;
	/** 体と、手に持つ銃と、砲身を描く */
	void Render(RenderContext& rc) override;

private:
	/**
	 * 倒れる。エフェクトと音を出し、by（倒したキャラ）に撃破ブーストを渡して、隠すか消す
	 * 弾で体力が 0 になったとき（TakeDamage）と、体のアンカーを離されたとき（UpdateBodyAnchor）の両方がここを通る
	 */
	void Defeat(BattleCharacter* by);
	/** 倒れた体を隠す（動かさない・描かない。当たり判定の線が見えないように、体も遠くへ動かす） */
	void Hide();
	/** 体のアンカーを胸へ動かし、離されていたら倒れる（abilities に "Anchor" があるキャラだけ） */
	void UpdateBodyAnchor();
	/** 設定の states に書いた State だけを作って登録し、切り替え表を作って、Idle から始める */
	void InitState();
	/** 設定の abilities に書いた能力を作る */
	void InitAbilities();
	/** コマンドを作り、待ち時間を進める */
	void UpdateCommand();
	/** 切り替え表を見て、必要なら State を切り替える。切り替えなかったら、今の State を動かす */
	void UpdateState();
	/** 待ち時間を進める（0 より下にはしない） */
	void UpdateCooldown();
	/** 体の見た目の傾きを、State が決めた目標へ少しずつ近づける（目標を出さなかったらまっすぐに戻る） */
	void UpdateModelTilt();
	/** 銃を構えているか（撃っている間と、やめてから少しの間。敵は狙っている間） */
	bool IsAiming() const;
	/** 構えている間、体をカメラの前向きに向ける */
	void FaceAimDirection();
	/** 上半身の構えの重みを進める。構えるのは、銃を構えていて、手が空いている状態（スイング・しびれ・突撃では構えない）のとき */
	void UpdateAimPose();
	/** 今の状態に合わせて、上乗せの速さを増やす・減らす（壁走りで増え、地上で減る） */
	void UpdateSpeedBonus();
	/** 設定の abilities に name があるか */
	bool HasAbility(const char* name) const;
	/** id に合う State を作って登録する（名前から State を作る工場） */
	void AddStateById(const EnCharacterState id);

private:
	/** Start を何フレームかに分けるための段階（1 フレームに 1 段ずつ。モデルの準備が重いので、ほかと重ねない） */
	enum class EnStartStep : int
	{
		Animation,	///< アニメーション（モデルに渡すので先）
		Body,		///< モデル・大きさ・手の骨・State・能力
		Weapon,		///< 銃・砲台の見た目
		Outline,	///< 輪郭線
	};
	EnStartStep m_startStep = EnStartStep::Animation;	///< Start で、次にやる段

private:
	static constexpr float MOVE_INPUT_THRESHOLD = 0.001f;						///< スティックを倒したとみなす境目（長さの2乗）
	static constexpr float HIDDEN_HEIGHT = -100000.0f;							///< 隠している間の、当たり判定の体の高さ（床のずっと下）
	static constexpr int COOLDOWN_NUM = static_cast<int>(EnCooldown::Num);		///< 待ち時間の種類の数

	IController* m_controller = nullptr;										///< コマンドを作る係（借りているだけ。プレイヤーのものは Game、敵のものは EnemySpawner が持つ）
	CharacterCommand m_command;													///< このフレームのコマンド
	std::array<float, COOLDOWN_NUM> m_cooldownTimers = {};						///< 待ち時間の残り（秒）
	SpeedSystem m_speed;														///< スピードシステム（基礎速度と上乗せ速度をもつ）
	const CharacterParam* m_param = nullptr;									///< このキャラの設定（nsGameParam が持っているものを借りる。SetParam で受け取る）
	const SpeedParam& m_speedParam = nsGameParam::Get().speed;					///< 速度の調整値（speed.json）
	Vector3 m_startPosition = Vector3::Zero;									///< 出てくる位置（足元）
	int m_jumpCount = 0;														///< いま何回跳んだか
	float m_hp = 0.0f;															///< 今の体力（設定に health があるキャラだけ使う）
	bool m_isReuseOnDefeat = false;												///< 倒れたときに消さず、隠しておくか
	int m_warpCount = 0;														///< ワープした回数
	int m_hitCount = 0;															///< 自分の攻撃が敵に当たった回数（相手の TakeDamage が増やす）
	int m_defeatCount = 0;														///< 自分が敵を倒した回数（相手の Defeat が増やす）
	StateMachine<BattleCharacter, EnCharacterState, BattleCharacterState> m_stateMachine;	///< 状態の切り替え役
	TransitionTable m_transitionTable;											///< 切り替え表（設定の transitions から作る）
	std::unique_ptr<Grapple> m_grapple;											///< グラップルの能力（abilities に "Grapple" があるときだけ作る）
	std::unique_ptr<Gun> m_gun;													///< 銃（abilities に "Gun" があるときだけ作る）
	std::unique_ptr<EnemyGun> m_enemyGun;										///< 敵の銃（abilities に "EnemyGun" があるときだけ作る）
	GOHandle<Anchor> m_bodyAnchor;												///< 体に付けたアンカー（abilities に "Anchor" があるときだけ作る。別の GameObject なので GOHandle）
	std::unique_ptr<CharacterAnimation> m_animation;							///< アニメーション（設定に animation があるときだけ作る）
	std::unique_ptr<AimPose> m_aimPose;											///< 撃っている間の上半身の構え（設定に animation があるときだけ作る）
	std::unique_ptr<HandBones> m_handBones;										///< 手の骨（設定に hands があるときだけ作る）
	std::unique_ptr<GunModel> m_gunModel;										///< 手に持つ銃の見た目（銃と手の骨の両方があるときだけ作る）
	std::unique_ptr<TurretModel> m_turretModel;									///< 砲身の見た目（設定に turret があるときだけ作る）
	std::unique_ptr<CharacterOutline> m_outline;								///< 体の輪郭線（設定に outline があるときだけ作る。砲身の分は TurretModel が持つ）
};
