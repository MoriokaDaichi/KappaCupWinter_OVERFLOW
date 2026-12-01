#pragma once

class BattleCharacter;

/**
 * プレイヤーの体を包む炎のオーラ。進む向きの後ろへなびく。速度 Lv が上がるほど大きく濃くなる（Lv3 の手前から出る）。Game が持つ
 * 胸の位置に、いつもカメラを向く板を 1 枚置いて描く（speedAura.fx）。板は体より少し奥に置くので、体が手前に重なり、オーラは体のまわりからはみ出して見える
 * 色はふだんマゼンタ、OVERDRIVE 中はシアン
 */
class SpeedAura
{
public:
	/** 見るプレイヤーを受け取り、モデルとシェーダーを読む（借りているだけ） */
	void Init(const BattleCharacter* player);
	/** 板の位置と、なびく向きを決める（毎フレーム Game の Update から呼ぶ） */
	void Update();
	/** オーラを描く（毎フレーム Game の Render から呼ぶ） */
	void Draw(RenderContext& rc);
	/** オーラを消す（最初からやり直すとき）。出すかどうかは、ふだんの「出さない」に戻す */
	void Reset();
	/**
	 * 出すかどうかを決める。ふだんは出さない（遊んでいる間はプレイヤーが見づらくなるため。12/1 ユーザーの判断）
	 * ゴールの巨大ファイアウォールを突破する演出で使うために残している
	 */
	void SetEnabled(const bool isEnabled) { m_isEnabled = isEnabled; }

private:
	/** シェーダーに渡す値（speedAura.fx の SpeedAuraCb と同じ並び。16 バイトずつにそろえる） */
	struct Constant
	{
		Vector3 center;					///< 板の真ん中（ワールド座標）
		float halfSize = 0.0f;			///< 板の大きさの半分（cm）
		Vector3 moveDirection;			///< 進む向き（長さ 1。止まっているときは 0）
		float strength = 0.0f;			///< オーラの強さ（0〜1）
		float time = 0.0f;				///< 経過時間（秒。揺らぎに使う）
		float overdrive = 0.0f;			///< OVERDRIVE の色にする割合（0〜1）
		float padding[2] = {};			///< 16 バイトにそろえるための空き
	};
	// cbuffer は 16 バイトずつ読むので、大きさを 16 の倍数にする（足りなければ padding を足す）
	static_assert(sizeof(Constant) % 16 == 0, "cbuffer size must be a multiple of 16 (add padding)");

	static constexpr float HALF_SIZE = 320.0f;			///< 板の大きさの半分（cm。いちばん長くなびいたオーラが入る大きさ。speedAura.fx の形の長さと合わせる）
	static constexpr float DEPTH_OFFSET = 35.0f;		///< 板を胸からカメラの奥へずらす量（cm。体が手前に重なるように）
	static constexpr float MODEL_LENGTH = 100.0f;		///< モデルの元の長さ（Z 方向。原点は片方の端。WarningLine と同じ debug_wire）
	static constexpr float MIN_MOVE_SPEED = 1.0f;		///< これより遅いときは、止まっているとみなす（なびく向きを出さない）
	static constexpr float OVERDRIVE_FOLLOW_RATE = 6.0f;	///< OVERDRIVE の色へ近づく速さ（1 秒あたりに差を縮める割合）
	static constexpr float DIRECTION_FOLLOW_RATE = 10.0f;	///< なびく向きが今の進む向きへ近づく速さ（急に向きを変えても、なびきがパッと変わらないように）

	const BattleCharacter* m_player = nullptr;		///< 見るプレイヤー（借りているだけ）
	ModelRender m_model;							///< 板（筒のモデルを、頂点シェーダーでカメラを向く板に直して使う）
	Constant m_constant;							///< m_model が描くたびにシェーダーへ送る（Init の後は動かさない）
	Vector3 m_moveDirection = Vector3::Zero;		///< なびく向きのもとになる、なめらかにした進む向き
	float m_strength = 0.0f;						///< オーラの強さ（0〜1。速さの目標へゆっくり近づける）
	float m_overdrive = 0.0f;						///< OVERDRIVE の色にする割合（0〜1）
	float m_time = 0.0f;							///< 経過時間（秒）
	bool m_isVisible = false;						///< 今のフレームで描くか
	bool m_isEnabled = false;						///< 出すか（ふだんは出さない。SetEnabled で切り替える）
};
