/*!
 * @brief	スピードメーターの外の縁から立ちのぼる炎。メーターより先に描いて、メーターの後ろに敷く
 * 板の右下の角がメーターの針の根元。縁から外へ向かって、なめらかなノイズで揺らぐ炎を描く
 * value: 炎の強さ（0〜1。高さと濃さが変わる）、value2: OVERDRIVE の色にする割合（0〜1）
 */

static const float PLATE_RATE = 1.5f;			// 板の大きさ（メーターの大きさに対する割合。SpeedMeter.h の FLAME_PLATE_RATE と同じ）
static const float RIM_RADIUS = 0.96f;			// 炎の根元の半径（hudSpeedMeter.fx の OUTER_RADIUS と同じ）
static const float MAX_HEIGHT = 0.26f;			// 炎がいちばん強いときの高さ（メーターの大きさに対する割合）
static const float NOISE_SCALE = 7.0f;			// 揺らぎの細かさ（縁の長さあたり）
static const float RISE_SPEED = 1.6f;			// 炎が外へ流れる速さ
static const float TURBULENCE = 0.55f;			// 揺らぎで炎の先をちぎる強さ
static const float ROOT_SOFT = 0.03f;			// 根元を縁の内側へにじませる幅
static const float BRIGHTNESS = 1.2f;			// 明るさ
static const float MAX_ALPHA = 0.75f;			// いちばん強いときの濃さ（メーターや後ろの景色が透けるように）
static const float HALF_PI = 1.5707963f;
static const float3 CORE_COLOR = float3(1.0f, 0.95f, 0.9f);		// 根元の白
static const float3 FLAME_COLOR = float3(1.0f, 0.17f, 0.84f);	// ふだんの炎のマゼンタ（#ff2bd6）
static const float3 TIP_COLOR = float3(0.45f, 0.1f, 1.0f);		// ふだんの炎の先の紫
static const float3 OD_FLAME_COLOR = float3(0.0f, 0.9f, 1.0f);	// OVERDRIVE の炎のシアン（#00e5ff）
static const float3 OD_TIP_COLOR = float3(0.1f, 0.3f, 1.0f);	// OVERDRIVE の炎の先の青

cbuffer cb : register(b0){
	float4x4 mvp;		// モデルビュープロジェクション行列
	float4 mulColor;	// 乗算カラー（使わない）
};

// HudShape の ShapeData と同じ並び
cbuffer ShapeCb : register(b1){
	float4 shapeColor;	// 使わない
	float value;		// 炎の強さ（0〜1）
	float time;			// 経過時間（秒）
	float flag;			// 使わない
	float value2;		// OVERDRIVE の色にする割合（0〜1）
};

struct VSInput{
	float4 pos : POSITION;
	float2 uv  : TEXCOORD0;
};

struct PSInput{
	float4 pos : SV_POSITION;
	float2 uv  : TEXCOORD0;
};

PSInput VSMain(VSInput In)
{
	PSInput psIn;
	psIn.pos = mul(mvp, In.pos);
	psIn.uv = In.uv;
	return psIn;
}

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

float4 PSMain(PSInput In) : SV_Target0
{
	const float strength = saturate(value);
	if (strength <= 0.001f)
	{
		discard;
	}

	// 右下の角を 0,0 にして、左と上をプラスにする（メーターの大きさを 1 とした単位）
	const float2 q = float2(1.0f - In.uv.x, 1.0f - In.uv.y) * PLATE_RATE;
	const float r = length(q);
	const float angleRate = saturate(atan2(q.y, q.x) / HALF_PI);	// 左を 0、上を 1 とした角度の割合

	// 縁からの高さ（0 が根元、1 が今の強さでの炎の先）
	const float height = MAX_HEIGHT * (0.35f + 0.65f * strength);
	const float h = (r - RIM_RADIUS) / height;
	if (h < -ROOT_SOFT / height || h > 1.6f)
	{
		discard;
	}

	// 縁に沿った位置と高さでノイズを引き、時間で外へ流す。先ほどちぎれやすくする
	const float along = angleRate * RIM_RADIUS * HALF_PI;
	const float n = Fbm(float2(along * NOISE_SCALE, h * 2.0f - time * RISE_SPEED));
	const float shape = (1.0f - h) - (n - 0.5f) * 2.0f * TURBULENCE * saturate(h + 0.3f);
	const float flame = smoothstep(0.0f, 0.35f, shape);
	// 根元は縁の内側へやわらかく消す
	const float root = saturate((r - (RIM_RADIUS - ROOT_SOFT)) / ROOT_SOFT);
	// 4 分円の両端（画面の端）では弱める
	const float ends = smoothstep(0.0f, 0.08f, angleRate) * smoothstep(1.0f, 0.92f, angleRate);
	const float intensity = flame * root * ends;
	if (intensity <= 0.001f)
	{
		discard;
	}

	// 根元は白、先へ行くほど炎の色から先の色へ
	const float3 flameColor = lerp(FLAME_COLOR, OD_FLAME_COLOR, saturate(value2));
	const float3 tipColor = lerp(TIP_COLOR, OD_TIP_COLOR, saturate(value2));
	float3 color = lerp(flameColor, tipColor, saturate(h));
	color = lerp(color, CORE_COLOR, saturate(shape - 0.75f) * 3.0f);
	// 先ほど薄くして、煙のかたまりに見えないようにする
	const float tipFade = 1.0f - saturate(h) * 0.8f;
	return float4(color * BRIGHTNESS, saturate(intensity * tipFade * MAX_ALPHA * (0.4f + 0.6f * strength)));
}
