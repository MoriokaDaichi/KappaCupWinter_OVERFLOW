#pragma once

class BattleCharacter;

/**
 * ステージの最後の巨大ファイアウォール。Game が持つ
 * 手前の判定の線（壁の手前 TRIGGER_DISTANCE）を越えた瞬間に、OVERDRIVE かどうかを決める（ここで突破の演出が始まる。FirewallBreach が見る）
 * 線で OVERDRIVE だったら、触れたときに壊れる（体当たりで止まらないように、線を越えた時点で当たり判定を外す）。そうでなければ弾き返す
 */
class GiantFirewall
{
public:
	/** 見張るプレイヤーを受け取り、壁を作る（Game の Start で呼ぶ） */
	void Init(BattleCharacter* player);
	/** 判定の線を越えたか・触れたかを調べて、壊すか弾き返す */
	void Update();
	/** 壊れていなければ壁を描く（Game の Render で呼ぶ） */
	void Draw(RenderContext& rc);
	/** 判定の線を越えたか（越えたらタイムを止め、突破の演出を始める） */
	bool IsReached() const { return m_isReached; }
	/** 判定の線を越えたとき OVERDRIVE だったか（壊せるか） */
	bool IsReachedInOverdrive() const { return m_isReachedInOverdrive; }
	/** 壊れたか */
	bool IsBroken() const { return m_isBroken; }
	/** 判定の線を越えた後に弾き返されたか（突破の失敗） */
	bool IsRejected() const { return m_isRejected; }
	/** 手前の面（プレイヤーが来る側）の Z を返す */
	float GetFrontZ() const;
	/** 壊れる前に戻す（最初からやり直すとき） */
	void Reset();

private:
	/** 当たり判定を物理の世界に置く */
	void InitBody();
	/** 当たり判定を物理の世界から外す（もう外していたら何もしない） */
	void ReleaseBody();
	/** 判定の線を越えたかを調べ、越えた瞬間に OVERDRIVE かどうかを覚える */
	void UpdateReach();
	/** 壊す */
	void Break();
	/** 弾き返す（しびれさせて後ろへはじく。線を越えた後なら失敗にする） */
	void Bounce();

private:
	/** シェーダーに渡す値（giantFirewall.fx の FirewallCb と同じ並び） */
	struct Constant
	{
		Vector4 center;			///< 壁の中心
		Vector4 halfSize;		///< 壁の大きさの半分
		Vector3 cameraPos;		///< カメラの位置
		float time = 0.0f;		///< 経過時間（秒）
	};
	// cbuffer は 16 バイトずつ読むので、大きさを 16 の倍数にする（足りなければ padding を足す）
	static_assert(sizeof(Constant) % 16 == 0, "cbuffer size must be a multiple of 16 (add padding)");

	static constexpr float TOUCH_DISTANCE = 100.0f;			///< 壁の手前の面からこの距離まで近づいたら、触れたとみなす（当たり判定で手前に止まるため）
	static constexpr float TRIGGER_DISTANCE = 3500.0f;		///< 判定の線の、壁の手前の面からの距離（OVERDRIVE の速さ 2960 で約 1.2 秒、横からの構図で走る姿を見せる）
	static constexpr float BOUNCE_BACK_SPEED = 1200.0f;		///< 弾き返すときの、後ろ向きの速さ
	static constexpr float BOUNCE_UP_SPEED = 600.0f;		///< 弾き返すときの、上向きの速さ（空中に浮かせて、走る処理に上書きされないようにする）
	static constexpr float MODEL_SIZE = 100.0f;				///< 見た目に使うモデル（debug_wall.tkm）の 1 辺の長さ。大きさをこれで割って倍率にする
	static constexpr float BREAK_EFFECT_SCALE = 600.0f;		///< 突破のエフェクトの大きさ（敵の撃破は effect.json の defeatScale = 120。その 5 倍）
	static constexpr float FLASH_TIME = 0.5f;				///< 突破したとき、画面が白から透明に戻るまでの時間（秒）

	BattleCharacter* m_player = nullptr;					///< 見張るプレイヤー（借りているだけ）
	BoxCollider m_collider;									///< 当たり判定の形（箱）
	RigidBody m_body;										///< 物理の世界に置く体（Release で消せる）
	ModelRender m_model;									///< 見た目（赤い六角形の格子。Assets/shader/giantFirewall.fx）
	Texture m_textTexture;									///< 壁に出す文字「FIREWALL // ACCESS DENIED」
	Constant m_constant;									///< シェーダーに渡す値
	bool m_hasBody = false;									///< 当たり判定を物理の世界に置いているか
	bool m_isReached = false;								///< 判定の線を越えたか
	bool m_isReachedInOverdrive = false;					///< 判定の線を越えたとき OVERDRIVE だったか
	bool m_isBroken = false;								///< 壊れたか
	bool m_isRejected = false;								///< 判定の線を越えた後に弾き返されたか
	SpriteRender m_flash;									///< 突破・失敗したときに画面を光らせる絵（突破は白、失敗はマゼンタ）
	Vector4 m_flashColor = Vector4::White;					///< 光の色（透明度は m_flashTimer から決める）
	float m_flashTimer = 0.0f;								///< 光が消えるまでの残り時間（秒）
};
