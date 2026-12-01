/*!
 * @brief	速度 Lv アップの衝撃波。メーターの針の根元（板の中心）から、輪が画面へ広がる
 * 輪は色ずれ（外へマゼンタ、内へ白を少しずつずらす）と、角度で区切ったところが欠けたりずれたりするグリッチで、デジタルに見せる
 * value: 広がり具合（0〜1）、shapeColor: 輪の色
 */

static const float RING_WIDTH_START = 0.022f;	// 広がり始めの輪の太さ（板の半分を 1 とした割合）
static const float RING_WIDTH_END = 0.006f;		// 広がりきったときの輪の太さ
static const float SECOND_DELAY = 0.18f;		// 2 つ目の輪の遅れ（広がり具合の差）
static const float SECOND_ALPHA = 0.5f;			// 2 つ目の輪の濃さ
static const float CHROMA_SHIFT = 0.010f;		// 色ずれの幅
static const float TRAIL_WIDTH = 0.06f;			// 輪の内側に残る薄い光の幅
static const float TRAIL_ALPHA = 0.25f;			// 輪の内側に残る薄い光の濃さ
static const float SEGMENT_COUNT = 48.0f;		// グリッチで区切る数（一周あたり）
static const float GLITCH_RATE = 24.0f;			// グリッチの切り替わる速さ（1 秒あたり）
static const float DROP_CHANCE = 0.25f;			// 区切りが欠ける割合
static const float SEGMENT_JITTER = 0.012f;		// 区切りごとに輪の半径をずらす幅
static const float3 FRINGE_OUTER = float3(1.0f, 0.17f, 0.84f);	// 外へずらした輪の色（マゼンタ #ff2bd6）
static const float3 FRINGE_INNER = float3(1.0f, 1.0f, 1.0f);	// 内へずらした輪の色（白）
static const float TWO_PI = 6.2831853f;

cbuffer cb : register(b0){
	float4x4 mvp;		// モデルビュープロジェクション行列
	float4 mulColor;	// 乗算カラー（使わない）
};

// HudShape の ShapeData と同じ並び
cbuffer ShapeCb : register(b1){
	float4 shapeColor;	// 輪の色
	float value;		// 広がり具合（0〜1）
	float time;			// 経過時間（秒）
	float flag;			// 使わない
	float value2;		// 使わない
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

/** 広がり具合 progress のときの輪の半径（はじめ速く、後でゆっくり。ease-out） */
float RingRadius(const float progress)
{
	const float rest = 1.0f - saturate(progress);
	return 1.0f - rest * rest * rest;
}

/** 半径 radius・太さ width の輪の濃さ（輪の内側には薄い光を残す） */
float Ring(const float r, const float radius, const float width)
{
	const float ring = 1.0f - smoothstep(0.0f, width, abs(r - radius));
	const float trail = (r < radius) ? exp(-(radius - r) / TRAIL_WIDTH) * TRAIL_ALPHA : 0.0f;
	return max(ring, trail);
}

float4 PSMain(PSInput In) : SV_Target0
{
	const float2 p = (In.uv - 0.5f) * 2.0f;
	const float progress = saturate(value);

	// グリッチ: 角度で区切り、区切りごとに時々欠けさせ、半径を少しずらす
	const float angle = atan2(p.y, p.x) / TWO_PI + 0.5f;
	const float segment = floor(angle * SEGMENT_COUNT);
	const float frame = floor(time * GLITCH_RATE);
	const float noise = Hash(float2(segment, frame));
	const float drop = step(DROP_CHANCE, noise);
	const float r = length(p) + (Hash(float2(frame, segment)) - 0.5f) * SEGMENT_JITTER;

	const float width = lerp(RING_WIDTH_START, RING_WIDTH_END, progress);
	const float radius = RingRadius(progress);
	const float secondProgress = progress - SECOND_DELAY;
	const float secondRadius = RingRadius(secondProgress);
	const float secondAlpha = (secondProgress > 0.0f) ? SECOND_ALPHA : 0.0f;

	// 色ずれ: 真ん中の輪は shapeColor、外へずらした輪はマゼンタ、内へずらした輪は白で描く
	const float core = max(Ring(r, radius, width), Ring(r, secondRadius, width) * secondAlpha);
	const float outer = max(Ring(r, radius + CHROMA_SHIFT, width), Ring(r, secondRadius + CHROMA_SHIFT, width) * secondAlpha);
	const float inner = max(Ring(r, radius - CHROMA_SHIFT, width), Ring(r, secondRadius - CHROMA_SHIFT, width) * secondAlpha);
	const float outerOnly = saturate(outer - core);
	const float innerOnly = saturate(inner - core);

	// 広がるほど薄く。欠けた区切りは薄く残す
	const float total = core + outerOnly + innerOnly;
	const float fade = (1.0f - progress) * (1.0f - progress);
	const float strength = saturate(total) * fade * lerp(0.2f, 1.0f, drop);
	if (strength <= 0.001f)
	{
		discard;
	}
	const float3 color = (shapeColor.rgb * core + FRINGE_OUTER * outerOnly + FRINGE_INNER * innerOnly) / max(total, 0.001f);
	return float4(color, strength);
}
