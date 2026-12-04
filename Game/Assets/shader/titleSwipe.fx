/*!
 * @brief	タイトルで、親指が端末の画面をスワイプした跡の光の点（シアン）
 * 親指の先が通った所に、少しずつ点を置いて重ねると、光の筋に見える（TitleScene::UpdateThumb・DrawTouch）
 * 点 1 つは、真ん中の白に近い芯と、まわりのシアンのにじみ
 * shapeColor.a: 濃さ（古い点ほど薄い）
 */

static const float3 CORE_COLOR = float3(0.85f, 1.0f, 1.0f);	// 芯の白に近いシアン
static const float3 GLOW_COLOR = float3(0.0f, 0.9f, 1.0f);	// まわりのシアン
static const float CORE_RADIUS = 0.3f;		// 芯の大きさ（板の半分に対する割合）
static const float GLOW_ALPHA = 0.6f;		// にじみの濃さ

cbuffer cb : register(b0){
	float4x4 mvp;		// モデルビュープロジェクション行列
	float4 mulColor;	// 乗算カラー（使わない）
};

// HudShape の ShapeData と同じ並び
cbuffer ShapeCb : register(b1){
	float4 shapeColor;	// a で薄くする（rgb は使わない）
	float value;		// 使わない
	float time;			// 使わない
	float flag;			// 使わない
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

float4 PSMain(PSInput In) : SV_Target0
{
	// 板の真ん中からの距離（0 が真ん中、1 が板の端）
	const float r = length(In.uv * 2.0f - 1.0f);
	const float core = 1.0f - smoothstep(CORE_RADIUS * 0.5f, CORE_RADIUS, r);
	// にじみは端へ向かってなめらかに 0 へ（2 乗で真ん中に寄せる）
	const float glow = saturate(1.0f - r);
	const float coreAlpha = core;
	const float glowAlpha = glow * glow * GLOW_ALPHA;
	const float alpha = saturate(coreAlpha + glowAlpha) * shapeColor.a;
	if (alpha <= 0.001f)
	{
		discard;
	}
	const float3 color = lerp(GLOW_COLOR, CORE_COLOR, saturate(coreAlpha / max(alpha, 0.001f)));
	return float4(color, alpha);
}
