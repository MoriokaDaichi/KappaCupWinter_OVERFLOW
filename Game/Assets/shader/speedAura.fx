/*!
 * @brief	プレイヤーの体を包む炎のオーラ（SpeedAura）。進む向きの後ろへなびく
 * モデルは筒（debug_wire）だが、頂点シェーダーでいつもカメラを向く正方形の板に直す。形はピクセルシェーダーで作る
 * 形: 体を包む縦長の楕円。進む向きの後ろ側だけ長く引き伸ばし、なめらかなノイズで縁を揺らして、後ろへ流れる炎の筋を重ねる
 * 色はふだんマゼンタ、OVERDRIVE 中はシアン。加算で描く
 */

static const float MODEL_LENGTH = 100.0f;		// モデルの元の長さ（SpeedAura.h と同じ）
static const float MIN_RADIUS = 55.0f;			// オーラがいちばん弱いときの横の半径（cm）
static const float MAX_RADIUS = 80.0f;			// オーラがいちばん強いときの横の半径（cm）
static const float BODY_TALL = 1.7f;			// 縦の半径（横の半径に対する割合。体は縦長なので）
static const float BODY_DROP = 35.0f;			// 楕円の真ん中を、胸から下げる量（cm。体の真ん中あたりへ）
static const float MIN_STRETCH = 1.2f;			// 止まっているときの、後ろ側の引き伸ばし
static const float MAX_STRETCH = 3.2f;			// 画面の横へ進んでいるときの、後ろ側の引き伸ばし（なびく長さ）
static const float UP_BIAS = 0.35f;				// なびく向きを上へ寄せる量（奥へ走っているときは上へ立ちのぼる）
static const float NOISE_SCALE = 0.018f;		// 縁の揺らぎの細かさ（1cm あたり）
static const float FLOW_SPEED = 2.2f;			// 揺らぎが後ろへ流れる速さ
static const float TURBULENCE = 0.5f;			// 揺らぎで縁をちぎる強さ
static const float STREAK_SCALE = 0.05f;		// 後ろへ流れる筋の細かさ（1cm あたり。なびく向きに直角な向き）
static const float STREAK_SPEED = 3.0f;			// 筋が後ろへ流れる速さ
static const float INNER_ALPHA = 0.3f;			// 真ん中（体の所）の濃さ。縁より薄くして、体が見えるように
static const float BRIGHTNESS = 1.1f;			// 明るさ
static const float3 CORE_COLOR = float3(1.0f, 0.8f, 0.95f);		// 芯の白っぽいピンク
static const float3 FLAME_COLOR = float3(1.0f, 0.17f, 0.84f);	// ふだんの炎のマゼンタ（#ff2bd6）
static const float3 TAIL_COLOR = float3(0.45f, 0.1f, 1.0f);		// ふだんの先の紫
static const float3 OD_CORE_COLOR = float3(0.8f, 1.0f, 1.0f);	// OVERDRIVE の芯の白っぽいシアン
static const float3 OD_FLAME_COLOR = float3(0.0f, 0.9f, 1.0f);	// OVERDRIVE の炎のシアン（#00e5ff）
static const float3 OD_TAIL_COLOR = float3(0.1f, 0.3f, 1.0f);	// OVERDRIVE の先の青

cbuffer ModelCb : register(b0)
{
	float4x4 mWorld;
	float4x4 mView;
	float4x4 mProj;
};

// SpeedAura の Constant と同じ並び
cbuffer SpeedAuraCb : register(b1)
{
	float3 center;			// 板の真ん中（ワールド座標）
	float halfSize;			// 板の大きさの半分（cm）
	float3 moveDirection;	// 進む向き（長さ 1。止まっているときは 0）
	float strength;			// オーラの強さ（0〜1）
	float time;				// 経過時間（秒）
	float overdrive;		// OVERDRIVE の色にする割合（0〜1）
};

struct VSInput
{
	float4 pos : POSITION;
	float3 normal : NORMAL;
	float2 uv : TEXCOORD0;
	float3 tangent : TANGENT;
	float3 biNormal : BINORMAL;
	int4 indices : BLENDINDICES0;
	float4 weights : BLENDWEIGHT0;
};

struct PSInput
{
	float4 pos : SV_POSITION;
	float2 plate : TEXCOORD0;	// 板の中の位置（cm。真ん中が 0,0、右と上がプラス）
};

/** 0〜1 の決まった乱数（同じ入力なら同じ値） */
float Hash(const float2 p)
{
	return frac(sin(dot(p, float2(12.9898f, 78.233f))) * 43758.5453f);
}

/** なめらかなノイズ（0〜1）。格子の角の乱数を、なめらかにつなぐ */
float Noise(const float2 p)
{
	const float2 i = floor(p);
	const float2 f = frac(p);
	const float2 u = f * f * (3.0f - 2.0f * f);
	const float a = Hash(i);
	const float b = Hash(i + float2(1.0f, 0.0f));
	const float c = Hash(i + float2(0.0f, 1.0f));
	const float d = Hash(i + float2(1.0f, 1.0f));
	return lerp(lerp(a, b, u.x), lerp(c, d, u.x), u.y);
}

/** 細かさの違うノイズを 3 つ重ねる（大きな揺れに細かい揺れを足す） */
float Fbm(const float2 p)
{
	return Noise(p) * 0.55f + Noise(p * 2.1f) * 0.3f + Noise(p * 4.3f) * 0.15f;
}

/** カメラの右の向き（ビュー行列の 1 行目） */
float3 CameraRight()
{
	return normalize(mView[0].xyz);
}

/** カメラの上の向き（ビュー行列の 2 行目） */
float3 CameraUp()
{
	return normalize(mView[1].xyz);
}

PSInput VSMain(VSInput In)
{
	PSInput Out;
	// 筒の頂点の x（-1〜1）を板の横、長さの位置（0〜1）を板の縦にする
	const float2 plate = float2(clamp(In.pos.x, -1.0f, 1.0f), saturate(In.pos.z / MODEL_LENGTH) * 2.0f - 1.0f) * halfSize;
	const float3 worldPos = center + CameraRight() * plate.x + CameraUp() * plate.y;
	Out.pos = mul(mProj, mul(mView, float4(worldPos, 1.0f)));
	Out.plate = plate;
	return Out;
}

float4 PSMain(PSInput In) : SV_Target0
{
	// 進む向きを画面の上の向きに直し、なびく向き（進む向きの反対。少し上へ寄せる）を決める
	const float2 screenMove = float2(dot(moveDirection, CameraRight()), dot(moveDirection, CameraUp()));
	const float2 flow = normalize(-screenMove + float2(0.0f, UP_BIAS));
	const float2 across = float2(-flow.y, flow.x);
	// 画面の横へ進んでいるほど長くなびく（奥へ走っているときは、なびきが奥へ隠れて見えないので短く）
	const float stretch = lerp(MIN_STRETCH, MAX_STRETCH, saturate(length(screenMove))) * (0.6f + 0.4f * strength);

	// 体を包む縦長の楕円で測り、なびく側（後ろ）だけ引き伸ばす
	const float radius = lerp(MIN_RADIUS, MAX_RADIUS, strength);
	const float2 body = (In.plate + float2(0.0f, BODY_DROP)) / float2(radius, radius * BODY_TALL);
	float along = dot(body, flow);
	const float side = dot(body, across);
	along = (along > 0.0f) ? along / stretch : along;
	const float distance = length(float2(along, side));

	// cm の位置で揺らぎを引く。後ろへ流れるように、なびく向きの成分から時間を引く
	const float alongCm = dot(In.plate, flow);
	const float sideCm = dot(In.plate, across);
	const float n = Fbm(float2(sideCm * NOISE_SCALE, alongCm * NOISE_SCALE * 0.5f - time * FLOW_SPEED));
	const float shape = (1.0f - distance) + (n - 0.5f) * 2.0f * TURBULENCE * saturate(distance + 0.2f);
	float intensity = smoothstep(0.0f, 0.35f, shape);
	if (intensity <= 0.001f)
	{
		discard;
	}

	// 後ろへ流れる筋で明るさにむらを付け、真ん中（体の所）は薄くする
	const float streak = Noise(float2(sideCm * STREAK_SCALE, alongCm * 0.004f - time * STREAK_SPEED));
	intensity *= (0.55f + 0.9f * streak) * lerp(INNER_ALPHA, 1.0f, smoothstep(0.0f, 0.75f, distance));

	// 縁へ行くほど冷めた色、内側の熱いところは白っぽく
	const float3 coreColor = lerp(CORE_COLOR, OD_CORE_COLOR, overdrive);
	const float3 flameColor = lerp(FLAME_COLOR, OD_FLAME_COLOR, overdrive);
	const float3 tailColor = lerp(TAIL_COLOR, OD_TAIL_COLOR, overdrive);
	float3 color = lerp(tailColor, flameColor, saturate(shape * 2.5f));
	color = lerp(color, coreColor, saturate((shape - 0.6f) * 2.0f) * streak);
	return float4(color * intensity * strength * BRIGHTNESS, 1.0f);
}
