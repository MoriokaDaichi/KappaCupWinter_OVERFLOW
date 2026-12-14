#pragma once
#include <array>
#include <string>
#include <vector>

/**
 * 調整用の値。Assets/param/ の JSON から読む
 * JSON のキーはメンバ名と同じつづりにする（JSON にはコメントが書けないので、意味と単位はここに書く）
 */

/** キャラクターの値（Assets/param/chara/ の JSON。プレイヤーも敵も同じ形） */
struct CharacterParam
{
	/** 体 */
	struct Body
	{
		float radius = 0.0f;			///< 当たり判定のカプセルの半径
		float height = 0.0f;			///< カプセルの筒の部分の長さ（全体の高さは height + radius × 2。Medea の身長 165 に合わせる）
		float chestHeight = 0.0f;		///< 足元から胸までの高さ。壁を探すレイ・ロープの手元・ロックの視線に使う
		float tiltLerpRate = 0.0f;		///< 体の見た目の傾き（スイング・壁走り）を目標に近づける速さ。1秒あたりの割合
		float modelScale = 0.0f;		///< 見た目の倍率（砲身にも掛ける。Start で 1 回だけ使うので、F5 では変わらない）
		float hitRadius = 0.0f;			///< 弾の当たり判定のカプセルの半径（体がぶつかる判定とは別。敵は見た目より大きくして当てやすくする）
		float hitHeight = 0.0f;			///< 弾の当たり判定のカプセルの筒の部分の長さ（全体の高さは hitHeight + hitRadius × 2）
	};
	/** 地上・空中の移動 */
	struct Move
	{
		float groundAccel = 0.0f;		///< 地上で加速する量（1秒あたり）
		float groundDecel = 0.0f;		///< 地上で減速する量（1秒あたり）
		float airControl = 0.0f;		///< 空中で、目標の速さに1秒あたりに近づく割合
	};
	/** ジャンプ */
	struct Jump
	{
		float speed = 0.0f;				///< 跳んだ瞬間の上向きの速さ
		int maxCount = 0;				///< 何回ジャンプできるか
	};
	/** ウォールラン */
	struct WallRun
	{
		float checkLength = 0.0f;		///< 壁を探すレイの長さ
		float normalYLimit = 0.0f;		///< 壁の向き（法線）の y の絶対値がこれより小さければ壁とみなす
		float speed = 0.0f;				///< 壁を走る最低の速さ（速度システムの値のほうが速ければ、そちらで走る）
		float minSpeed = 0.0f;			///< 壁走りを始めるのに必要な横の速さ
		float gravityScale = 0.0f;		///< 壁走り中の重力の倍率
		float stickSpeed = 0.0f;		///< 壁に押し付ける速さ
		float maxTime = 0.0f;			///< 落ちずに壁を走れる時間（秒）。過ぎるとゆっくりずり落ちる
		float jumpSpeedUp = 0.0f;		///< 壁ジャンプで上に跳ぶ速さ
		float jumpSpeedOut = 0.0f;		///< 壁ジャンプで壁から離れる速さ
		float reattachTime = 0.0f;		///< 壁を離れてから、もう一度張り付けるまでの時間（秒）
		float tiltAngle = 0.0f;			///< 壁走り中に、体を壁から離す向きへ傾ける角度（度）。足が壁につく高さを中心に回す
	};
	/** アンカーの自動ロック */
	struct Lock
	{
		float maxDistance = 0.0f;		///< ロックできる距離
		float maxAngle = 0.0f;			///< 画面の中央からの角度の上限（度）
		float angleWeight = 0.0f;		///< 角度の点の重み
		float distanceWeight = 0.0f;	///< 距離の点の重み
		float keepBonus = 0.0f;			///< 今ロックしているアンカーに足すおまけの点
	};
	/** グラップルのスイング */
	struct Swing
	{
		float wireShootSpeed = 0.0f;	///< ワイヤーの先が飛んでいく速さ（1秒あたり。3000 先まで約 0.4 秒）
		float startLift = 0.0f;			///< 地上でつかんだときに浮かせる上向きの速さ
		float pullRate = 0.0f;			///< ロープが伸びた分を、1秒あたりに戻す割合
		float reelSpeed = 0.0f;			///< 巻き上げでアンカーへ引き寄せる速さ（1秒あたり）
		float minRopeLength = 0.0f;		///< 巻き上げを止めるロープの長さ。ここからは振り子だけ
		float reelEase = 0.0f;			///< 最短の長さまでの残りに掛けて巻き上げの速さを決める（近いほど遅い）
		float pumpAccel = 0.0f;			///< スティックでこいだときの加速（1秒あたり）
		float faceMinSpeed = 0.0f;		///< スイング中に体の向きを変える、横の速さの下限
		float maxSpeed = 0.0f;			///< スイング中に出せる速さの上限
		float releaseBoost = 0.0f;		///< スイングを離したとき、進んでいる向きに足す速さ
		float releaseLift = 0.0f;		///< スイングを離したとき、上に足す速さ
		float releaseMinSpeed = 0.0f;	///< スイングを離したとき、これより遅いときはブーストしない
		float hookSoundLead = 0.0f;		///< 刺さる音を、ワイヤーが届くこの秒数だけ前に鳴らす（音の立ち上がりの遅れを先取りする）
		float limitStartAngle = 0.0f;	///< 上りで、真下からこの角度（度）を越えたら、振れすぎないよう速さを抑え始める
		float limitMaxAngle = 0.0f;		///< 振れる角度の上限（度。真下から測る）。ここまで上がりきる速さに抑える
		float limitRate = 0.0f;			///< 速さを抑えるとき、1秒あたりに目標へ近づける割合（大きいほどすぐ抑える）
		float releaseMaxUpSpeed = 0.0f;	///< 離したときの上向きの速さの上限。超えた分は前へ回す
		float releaseForwardRate = 0.0f;	///< 上向きの超えた分のうち、前へ回す割合（残りは捨てる。遅く離すほど得にならないように）
	};
	/** 切り替え表の 1 行（JSON の transitions の 1 つ）。名前の一覧は actor/characterState/StateTransition.h */
	struct Transition
	{
		std::string from;						///< どの State のときか（"Any" ならどの State からでも）
		std::vector<std::string> when;			///< 条件の名前。全部成り立ったら切り替える
		std::string to;							///< 行き先の State
		std::vector<std::string> actions;		///< 切り替える前にやること（JSON のキーは "do"。書かなければなし）
	};
	/** アニメーション（書いたキャラだけ流す。名前の一覧は actor/CharacterAnimation.h） */
	struct Animation
	{
		/** 1 つのアニメーション */
		struct Clip
		{
			std::string anim;				///< どのアニメーションか（CharacterAnimation.h の ANIM_NAMES の名前。全部 1 回ずつ書く）
			std::string file;				///< tka のファイル名
			bool loop = false;				///< 繰り返すか
		};
		/** 撃っている間、上半身だけ重ねる構えの姿勢（actor/AimPose） */
		struct AimPose
		{
			std::string file;				///< 構えの tka のファイル名（この中の 1 つの時刻の姿勢だけを使う）
			float time = 0.0f;				///< tka の中の、どの時刻の姿勢を使うか（秒）
			std::string rootBone;			///< 上半身のいちばん根元の骨の名前（この骨と、その先の骨を全部構えにする）
			float blendInTime = 0.0f;		///< 撃ち始めてから、構えに変わりきるまでの時間（秒）
			float blendOutTime = 0.0f;		///< 構えをやめてから、元の動きに戻りきるまでの時間（秒）
			/** 上や下を狙ったときに、上半身を傾ける骨 1 本分 */
			struct PitchBone
			{
				std::string bone;			///< 骨の名前（rootBone か、その先の骨）
				float rate = 0.0f;			///< 傾ける角度のうち、この骨が受け持つ割合（全部の骨で足して 1 にする）
			};
			std::vector<PitchBone> pitchBones;	///< 上下に狙ったときに傾ける骨（背骨に分けて受け持たせると、自然に曲がる）
			float maxPitch = 0.0f;			///< 上半身を上下に傾ける角度の上限（度）
		};
		std::vector<Clip> clips;				///< アニメーションの一覧
		AimPose aimPose;						///< 撃っている間の上半身の構え
		float fastFallSpeed = 0.0f;			///< 落ちる速さがこれを超えたら、手足をばたつかせる落下アニメーションにする（重力の maxFallSpeed より小さくする）
		float landMinSpeed = 0.0f;			///< 着地したときの落ちる速さがこれを超えたら、着地のアニメーションを流す（小さな段差では流さない）
		float interpolateTime = 0.0f;		///< アニメーションを切り替えるときに、前のものとなめらかにつなぐ時間（秒）
	};
	/** 手の骨の名前（書いたキャラだけ、ワイヤーを両手の間から出し、銃を右手に持たせる） */
	struct Hands
	{
		std::string left;						///< 左手
		std::string right;						///< 右手（銃の向きにも使う）
		std::string rightMiddle;				///< 右手の中指の付け根（銃を握る位置＝右手との間）
	};

	/** 体力（書いたキャラだけ弾が当たる。プレイヤーは速度が盾なので持たない） */
	struct Health
	{
		float maxHp = 0.0f;				///< 最初の体力。弾の damage の分だけ減り、0 以下で倒れる
		float killBoost = 0.0f;			///< 倒した相手の基礎速度に足す量（敵の種類で変える）
	};

	/** 台座の上に載せる砲身（書いたキャラだけ持つ）。長さは倍率 1 のときのモデルの大きさに合わせる（body.modelScale を掛けて使う） */
	struct Turret
	{
		std::string model;				///< 砲身のモデルのファイル名（.tkm）
		float height = 0.0f;			///< 足元から砲身のモデルの原点（底）までの高さ
		float pivotHeight = 0.0f;		///< 砲身の原点から回す中心までの高さ
		float muzzleHeight = 0.0f;		///< 砲身の原点から砲口までの高さ
		float muzzleForward = 0.0f;		///< 砲身の原点から砲口までの前への長さ
		float maxPitch = 0.0f;			///< 上下に向ける角度の上限（度）
	};

	/** 敵が撃つための値（書いたキャラだけ持つ） */
	struct Shooter
	{
		float detectRange = 0.0f;		///< 砲口からプレイヤーの胸まで、この距離より近いと見つける
		float aimTime = 0.0f;			///< 狙う（予告線を出す）秒数
		float cooldownTime = 0.0f;		///< 撃った後に休む秒数
		float leadRate = 0.0f;			///< 先読みの割合（0 で今の位置、1 で完全に先読み）
	};

	/** 重力なしで飛ぶための値（states に "Fly" があるキャラだけ読む） */
	struct Fly
	{
		float speed = 0.0f;				///< 飛ぶ速さ
		float accel = 0.0f;				///< その速さに近づく加速（1 秒あたり）
	};

	/** しびれ（states に "Stun" があるキャラだけ読む） */
	struct Stun
	{
		float time = 0.0f;				///< しびれて動けない秒数
	};

	/** 巨大ファイアウォールへの突撃（states に "Dash" があるキャラだけ読む） */
	struct Dash
	{
		float upAngle = 0.0f;			///< 水平から上へ向ける角度（度。表紙の軌跡がおよそ 15 度）
		float minSpeed = 0.0f;			///< いちばん遅いときの速さ（遅いと壁まで間延びするため）
	};

	/** 敵の動き（書いたキャラだけ持つ。spawn.json に出す敵には必ず書く） */
	struct Ai
	{
		float stopDistance = 0.0f;			///< 相手にこれより近づいたら止まる（ぶつかり続けないように）
		float patrolArriveDistance = 0.0f;	///< 往復の端にこれより近づいたら着いたとして折り返す（ぴったりには止まれないので）
	};

	/** 輪郭線（書いたキャラだけ持つ。遠くからでも敵を見つけやすくする） */
	struct Outline
	{
		std::array<float, 3> color = {};	///< 線の色（RGB。1 より大きいと Bloom で光る）
		float width = 0.0f;				///< 線の太さ。カメラからの距離に掛ける（遠くても画面の上で同じくらいの太さになる）
	};

	std::string model;		///< モデルのファイル名（.tkm）
	std::vector<std::string> abilities;		///< 持つ能力の名前（"Grapple"・"Gun"・"EnemyGun"）。書いていない能力は作らない
	std::vector<std::string> states;		///< 使う State の名前（"Idle"・"Run"・"Air"・"WallRun"・"Swing"）
	std::vector<Transition> transitions;	///< 切り替え表。上から順に調べ、最初に成り立った行で切り替える
	Body body;
	Move move;
	Jump jump;
	WallRun wallRun;
	Lock lock;
	Swing swing;
	Animation animation;
	bool hasAnimation = false;		///< JSON に animation を書いたか
	Hands hands;
	bool hasHands = false;			///< JSON に hands を書いたか
	Health health;
	bool hasHealth = false;			///< JSON に health を書いたか
	Turret turret;
	bool hasTurret = false;			///< JSON に turret を書いたか
	Shooter shooter;
	bool hasShooter = false;		///< JSON に shooter を書いたか
	Fly fly;
	Stun stun;
	Dash dash;
	Outline outline;
	bool hasOutline = false;		///< JSON に outline を書いたか
	Ai ai;
	bool hasAi = false;				///< JSON に ai を書いたか
};

/** カメラの値（camera.json） */
struct CameraParam
{
	float distance = 0.0f;				///< 注視点からカメラまでの距離
	float targetHeight = 0.0f;			///< 足元から注視点までの高さ（胸から頭くらい）
	float rotateSpeedX = 0.0f;			///< 左右に回る速さ（度/秒）
	float rotateSpeedY = 0.0f;			///< 上下に回る速さ（度/秒）。左右より遅くすると扱いやすい
	float pitchMin = 0.0f;				///< 見下ろせる限界（度）
	float pitchMax = 0.0f;				///< 見上げられる限界（度）。上げすぎると地面にめり込む
	float viewAngleNormal = 0.0f;		///< 通常時の視野角（度）
	float viewAngleMax = 0.0f;			///< 最高速のときの視野角（度）
	float viewAngleLerpRate = 0.0f;		///< 速さの割合（視野角と引く距離）が目標へ近づく速さ（1秒あたり）
	float maxSpeedForFov = 0.0f;		///< この速さで視野角と引く距離が最大になる
	float collisionRadius = 0.0f;		///< 壁めり込みを防ぐ球の半径（Start でだけ使うので、読み直しても変わらない）
	float nearClip = 0.0f;				///< 近くの描画の限界（Start でだけ使う）。near は Windows のマクロと重なるので使わない
	float farClip = 0.0f;				///< 遠くの描画の限界（Start でだけ使う。ステージが広いので大きめ）
	float shoulderOffset = 0.0f;		///< 注視点を右にずらす量
	float levelUpViewAngleKick = 0.0f;	///< 速度 Lv が上がった瞬間に、視野角を広げる量（度）
	float levelUpKickTime = 0.0f;		///< 広げた視野角が戻るまでの時間（秒）
	float pivotFollowRate = 0.0f;		///< スイング以外（地上・空中・壁走り）で1秒あたりに差を縮める割合
	float swingPivotFollowRate = 0.0f;	///< スイング中の1秒あたりに差を縮める割合
	float pivotMaxLag = 0.0f;			///< 注視点の高さの遅れの上限（cm）
	float speedPullBack = 0.0f;			///< 最高速のときに、カメラを後ろへ引く距離（cm。0 で引かない）
	float wallRunRollAngle = 0.0f;		///< 壁走り中に、カメラを壁から離れる側へ傾ける角度（度。0 で傾けない）
	float wallRunRollRate = 0.0f;		///< カメラの傾きが目標へ近づく速さ（1秒あたりに差を縮める割合）
	float shoulderSwapTime = 0.0f;		///< カメラを反対の肩へ移しきるまでの秒数（0 で一瞬）
	float defeatViewAngleKick = 0.0f;	///< 敵を倒した瞬間に、視野角を広げる量（度。Lv アップより弱く）
	float defeatKickTime = 0.0f;		///< 撃破で広げた視野角が戻るまでの時間（秒）
	float levelDownViewAngleKick = 0.0f;	///< 速度 Lv が下がった瞬間に、視野角を変える量（度。マイナスで狭める）
	float levelDownKickTime = 0.0f;		///< Lv ダウンで変えた視野角が戻るまでの時間（秒）
	float breachSideDistance = 0.0f;	///< 突破の構図: プレイヤーの横（+X）へ離す距離（cm）
	float breachHeight = 0.0f;			///< 突破の構図: 注視点からカメラを上げる高さ（cm）
	float breachTargetHeight = 0.0f;	///< 突破の構図: 足元から注視点までの高さ（cm）
	float breachAhead = 0.0f;			///< 突破の構図: カメラをプレイヤーより前（+Z）に置く距離（cm）
	float breachLookAhead = 0.0f;		///< 突破の構図: 注視点をカメラより前に置く距離（cm。進む先を広く見せる）
	float breachStopDistance = 0.0f;	///< 突破の構図: 壁の手前の面からこの距離の所で、カメラが止まる（cm）
	float breachViewAngle = 0.0f;		///< 突破の構図の視野角（度）
	float shoulderWallMargin = 0.0f;	///< 肩の点が壁に当たったとき、体の中心の方へ戻す量（cm）
};

/** 重力の値（gravity.json） */
struct GravityParam
{
	float gravity = 0.0f;				///< 重力の強さ（1秒あたりに増える落下速度）
	float fallMultiplier = 0.0f;		///< 落ちているときに重力に掛ける倍率
	float maxFallSpeed = 0.0f;			///< 落下速度の上限
};

/** アンカーの値（anchor.json） */
struct AnchorParam
{
	float normalScale = 0.0f;			///< ふだんの大きさ（1 で直径100）
	float lockedScale = 0.0f;			///< ロック中の大きさ
};

/** 銃と弾の値（gun.json） */
struct GunParam
{
	float range = 0.0f;					///< 有効射程
	float bulletLifeTime = 0.0f;		///< 弾丸が何秒残るか
	float aimHoldTime = 0.0f;			///< 撃つのをやめてから、体を前に向けておく時間・秒
	float muzzleRight = 0.0f;			///< 銃口の位置。胸から体の右へずらす量
	float muzzleForward = 0.0f;			///< 銃口の位置。胸から体の前へずらす量
	float lockDistance = 0.0f;			///< この距離より遠い敵はロックしない
	float lockTime = 0.0f;				///< 四角に入れ続けてからロックするまでの時間（秒）。ロックした敵が四角から出ても、同じ時間だけはロックを残す
	float homingSpeed = 0.0f;			///< ホーミング弾の速さ
	float homingTurnRate = 0.0f;		///< ホーミング弾が 1 秒に相手の方へ曲がる割合
	float lockShootInterval = 0.0f;		///< ロック中に撃つ間隔（秒）
	float splitDelay = 0.0f;			///< ロック中に撃った弾が分裂するまでの時間（秒）

	struct Level
	{
		float shootInterval = 0.0f;			///< 射撃間隔（秒）
		float damage = 0.0f;				///< 弾 1 発のダメージ（爆発も同じ量）
		float bulletSpeed = 0.0f;			///< 弾丸の速さ
		float bulletScale = 0.0f;			///< 弾丸の大きさ
		bool pierce = false;				///< 弾が貫通するかどうか
		float explosionRadius = 0.0f;		///< 爆発の半径（0 なら爆発しない）
		int lockCount = 0;					///< 一度にロックできる数（0 ならロックしない）
		float lockBoxWidth = 0.0f;			///< ロックする四角（画面の中央）の幅（ピクセル。画面は 1920×1080）
		float lockBoxHeight = 0.0f;			///< ロックする四角の高さ（ピクセル）
	};

	std::vector<Level> levels;				///< レベルの一覧
};

/** 敵の弾の値（enemy_bullet.json） */
struct EnemyBulletParam
{
	float speed = 0.0f;				///< 弾の速さ
	float lifeTime = 0.0f;			///< 弾が何秒残るか
	float scale = 0.0f;				///< 弾の大きさ
	float damage = 0.0f;			///< 当たったときに相手の基礎速度を減らす量
};

/** 敵が狙っている間に出す予告線の値（warning_line.json） */
struct WarningLineParam
{
	float thickness = 0.0f;			///< 太さ（直径）
	float startThickness = 0.0f;	///< 出始めの太さ（直径）。growTime かけて thickness まで太くなる
	float growTime = 0.0f;			///< 出始めから thickness になるまでの秒数
	float brightness = 0.0f;		///< 光の強さ（1 より大きいと Bloom で光る）
	float pastTargetLength = 0.0f;	///< 狙う点からさらに伸ばす長さ（狙う点で切れると、相手を貫いているように見えないため）
};

/** 各要素が初めて出る場所で出す案内（tutorial.json） */
struct TutorialParam
{
	/** 案内 1 つ */
	struct Message
	{
		float z = 0.0f;					///< プレイヤーがこの奥行き（z）を越えたら出す
		std::string text;				///< 出す文字（日本語でよい。UTF-8 で書く。MAX_TEXT_LENGTH 文字まで）
	};

	static constexpr int MAX_TEXT_LENGTH = 16;	///< 案内の文字数の上限（日本語の文字の数。帯の幅に収まる数。GameParam は HUD を知らないので、ここに置く）

	float showTime = 0.0f;				///< 1 つの案内を出しておく秒数
	std::vector<Message> messages;		///< 案内の一覧（z の小さい順に並べる）
};

/** グラップルのワイヤーの値（grappleWire.json） */
struct GrappleWireParam
{
	float thicknessScale = 0.0f;		///< 太さの倍率（1 で直径 2）
};

/** 速度システムの値（speed.json） */
struct SpeedParam
{
	float baseMin = 0.0f;				///< 基礎速度の下限
	float baseMax = 0.0f;				///< 基礎速度の上限
	float bonusMax = 0.0f;				///< 上乗せの上限
	float groundDecay = 0.0f;			///< 地上にいるときに、上乗せが1秒あたりに減る量
	float idleDecay = 0.0f;				///< 止まっているときに、上乗せが1秒あたりに減る量
	float wallRunGain = 0.0f;			///< 壁走り中に、上乗せが1秒あたりに増える量
	std::array<float, 4> levelUpSpeeds = {};	///< Lv2・3・4・5 になる速さ
	float maxSpeed = 0.0f;				///< メーターが振り切る速さ
	float surgeSpeed = 0.0f;			///< ダッシュ板に乗ったときに、少しの間だけ走る速さに足す量（上乗せの上限とは別。Lv とメーターには入れない）
	float surgeDecay = 0.0f;			///< その足した量が、1秒あたりに減る量
};

/** エフェクトの値（effect.json） */
struct EffectParam
{
	/** プレイヤーがまとう速さのオーラ */
	struct SpeedAura
	{
		float depthOffset = 0.0f;			///< 板を胸からカメラの奥へずらす量（cm。体が手前に重なるように）
		float overdriveFollowRate = 0.0f;	///< OVERDRIVE の色へ近づく速さ（1 秒あたりに差を縮める割合）
		float directionFollowRate = 0.0f;	///< なびく向きが今の進む向きへ近づく速さ（急に向きを変えても、なびきがパッと変わらないように）
	};

	/** 速さの炎（メーターの炎と軌跡の炎で同じ値を使う） */
	struct SpeedFlame
	{
		float startLevel = 0.0f;			///< 炎が出始める「Lv ＋ 針の割合」（2.5 で Lv2 の針が半分のところ）
		float fullLevel = 0.0f;				///< 炎がいちばん強くなる「Lv ＋ 針の割合」（6 で Lv5 を振り切ったところ）
		float followRate = 0.0f;			///< 炎の強さが目標へ近づく速さ（1 秒あたりに差を縮める割合。急に出たり消えたりしないように）
	};

	float hitScale = 0.0f;				///< 着弾のエフェクトの拡大率
	float defeatScale = 0.0f;			///< 撃破のエフェクトの拡大率
	float bulletScale = 0.0f;			///< 弾の光の筋の拡大率。gun.json の Lv ごとの bulletScale に掛ける
	float hitStopTime = 0.0f;			///< 弾が当たった敵を止める秒数（0 で止めない）
	float hitShake = 0.0f;				///< 止めている間に敵を左右に震わせる幅
	SpeedAura speedAura;				///< 速さのオーラ
	SpeedFlame speedFlame;				///< 速さの炎
};

/** 音量（sound.json）。0 で無音、1 でそのまま（mix だけは音量以外） */
struct SoundParam
{
	/** 音の混ぜ方（音量以外） */
	struct Mix
	{
		float swingMinVolumeRate = 0.0f;	///< スイングの音の、止まりかけのときの音量の割合（速さが 0 でも少し鳴らす）
		float swingMinPitch = 0.0f;			///< スイングの音の、止まりかけのときの高さの割合
		float swingMaxPitch = 0.0f;			///< スイングの音の、いちばん速いときの高さの割合
		int bgmLv3Level = 0;				///< この速度 Lv から、BGM を Lv3 の層にする
		int bgmFullLevel = 0;				///< この速度 Lv から、BGM を全部の層にする
		float bgmLayerFadeTime = 0.0f;		///< BGM の層を入れ替える秒数（急に変わって耳につかないように）
	};

	Mix mix;							///< 音の混ぜ方
	float bgm = 0.0f;					///< BGM
	float run = 0.0f;					///< 走っている間の音
	float jump = 0.0f;					///< ジャンプ
	float shoot = 0.0f;					///< 射撃
	float hit = 0.0f;					///< 着弾（プレイヤーの弾）
	float defeat = 0.0f;				///< 撃破
	float explosion = 0.0f;				///< 爆発弾
	float damage = 0.0f;				///< 被弾（プレイヤー）
	float firewallBreak = 0.0f;			///< 巨大ファイアウォールを突き破る
	float grappleShoot = 0.0f;			///< グラップルのワイヤーを撃つ
	float grappleHook = 0.0f;			///< グラップルがアンカーに刺さる
	float swing = 0.0f;					///< スイング中の「シュィーン」（いちばん速いときの音量。遅いほど小さくなる）
	float dashPad = 0.0f;				///< ダッシュ板に乗った
	float fenceShock = 0.0f;			///< 電気柵で感電した
	float laserHit = 0.0f;				///< レーザーに当たった
	float bgmLv1 = 0.0f;				///< BGM の Lv1〜2 の層
	float bgmLv3 = 0.0f;				///< BGM の Lv3〜4 の層
	float titleBgm = 0.0f;				///< タイトルの BGM
	float resultBgm = 0.0f;				///< リザルトの BGM
	float levelUp = 0.0f;				///< 速度 Lv が上がった
	float levelDown = 0.0f;				///< 速度 Lv が下がった
	float overdriveStart = 0.0f;		///< OVERDRIVE に入った
	float overdriveLoop = 0.0f;			///< OVERDRIVE の間のうなり
	float signalLost = 0.0f;			///< 落ちて SIGNAL LOST が出た
	float titleDive = 0.0f;				///< タイトルで画面に吸い込まれる
	float uiCursor = 0.0f;				///< メニューのカーソルを動かした
	float uiDecide = 0.0f;				///< メニューで決めた
	float uiCancel = 0.0f;				///< メニューを閉じた
	float pauseOpen = 0.0f;				///< ポーズを開いた
	float resultCount = 0.0f;			///< リザルトの数え上げ
	float resultRank = 0.0f;			///< リザルトのランク
	float lockOn = 0.0f;				///< 敵をロックした
	float enemyCharge = 0.0f;			///< 敵が狙い始めた
	float laserHum = 0.0f;				///< レーザーの壁のうなり（いちばん近いときの音量）
	float goal = 0.0f;					///< ゴールした
	float opening = 0.0f;				///< タイトルのオープニング動画の音（動画とは別の WAV。効果音をまとめて 1 本にしたもの）
};

/** 敵を出す場所の値（spawn.json） */
struct SpawnParam
{
	/** 敵を出す場所 1 つ */
	struct Point
	{
		std::string chara;					///< どの敵か（"Aegis"・"Firewall"・"Crawler"）
		std::array<float, 3> position = {};	///< 足元の位置（x, y, z）
		float respawnTime = 0.0f;			///< 倒されてから湧き直すまでの時間（秒）。0 なら湧き直さない
		float respawnRadius = 0.0f;			///< プレイヤーがここからこの距離以内にいる間だけ、湧き直しの時間が進む（敵が湧き直す区間）
		std::array<float, 3> patrolTo = {};	///< 往復するもう一方の端（x, y, z）。position との間を行き来する
		bool hasPatrol = false;				///< JSON に patrolTo を書いたか（書かなければ巡回しない）
	};

	std::vector<Point> points;				///< 敵を出す場所の一覧
};

/** ステージの値（stage.json） */
struct StageParam
{
	static constexpr int MAX_BLOCK = 256;			///< 箱の数の上限（インスタンシングの枠の数）
	static constexpr int MAX_TOWER = 128;			///< 遠景のビルの数の上限
	static constexpr int MAX_HAZARD = 32;			///< 穴の底の数の上限
	static constexpr int MAX_PROP = 512;			///< 小物の数の上限（種類ごと）
	static constexpr int PROP_TYPE_COUNT = 5;		///< 小物の種類の数
	static constexpr int INVALID_PROP_TYPE = -1;	///< FindPropType が、知らない名前のときに返す番号

	/** 小物の種類 1 つ */
	struct PropType
	{
		const char* name;	///< JSON の model に書く名前。モデルは Assets/modelData/stage/stage_<name>.tkm
		float tint;			///< 色（0 でシアン、1 でマゼンタ）
		float colliderWidth;	///< 当たり判定の幅（倍率が 1 のとき）。0 なら当たり判定なし
		float colliderHeight;	///< 当たり判定の高さ
		float colliderDepth;	///< 当たり判定の奥行き
		float colliderCenterY;	///< 原点から当たり判定の中心までの高さ
	};

	/** 小物の種類の一覧 */
	static constexpr PropType PROP_TYPES[PROP_TYPE_COUNT] = {
		{ "gate_pillar", 0.0f, 200.0f, 2500.0f, 200.0f, 1250.0f },
		{ "gate_beam", 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },		// スイングが引っかかるので付けない
		{ "wall_pillar", 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },	// 走りと壁走りが引っかかるので付けない
		{ "cable", 0.0f, 0.0f, 0.0f, 0.0f, 0.0f },			// 同じ理由で付けない
		{ "machine", 1.0f, 700.0f, 500.0f, 700.0f, -250.0f },	// 下へ細くなる形なので、幅は中段に合わせる
	};

	/** 小物の種類の番号を返す。知らない名前なら INVALID_PROP_TYPE */
	static int FindPropType(const std::string& name)
	{
		for (int i = 0; i < PROP_TYPE_COUNT; i++)
		{
			if (name == PROP_TYPES[i].name)
			{
				return i;
			}
		}
		return INVALID_PROP_TYPE;
	}

	/** 箱 1 つ */
	struct Block
	{
		std::array<float, 3> position = {};	///< 中心の位置（x, y, z）
		std::array<float, 3> size = {};		///< 幅・高さ・奥行き
	};

	/** 壁に貼るダッシュ板 1 つ（判定は箱。見た目の板は side の側の面に立てて描く） */
	struct WallPad
	{
		std::array<float, 3> position = {};	///< 判定の箱の中心の位置（x, y, z）
		std::array<float, 3> size = {};		///< 判定の箱の幅・高さ・奥行き
		int side = 0;						///< 板を貼る面（1 で箱の +x の面、-1 で -x の面。そこに壁がある）
	};

	/** 小物 1 つ（当たり判定の有無は PROP_TYPES で決まる） */
	struct Prop
	{
		std::string model;					///< 小物の種類（PROP_TYPES の name）
		std::array<float, 3> position = {};	///< 原点の位置（x, y, z）
		std::array<float, 3> scale = {};	///< 大きさの倍率
		float yaw = 0.0f;					///< Y 軸の回転（度）
	};

	/** 区間（①起動〜⑥突破）1 つ。区間ごとに分けるのは、JSON を読みやすくするため */
	struct Section
	{
		std::string name;							///< 区間の名前（エラーの表示に使う）
		std::vector<Block> blocks;					///< 箱の一覧
		std::vector<Block> panels;					///< 壁走りの板の一覧（当たり判定あり。箱と見た目を変える）
		std::vector<std::array<float, 3>> anchors;	///< アンカーの位置の一覧
		std::vector<Block> towers;					///< 遠景のビルの一覧（当たり判定なし）
		std::vector<Block> hazards;					///< 穴の底の一覧（当たり判定なし）
		std::vector<Prop> props;					///< 小物の一覧
		std::vector<Block> dashPads;				///< ダッシュ板の一覧（入った瞬間に上乗せが増える範囲）
		std::vector<WallPad> wallPads;				///< 壁に貼るダッシュ板の一覧
		std::vector<Block> fences;					///< 電気柵の一覧（入った瞬間に基礎速度が減る範囲）
		std::vector<Block> lasers;					///< レーザーの壁の一覧（点いている間に入ると基礎速度が減る範囲）
		std::array<float, 3> checkpoint = {};			///< 落ちたときに戻る足元の位置
	};

	std::array<float, 3> playerStart = {};	///< プレイヤーの足元の開始位置（Game::Start で 1 回だけ使う）
	Block giantFirewall;					///< 巨大ファイアウォールの位置と大きさ（壊せる壁。箱の一覧とは別に持つ）
	std::vector<Section> sections;			///< 区間の一覧
};

/** デバッグ画面の値（debug.json） */
struct DebugParam
{
	/** ワープ先 */
	struct WarpPoint
	{
		std::string name;					///< ボタンに出す名前
		std::array<float, 3> position = {};	///< 足元の位置（x, y, z）
	};

	std::vector<WarpPoint> warpPoints;		///< ワープ先の一覧（チェックポイントができたら置き換える）
};

/** リザルトのランクの値（result.json）。タイムの点と平均速度 Lv の点を混ぜて、境目と比べる */
struct ResultParam
{
	/** リザルトの画面の動きと配置（位置は画面の真ん中から） */
	struct Screen
	{
		float fadeTime = 0.0f;		///< 黒くする・戻す秒数
		float rowInterval = 0.0f;		///< 行を 1 つずつ出す間隔（秒）
		float firstRowTime = 0.0f;		///< 最初の行を出す秒数
		float countTime = 0.0f;		///< 1 行の値を 0 から数え上げる秒数
		float countTickInterval = 0.0f;		///< 数え上げている間に「カチ」と鳴らす間隔（秒）
		float graphTime = 0.0f;		///< 速度グラフを描き始める秒数（3 行目を数え終わる頃）
		float graphDrawTime = 0.0f;		///< 速度グラフを左から右まで描く秒数
		float rankTime = 0.0f;		///< ランクを押す秒数（グラフを描き終わった少し後）
		float stampTime = 0.0f;		///< ランクが大きいところから縮んで押されるまでの秒数
		float stampScale = 0.0f;		///< 押す前の大きさ
		float flashTime = 0.0f;		///< 押した後に枠が白く光る秒数
		float inputTime = 0.0f;		///< この秒数からタイトルへ戻るボタンを受け付ける（ランクを見る前に抜けないように）
		float headerHeight = 0.0f;		///< 「RESULT」の文字の高さ
		float subHeight = 0.0f;		///< 見出しの下の文字（「FIREWALL BREACHED」か、失敗の文字）の高さ
		float leftX = 0.0f;		///< 左の列の左端
		float valueRightX = 0.0f;		///< 値の右端
		float headerY = 0.0f;		///< 「RESULT」の位置
		float subY = 0.0f;		///< 見出しの下の文字の位置
		float labelHeight = 0.0f;		///< 見出しの文字の高さ
		float valueHeight = 0.0f;		///< 値の文字の高さ
		float rowTopY = 0.0f;		///< いちばん上の行の位置
		float rowSpacing = 0.0f;		///< 行の間隔（下に速度グラフを入れるので詰めた）
		float graphLabelY = 0.0f;		///< 「SPEED LV」の位置
		float graphLeftX = 0.0f;		///< 速度グラフの板の左端（左に「LV1」〜「LV5」の目盛りを入れる分、左の列より右）
		float graphY = 0.0f;		///< 速度グラフの板の中心の高さ
		float graphHeight = 0.0f;		///< 速度グラフの板の高さ（下に時間の目盛りを入れる分、「PRESS [A] TITLE」とあける）。幅は左端から値の右端まで
		float rankX = 0.0f;		///< ランクの枠の中心
		float rankY = 0.0f;		///< ランクの枠の中心の高さ
		float rankBoxWidth = 0.0f;		///< ランクの枠の幅
		float rankBoxHeight = 0.0f;		///< ランクの枠の高さ
		float rankLabelHeight = 0.0f;		///< 「RANK」の文字の高さ
		float rankLabelY = 0.0f;		///< 「RANK」の、枠の中心からの高さ
		float rankLetterHeight = 0.0f;		///< ランクの文字の高さ
		float rankLetterY = 0.0f;		///< ランクの文字の、枠の中心からの高さ
		float pressHeight = 0.0f;		///< 「PRESS [A] TITLE」の文字の高さ
		float pressY = 0.0f;		///< 「PRESS [A] TITLE」の位置
		float blinkSpeed = 0.0f;		///< 点滅の速さ（ラジアン / 秒）
		float gridSpeed = 0.0f;		///< 背景の格子の流れる速さ（タイトルよりゆっくり）
		Vector4 gridColor;		///< 背景の格子のマゼンタ（タイトルと見分ける）
		Vector4 headerColor;		///< 「RESULT」のマゼンタ
		Vector4 subColor;		///< 「FIREWALL BREACHED」のシアン
		Vector4 failSubColor;		///< 失敗の文字のマゼンタ
		Vector4 labelColor;		///< 見出しのシアン（HUD と同じ）
		Vector4 valueColor;		///< 値の白
		Vector4 goldColor;		///< ランクの枠と「RANK」の金（#ffd400）
		Vector4 pressColor;		///< 「PRESS [A] TITLE」の白
		Vector4 rankSColor;		///< ランク S の文字の金
		Vector4 rankAColor;		///< ランク A の文字のシアン
		Vector4 rankBColor;		///< ランク B の文字の白
		Vector4 rankOtherColor;		///< ランク C と F（失敗）の文字の灰色
	};

	/** リザルトの速度グラフの目盛り */
	struct Graph
	{
		float axisTextHeight = 0.0f;		///< 目盛りの文字の高さ（ピクセル）
		float levelLabelGap = 0.0f;		///< 板の左端から Lv の目盛りの右端までの空き（ピクセル）
		float timeLabelGap = 0.0f;		///< 板の下端から時間の目盛りの中心までの空き（ピクセル）
		Vector4 axisTextColor;		///< 目盛りの文字の色（見出しのシアンを少し薄く）
	};

	float timeBest = 0.0f;			///< この秒数以下なら、タイムの点は満点（1）
	float timeWorst = 0.0f;			///< この秒数以上なら、タイムの点は 0
	float timeWeight = 0.0f;		///< タイムの点の重み（0〜1）。残りが平均速度 Lv の点の重み
	float rankS = 0.0f;				///< 点がこれ以上なら S
	float rankA = 0.0f;				///< 点がこれ以上なら A
	float rankB = 0.0f;				///< 点がこれ以上なら B（足りなければ C）
	Screen screen;					///< 画面の動きと配置
	Graph graph;					///< 速度グラフの目盛り
};

/** ギミックの値（gimmick.json） */
struct GimmickParam
{
	/** ダッシュ板 */
	struct DashPad
	{
		float boost = 0.0f;		///< 入ったときに増やす上乗せ（上限600は SpeedSystem が守る）
		float pushSpeed = 0.0f;		///< 入ったときに、前（+Z）へ足す速さ
	};

	/** 電気柵 */
	struct ElectricFence
	{
		float damage = 0.0f;		///< 減らす基礎速度
		float postInterval = 0.0f;		///< 柱を立てる間隔（これより広くならないように、等間隔に立てる）
	};

	/** レーザーの壁 */
	struct LaserWall
	{
		float damage = 0.0f;		///< 減らす基礎速度
		float onTime = 0.0f;		///< ついている秒数
		float offTime = 0.0f;		///< 消えている秒数
		float warningTime = 0.0f;		///< つく何秒前から知らせるか
		float warningBlink = 0.0f;		///< 知らせる点滅の 1 回分の秒数
		float warningBrightness = 0.0f;		///< 知らせる点滅の明るさ
		float postOffBrightness = 0.0f;		///< 消えている間の、柱の発光口の明るさ
		float humRange = 0.0f;		///< うなりが聞こえる距離（壁の中心から。いちばん速いときに 1 秒弱で届く）
	};

	/** 罠（電気柵・レーザー）がはじく強さ */
	struct Knockback
	{
		float backSpeed = 0.0f;		///< 罠がはじくときの、来た方へ戻す速さ
		float upSpeed = 0.0f;		///< 罠がはじくときの、上向きの速さ（少し浮かせて、はじかれたのを見せる）
	};

	/** 巨大ファイアウォール */
	struct GiantFirewall
	{
		float touchDistance = 0.0f;		///< 壁の手前の面からこの距離まで近づいたら、触れたとみなす（当たり判定で手前に止まるため）
		float triggerDistance = 0.0f;		///< 判定の線の、壁の手前の面からの距離（OVERDRIVE の速さ 2960 で約 1.2 秒、横からの構図で走る姿を見せる）
		float bounceBackSpeed = 0.0f;		///< 弾き返すときの、後ろ向きの速さ
		float bounceUpSpeed = 0.0f;		///< 弾き返すときの、上向きの速さ（空中に浮かせて、走る処理に上書きされないようにする）
		float breakEffectScale = 0.0f;		///< 突破のエフェクトの大きさ（敵の撃破は effect.json の defeatScale = 120。その 5 倍）
		float textFloorY = 0.0f;			///< 壁の文字の高さを測る、床の上面の高さ（壁は床の下まで伸びているので、壁の下の端からは測れない）
		float flashTime = 0.0f;		///< 突破したとき、画面が白から透明に戻るまでの時間（秒）
		Vector4 breakFlashColor;		///< 突破したときの光（白）
		Vector4 rejectFlashColor;		///< 弾き返されたときの光（マゼンタ）
	};

	/** 巨大ファイアウォールの突破の演出 */
	struct Breach
	{
		float goalToResultTime = 0.0f;		///< 突き破ってから、リザルトへ移り始めるまでの秒数（飛び抜けて画面から消え、GOAL を見せる）
		float failToResultTime = 0.0f;		///< 弾き返されてから、リザルトへ移り始めるまでの秒数
		float textHeight = 0.0f;		///< 「GOAL」「ACCESS DENIED」の文字の高さ（ピクセル）
		float textY = 0.0f;		///< 画面の真ん中からの高さ
		Vector4 goalColor;		///< 「GOAL」のシアン
		Vector4 failColor;		///< 「ACCESS DENIED」のマゼンタ
	};

	DashPad dashPad;			///< ダッシュ板
	ElectricFence electricFence;			///< 電気柵
	LaserWall laserWall;			///< レーザーの壁
	Knockback knockback;			///< 罠（電気柵・レーザー）がはじく強さ
	GiantFirewall giantFirewall;			///< 巨大ファイアウォール
	Breach breach;			///< 巨大ファイアウォールの突破の演出
};

/** ゲームの流れの値（game.json） */
struct GameFlowParam
{
	float fadeTime = 0.0f;		///< ゲームへ入るとき・抜けるときに、黒くする・戻す秒数
	float fallHeight = 0.0f;		///< これより下に落ちたら戻す高さ
	float signalLostTime = 0.0f;		///< 落ちてから戻すまでの秒数（SIGNAL LOST を見せる時間）
};

/** HUD の値（hud.json）。位置と大きさのピクセルは、画面を 1920×1080 としたときの値 */
struct HudParam
{
	/** タイム・チェックポイント・照準・SIGNAL LOST */
	struct Hud
	{
		float screenMargin = 0.0f;		///< 画面の端からの空き（ピクセル）
		float labelHeight = 0.0f;		///< 「TIME」「CHECKPOINT」の文字の高さ（ピクセル）
		float valueHeight = 0.0f;		///< タイムとチェックポイントの数字の高さ（ピクセル）
		float valueOffsetY = 0.0f;		///< 数字の真ん中の、見出しの真ん中からの下がり（ピクセル）
		float crosshairSize = 0.0f;		///< 照準の大きさ（ピクセル）
		float bracketSize = 0.0f;		///< アンカーを囲む角カッコの大きさ（ピクセル）
		float grappleTextOffsetX = 0.0f;		///< 「[RB] GRAPPLE」の、角カッコの中心から右へのずれ（ピクセル）
		float grappleTabWidth = 0.0f;		///< 「[RB] GRAPPLE」の下に敷く紺の帯の幅（ピクセル。明るい壁の前でも読めるように）
		float grappleTabHeight = 0.0f;		///< 「[RB] GRAPPLE」の下に敷く帯の高さ（ピクセル）
		float grappleTabPadding = 0.0f;		///< 帯の左端から文字までの空き（帯の左の印と斜めの切り口の分）
		float grappleTextHeight = 0.0f;		///< 「[RB] GRAPPLE」の文字の高さ（ピクセル）
		float signalLostHeight = 0.0f;		///< 「SIGNAL LOST」の文字の高さ（ピクセル）
		float signalLostJitter = 0.0f;		///< 出た瞬間に「SIGNAL LOST」を左右にずらす幅（ピクセル）
		float signalLostShakeSteps = 0.0f;		///< 「SIGNAL LOST」を震わせる回数（出ている間の合計）
		float signalLostGhost = 0.0f;		///< 後ろに重ねる暗い赤の文字のずれ（ピクセル）
		float historyInterval = 0.0f;		///< 速度 Lv を記録する間隔（秒）。5 分で 1200 個
		Vector4 labelColor;		///< 見出しのシアン（#00e5ff）
		Vector4 valueColor;		///< 数字の白
		Vector4 crosshairColor;		///< 照準の色
		Vector4 grappleColor;		///< 角カッコと「[RB] GRAPPLE」のシアン
		Vector4 signalLostColor;		///< 「SIGNAL LOST」の赤
		Vector4 signalLostGhostColor;		///< 後ろに重ねる暗い赤
	};

	/** スピードメーター */
	struct SpeedMeter
	{
		float pulseTime = 0.0f;		///< 光った縁が消えるまでの秒数（縁から根元へ走る光の波もこの時間で走る）
		float pulseNeedleKick = 0.0f;		///< 光った瞬間に針を跳ねさせる量（針の割合に足す）
		float levelDownDim = 0.0f;		///< Lv ダウンで光った瞬間に、メーターを暗くする強さ
		float glitchTime = 0.0f;		///< Lv が変わってから、数字のグリッチが終わるまでの秒数
		float glitchSwapTime = 0.0f;		///< 古い数字と新しい数字を入れ替えて見せる秒数（この後は新しい数字だけ）
		float glitchStep = 0.0f;		///< 数字を入れ替える・ずらす向きを変える間隔（秒）
		float glitchJitter = 0.0f;		///< 数字を左右にずらす幅（ピクセル。だんだん小さく）
		float glitchGhost = 0.0f;		///< 後ろに重ねる色ずれの数字のずれ（ピクセル）
		float levelUpPop = 0.0f;		///< Lv アップの瞬間に数字を大きくする量（1 に足す）
		float shockTime = 0.0f;		///< Lv アップの衝撃波が広がりきるまでの秒数
		float flameOverdriveRate = 0.0f;		///< 炎が OVERDRIVE の色へ近づく速さ（1 秒あたりに差を縮める割合）
		float shockSize = 0.0f;		///< 衝撃波の板の大きさ（ピクセル。半分が広がりきったときの半径。画面の左上まで届く）
		float meterSize = 0.0f;		///< メーターの大きさ（4 分円の半径。ピクセル）
		float screenMargin = 0.0f;		///< 画面の端からの空き（ピクセル）
		float levelXRate = 0.0f;		///< Lv の数字の位置（右下の角から左へ、メーターの大きさに対する割合）
		float levelYRate = 0.0f;		///< Lv の数字の位置（右下の角から上へ）
		float levelHeight = 0.0f;		///< Lv の数字の高さ（ピクセル）
		float labelHeight = 0.0f;		///< 「Lv」「OVERDRIVE」の文字の高さ（ピクセル）
		float labelGap = 0.0f;		///< 「Lv」の文字の右端と、Lv の数字の左端の空き（ピクセル）
		float labelYRate = 0.0f;		///< 「Lv」の文字の高さの位置（右下の角から上へ。内側の丸い計器の上の端より上にする）
		float speedHeight = 0.0f;		///< 速度の数字の高さ（ピクセル。4 桁が丸の帯の内側に収まる大きさ）
		Vector4 levelColor;		///< Lv の数字の色
		Vector4 labelColor;		///< 「Lv」の文字の紫（#b44dff）
		Vector4 overdriveColor;		///< OVERDRIVE 中の文字のシアン（#00e5ff）
		Vector4 defeatPulseColor;		///< 撃破の光が届いたときのマゼンタ（#ff2bd6）。a はメーターを暗くする強さ（hudSpeedMeter.fx の shapeColor.a。以下の 2 つも同じ）
		Vector4 levelUpColor;		///< Lv アップのシアン（#00e5ff）
		Vector4 levelDownColor;		///< Lv ダウンの赤
	};

	/** チュートリアルの案内の帯 */
	struct TutorialHud
	{
		float panelWidth = 0.0f;		///< 帯の幅（ピクセル。日本語 16 文字が入る幅）
		float panelHeight = 0.0f;		///< 帯の高さ（ピクセル）
		float panelPositionY = 0.0f;		///< 帯の真ん中の高さ（画面の中央から上へ。照準とタイムの間）
		float textHeight = 0.0f;		///< 案内の文字の高さ（ピクセル。日本語 16 文字が帯に収まる大きさ）
		float textLeftPadding = 0.0f;		///< 帯の左端から文字までの空き（ピクセル。左の印と斜めの切り口の分）
		float labelHeight = 0.0f;		///< 「GUIDE 3/8」の文字の高さ（ピクセル）
		float tabWidth = 0.0f;		///< 「GUIDE 3/8」を載せるタブの幅（ピクセル）
		float tabHeight = 0.0f;		///< タブの高さ（ピクセル）
		float tabLeft = 0.0f;		///< タブの左端の、帯の左端からのずれ（ピクセル。斜めの切り口にそろえる）
		float tabGap = 0.0f;		///< タブと帯の間の空き（ピクセル）
		float labelLeftPadding = 0.0f;		///< タブの左端から「GUIDE」までの空き（ピクセル）
		float panelInTime = 0.0f;		///< 帯が左から伸びきるまでの秒数
		float charInterval = 0.0f;		///< 文字を 1 文字打ち出す間隔（秒）
		float fadeTime = 0.0f;		///< 消える前に薄くしていく秒数
		float fadeRise = 0.0f;		///< 消えるときに上へずらす距離（ピクセル）
		Vector4 textColor;		///< 案内の白
		Vector4 accentColor;		///< 帯の線と「GUIDE」のシアン（#00e5ff）
	};

	/** ポーズのメニュー（位置は画面の真ん中から） */
	struct PauseMenu
	{
		float headerHeight = 0.0f;		///< 「PAUSE」の文字の高さ
		float headerY = 0.0f;		///< 「PAUSE」の位置
		float itemHeight = 0.0f;		///< 並べるものの文字の高さ
		float itemTopY = 0.0f;		///< いちばん上のものの位置
		float itemSpacing = 0.0f;		///< 並べる間隔
		float cursorWidth = 0.0f;		///< 選んでいるものの下に敷く帯の幅
		float cursorHeight = 0.0f;		///< 選んでいるものの下に敷く帯の高さ
		float guideHeight = 0.0f;		///< 操作の案内の文字の高さ
		float guideY = 0.0f;		///< 操作の案内の位置
		Vector4 dimColor;		///< ゲームの画面を暗くする色
		Vector4 headerColor;		///< 「PAUSE」のシアン
		Vector4 selectedColor;		///< 選んでいるものの白
		Vector4 unselectedColor;		///< 選んでいないものの灰色
		Vector4 cursorColor;		///< 帯の上下の線のシアン
		Vector4 guideColor;		///< 操作の案内の灰色
	};

	/** 当てた・倒したときの照準のマーク */
	struct HitMarker
	{
		float hitTime = 0.0f;		///< 当たったときのマークが消えるまでの秒数
		float defeatTime = 0.0f;		///< 倒したときのマークが消えるまでの秒数（長めに残して「倒した」を伝える）
		float hitSize = 0.0f;		///< 当たったときのマークの大きさ（ピクセル）
		float defeatSize = 0.0f;		///< 倒したときのマークの大きさ（ピクセル）
		Vector4 hitColor;		///< 当たったときの白
		Vector4 defeatColor;		///< 倒したときの赤（敵の輪郭線と同じ系統）
	};

	/** 撃破の画面の光 */
	struct DefeatFlash
	{
		float flashTime = 0.0f;		///< 光が消えるまでの時間（秒）
		float flashAlpha = 0.0f;		///< 光り始めの濃さ
		Vector3 flashColor;		///< 光の色（少しだけ暖かい白）
	};

	/** 撃破の殻と、メーターへ飛ぶ光の粒 */
	struct DefeatBurst
	{
		float shellSize = 0.0f;		///< 殻の板の大きさ（ピクセル）
		float shellAlpha = 0.0f;		///< 殻の濃さ（倒した直後だけなので、はっきり見せる）
		float appearTime = 0.0f;		///< 殻が現れきるまでの秒数（この後すぐ割れる）
		float appearStartScale = 0.0f;		///< 現れ始めの殻の大きさ（ここからプレイヤーへ縮んでまとわりつく）
		float breakTime = 0.0f;		///< 割れた破片が飛び散って消えるまでの秒数
		float sparkSize = 0.0f;		///< 光の粒の大きさ（ピクセル）
		float sparkFlyTime = 0.0f;		///< 光の粒がメーターへ届くまでの秒数
		float sparkDelayStep = 0.0f;		///< 粒ごとに動き始めをずらす秒数
		float sparkSpread = 0.0f;		///< 曲線を外へふくらませる量（ピクセル）
		float sparkEndScale = 0.0f;		///< 届く直前の粒の大きさ（吸い込まれて小さくなる）
		float burstAngleStep = 0.0f;		///< 撃破ごとに粒の出る角度を回す量（ラジアン。毎回同じ形にならないように）
		float behindCameraY = 0.0f;		///< プレイヤーがカメラの後ろにいるとき、光を出す画面の高さ（ピクセル）
		Vector4 shellColor;		///< 殻の薄いシアン
		Vector4 sparkColorA;		///< 光の粒のシアン（#00e5ff）
		Vector4 sparkColorB;		///< 光の粒のマゼンタ（#ff2bd6）。交互に使う
	};

	/** Lv アップ・ダウンの画面の光 */
	struct LevelUpFlash
	{
		float flashTime = 0.0f;		///< 光が消えるまでの時間（秒）。巨大ファイアウォールの突破より短くする
		float flashAlpha = 0.0f;		///< 光り始めの濃さ（画面が見えなくならない程度）
		float downTime = 0.0f;		///< Lv ダウンの赤いにじみが消えるまでの時間（秒）
		Vector3 flashColor;		///< 光の色（シアン #00e5ff）
		Vector4 downColor;		///< Lv ダウンのにじみの赤
	};

	/** ロックオンの輪と四角 */
	struct LockOn
	{
		float ringSize = 0.0f;		///< 輪の直径（ピクセル）
		Vector4 fillingColor;		///< ロックしかけの色
		Vector4 lockedColor;		///< ロックした色
		Vector4 lockBoxColor;		///< ロックする範囲の四角の色（シアン #00e5ff を薄く）
		float ringThickness = 0.0f;		///< 輪の太さ（半径に対する割合）
	};

	/** 集中線と画面の端の色 */
	struct SpeedLines
	{
		float slowFrameTime = 0.0f;		///< 炎の強さが弱いときに、集中線を切り替える間隔（秒）
		float fastFrameTime = 0.0f;		///< いちばん強いときの切り替える間隔（秒。速いほど線がせわしなく流れる）
		float startScale = 0.0f;		///< 1 枚が出た瞬間の大きさ（ここから 1 へ縮めて、線が真ん中へ流れて見せる）
		float lineAlpha = 0.0f;		///< いちばん強いときの集中線の濃さ
		float secondLayerStart = 0.0f;		///< 2 枚目の集中線を重ね始める強さ
		float vignetteAlpha = 0.0f;		///< いちばん強いときの端の色の濃さ
		float overdriveFollowRate = 0.0f;		///< OVERDRIVE の色へ近づく速さ（1 秒あたりに差を縮める割合）
		Vector3 lineColor;		///< ふだんの集中線の色（白っぽいピンク）
		Vector3 odLineColor;		///< OVERDRIVE 中の集中線の色（白っぽいシアン）
		Vector3 vignetteColor;		///< ふだんの端の色（マゼンタ。暗い色だと紫のステージに溶けて見えない）
		Vector3 odVignetteColor;		///< OVERDRIVE 中の端の色（シアン）
	};

	Hud hud;			///< タイム・チェックポイント・照準・SIGNAL LOST
	SpeedMeter speedMeter;			///< スピードメーター
	TutorialHud tutorialHud;			///< チュートリアルの案内の帯
	PauseMenu pauseMenu;			///< ポーズのメニュー（位置は画面の真ん中から）
	HitMarker hitMarker;			///< 当てた・倒したときの照準のマーク
	DefeatFlash defeatFlash;			///< 撃破の画面の光
	DefeatBurst defeatBurst;			///< 撃破の殻と、メーターへ飛ぶ光の粒
	LevelUpFlash levelUpFlash;			///< Lv アップ・ダウンの画面の光
	LockOn lockOn;			///< ロックオンの輪と四角
	SpeedLines speedLines;			///< 集中線と画面の端の色
};

/** HudText の文字のにじみの値（text.json）。タイトルでも使うので、sound.json と同じくメインのスレッドで先に読む（LoadTitle） */
struct TextParam
{
	float glowStrength = 0.0f;		///< にじみの強さ
	float glowAlpha = 0.0f;		///< にじみの色の濃さ（文字の色に掛ける）
};

/**
 * 設定画面の見た目の値（settings_menu.json）。タイトルでも使うので、title.json と同じくメインのスレッドで先に読む（LoadForTitle）
 * 位置と大きさは 1920×1080 の画面（中央が 0,0）で決め、タイトルの端末の画面に出すときは、まとめて縮める
 */
struct SettingsMenuParam
{
	float headerHeight = 0.0f;		///< 「SETTINGS」の文字の高さ
	float headerY = 0.0f;			///< 「SETTINGS」の位置
	float labelHeight = 0.0f;		///< 項目の名前の文字の高さ
	float labelX = 0.0f;			///< 項目の名前の左端
	float valueHeight = 0.0f;		///< 値の文字の高さ
	float valueX = 0.0f;			///< 値の真ん中
	float itemTopY = 0.0f;			///< いちばん上の項目の位置
	float itemSpacing = 0.0f;		///< 項目の間隔
	float cursorX = 0.0f;			///< 選んでいる項目の下に敷く帯の真ん中
	float cursorWidth = 0.0f;		///< 帯の幅
	float cursorHeight = 0.0f;		///< 帯の高さ
	float guideHeight = 0.0f;		///< 操作の案内の文字の高さ
	float guideY = 0.0f;			///< 操作の案内の位置
	Vector4 dimColor;				///< 後ろの画面を暗くする色（ポーズから開いたときだけ）
	Vector4 headerColor;			///< 「SETTINGS」のシアン
	Vector4 selectedColor;			///< 選んでいる項目の白
	Vector4 unselectedColor;		///< 選んでいない項目の灰色
	Vector4 valueColor;				///< 値のシアン
	Vector4 cursorColor;			///< 帯の上下の線のシアン
	Vector4 guideColor;				///< 操作の案内の灰色
};

/** タイトルの値（title.json）。タイトルは裏で Load が動いている間に出るので、sound.json と同じくメインのスレッドで先に読む（LoadTitle） */
struct TitleParam
{
	/** ロゴの画面からメニューへのスワイプ・メニュー・設定へ寄る値（title.json の menu。マクロに書ける数の上限 64 を超えないように分けた） */
	struct Menu
	{
		float swipeTime = 0.0f;		///< 上へスワイプ（ロゴの画面 → メニューの画面）の秒数。親指のアニメーション title_swipe.tka で、画面から離すくらいまで
		float swipeSwitchRate = 0.0f;		///< スワイプの進み（0〜1）のどこで、画面の中身を入れ替えるか（親指が画面の真ん中あたりを滑る所）
		float swipeBackTime = 0.0f;		///< 下へスワイプ（メニュー → ロゴの画面）の秒数（title_swipe_back.tka。先に親指を上へ運ぶので長い）
		float swipeBackSwitchRate = 0.0f;		///< 下へのスワイプの、中身を入れ替える進み
		float swipeTouchHeight = 0.0f;		///< 親指の先の骨が、画面の表からこれより低ければ「当たっている」とみなす（cm。光の跡を出す）
		float swipeTrailSize = 0.0f;		///< 光の跡の点の板の大きさ（ピクセル）
		float swipeTrailInterval = 0.0f;		///< 光の跡の点を置く間隔（秒）
		float swipeTrailLifeTime = 0.0f;		///< 光の跡の点が消えるまでの秒数
		float swipeSlide = 0.0f;		///< 入れ替わるときに、画面の中身を縦にずらす量（ピクセル。大きいと端末の外にはみ出す）
		float menuItemHeight = 0.0f;		///< メニュー（ゲームスタート・設定）の文字の高さ
		float menuItemTopY = 0.0f;		///< メニューのいちばん上の項目の位置（端末の画面の中心から）
		float menuItemSpacing = 0.0f;		///< メニューの項目の間隔
		float menuCursorWidth = 0.0f;		///< 選んでいる項目の下に敷く帯の幅
		float menuCursorHeight = 0.0f;		///< 選んでいる項目の下に敷く帯の高さ
		float menuGuideHeight = 0.0f;		///< 「[A] 決定　[B] 戻る」の文字の高さ
		float menuGuideY = 0.0f;		///< 「[A] 決定　[B] 戻る」の位置
		float settingsZoomTime = 0.0f;		///< 設定を開くとき、端末へ寄りきるまでの秒数（閉じるときも同じ）
		float settingsPanelHeight = 0.0f;		///< 設定を開いたときの、端末の画面が映る高さ（ピクセル）。この高さになる所までカメラを寄せる
		float settingsShowRate = 0.0f;		///< 寄る進み（0〜1）のどこから設定の文字を出し始めるか。0 以上 1 未満（寄っている途中の小さい文字を見せないため）
		Vector4 menuSelectedColor;		///< メニューの選んでいる項目の白
		Vector4 menuUnselectedColor;		///< メニューの選んでいない項目の灰色
		Vector4 menuCursorColor;		///< メニューの帯の上下の線のシアン
		Vector4 menuGuideColor;		///< メニューの操作の案内の灰色
	};

	/** 起動して最初の 1 回だけ流すオープニング（title.json の opening）。動画は Assets/movie/opening.mp4（真っ白で終わる） */
	struct Opening
	{
		float pullTime = 0.0f;		///< 動画の後、端末の画面に寄りきった所から元の位置まで引く秒数（最初一気に、最後ゆっくり。Zoom の逆）
		float skipPullTime = 0.0f;	///< ボタンで飛ばしたときの、引く秒数（短くする）
		float flashFadeTime = 0.0f;	///< 引き始めに、真っ白な端末の画面がいつもの中身に戻るまでの秒数（動画の最後の白とつなぐ）
	};

	float fadeInTime = 0.0f;		///< 出るときに黒から戻す秒数
	float tapTime = 0.0f;		///< 親指で押す秒数
	float zoomTime = 0.0f;		///< ズームしていく秒数
	float zoomEndDistance = 0.0f;	///< 寄りきったときの、端末の画面までの残り距離（cm）。動く前は約 38.7。約 20 以下で画面が視界を埋める
	float zoomEndViewAngle = 0.0f;	///< 寄りきったときのカメラの縦の視野角（度）。cameraViewAngle と同じにすると広げない。残り距離 10 なら約 65 を超えると端末の縁が見える
	float zoomWidenStartRate = 0.0f;	///< Zoom の進み（0〜1。時間の割合）のどこから視野角を広げ始めるか。0 以上 1 未満（1 だと 0 で割る）
	float flashTime = 0.0f;		///< 画面が白く光る秒数
	float diveTime = 0.0f;		///< 通路を落ちる秒数
	float leaveTime = 0.0f;		///< 黒くする秒数
	float codeHeight = 0.0f;		///< コードの文字の高さ（ピクセル）
	float codeLeft = 0.0f;		///< コードの左端（端末の画面の中心からのずれ。以下の位置も同じ）
	float codeTopY = 0.0f;		///< 上のコードのいちばん上の行の高さ
	float codeBottomY = 0.0f;		///< 下のコードのいちばん上の行の高さ
	float codeSpacing = 0.0f;		///< コードの行の間隔
	float codeLineDelay = 0.0f;		///< 行を 1 つずつ打ち始める間隔（秒）
	float codeTypeSpeed = 0.0f;		///< 1 秒に打つ文字の数
	float codeRefreshTime = 0.0f;		///< 変わる数字（16 進の行）を作り直す間隔（秒）
	float logoWidth = 0.0f;		///< ロゴの画像の幅（画像は 2064 x 512）
	float logoHeight = 0.0f;		///< ロゴの画像の高さ
	float logoY = 0.0f;		///< ロゴの高さ
	float logoGlitchScale = 0.0f;		///< グリッチ版の表示の大きさ（グリッチ版は文字が大きく描かれているので、本番の版と文字の大きさをそろえる）
	int logoShake = 0;		///< 乱れている間に、ロゴを左右に震わせる幅（ピクセル）
	float glitchInterval = 0.0f;		///< ロゴが乱れる間隔（秒）
	float glitchTime = 0.0f;		///< ロゴが乱れている秒数
	float glitchWidth = 0.0f;		///< ロゴに重ねる帯の板の幅
	float glitchHeight = 0.0f;		///< ロゴに重ねる帯の板の高さ
	float pressHeight = 0.0f;		///< 「> PRESS ANY BUTTON_」の文字の高さ
	float pressY = 0.0f;		///< 「> PRESS ANY BUTTON_」の高さ
	float cursorBlinkTime = 0.0f;		///< 「_」が点滅する間隔（秒）
	float floatDigitHeight = 0.0f;		///< 浮かぶ数字の高さ
	float diveDigitHeight = 0.0f;		///< ダイブ中の数字の高さ
	float diveHeroSize = 0.0f;		///< ダイブ中に落ちていく主人公の絵の大きさ（ピクセル。画像は 512 x 512 で、体は 9 割くらい）
	float diveHeroStartScale = 0.0f;		///< 落ち始めの大きさ（だんだん近づいて大きくなる）
	float diveHeroEndScale = 0.0f;		///< 落ち終わりの大きさ
	float diveHeroSwaySpeed = 0.0f;		///< ゆらゆら回る速さ（ラジアン / 秒）
	float diveHeroSwayAngle = 0.0f;		///< ゆらゆら回る角度（ラジアン）
	float cameraViewAngle = 0.0f;		///< カメラの縦の視野角（度）。端末の画面が、画面の高さの 6 割くらいに映る
	float cameraNear = 0.0f;		///< カメラの手前の切り口（端末は目の前 40 なので、ゲームより近くまで描く）
	float cameraFar = 0.0f;		///< カメラの奥の切り口（背景の板は 500 先）
	float exposureScale = 0.0f;		///< 自動露出の目標の明るさに掛ける値（ステージと同じ。暗い場面を白っぽく持ち上げないように）
	float lightBrightness = 0.0f;		///< 腕に当てるライトの明るさ
	float touchSize = 0.0f;		///< 親指のまわりの輪の板の大きさ（ピクセル）
	Vector4 codeColor;		///< コードの緑
	Vector4 alertColor;		///< 「BUFFER OVERFLOW DETECTED」のマゼンタ
	Vector4 pressColor;		///< 「> PRESS ANY BUTTON_」のシアン
	Menu menu;		///< スワイプ・メニュー・設定へ寄る値
	Opening opening;	///< オープニング（動画と、その後に端末から引く）の値
};

/** ステージの光の値（stage_light.json） */
struct StageLightParam
{
	float exposureScale = 0.0f;		///< 自動露出の目標の明るさに掛ける値
	float lightBrightness = 0.0f;		///< キャラに当たるライトの明るさ
	Vector3 lightDirection;			///< ライトの向き（長さは 1 でなくてよい。読んだ後に正規化する）
};

/** すべての調整値 */
struct GameParam
{
	CharacterParam player;			///< プレイヤー（chara/player.json）
	CharacterParam enemyAegis;		///< 盾持ち AEGIS（chara/enemy_aegis.json）
	CharacterParam enemyFirewall;	///< 固定砲台 FIREWALL（chara/enemy_firewall.json）
	CharacterParam enemyCrawler;	///< 飛行型 CRAWLER（chara/enemy_crawler.json）
	SpawnParam spawn;
	StageParam stage;
	EffectParam effect;
	SoundParam sound;
	CameraParam camera;
	GravityParam gravity;
	AnchorParam anchor;
	GrappleWireParam grappleWire;
	GunParam gun;
	EnemyBulletParam enemyBullet;
	WarningLineParam warningLine;
	TutorialParam tutorial;
	SpeedParam speed;
	DebugParam debug;
	ResultParam result;
	GimmickParam gimmick;
	GameFlowParam game;
	HudParam hud;
	StageLightParam stageLight;
	TextParam text;					///< タイトルでも使う（LoadForTitle で読む）
	TitleParam title;				///< LoadForTitle で読む
	SettingsMenuParam settingsMenu;	///< LoadForTitle で読む（タイトルとポーズの両方の設定画面で使う）
};

namespace nsGameParam
{
	/** タイトルで使う JSON（sound・title・text）以外を読む。ファイルやキーが足りなければ、どこが足りないかを表示してゲームを止める（裏のスレッドから呼ばれる） */
	void Load();
	/** タイトルで使う JSON（sound・title・text・settings_menu）だけを読む。タイトルを出す前に、メインのスレッドで呼ぶ。足りなければ Load と同じく止める */
	void LoadForTitle();
	/** 読み直す（開発中の調整用）。失敗したら表示して、前の値のまま続ける */
	void Reload();
	/** 読んだ値を返す。読み直しても同じ場所の中身が書き換わるので、参照を持っておいてよい */
	const GameParam& Get();
	/** 読み直しに成功した回数を返す。値を読み直したことを知りたいクラス（Stage）が見る */
	int GetReloadCount();
	/** spawn.json の chara の名前から敵の設定を返す。読み直しても同じ場所を返す。知らない名前なら nullptr */
	const CharacterParam* FindEnemy(const std::string& name);
}
