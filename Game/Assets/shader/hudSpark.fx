/*!
 * @brief	撃破の光の粒（割れた殻の破片がメーターへ流れる）。真ん中が白く、まわりが色でにじむ丸
 */

static const float CORE_RADIUS = 0.18f;		// 白い芯の半径（板の半分を 1 とした割合）
static const float GLOW_FALLOFF = 4.0f;		// にじみの弱まり方（大きいほど小さくまとまる）

cbuffer cb : register(b0){
	float4x4 mvp;		// モデルビュープロジェクション行列
	float4 mulColor;	// 乗算カラー（使わない）
};

// HudShape の ShapeData と同じ並び
cbuffer ShapeCb : register(b1){
	float4 shapeColor;	// にじみの色（a で全体の濃さ）
	float value;		// 使わない
	float time;			// 使わない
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

float4 PSMain(PSInput In) : SV_Target0
{
	const float d = length(In.uv - 0.5f) * 2.0f;
	if (d >= 1.0f)
	{
		discard;
	}
	const float core = 1.0f - smoothstep(CORE_RADIUS, CORE_RADIUS * 2.0f, d);
	const float glow = exp(-d * GLOW_FALLOFF) * (1.0f - d);
	const float3 color = lerp(shapeColor.rgb, float3(1.0f, 1.0f, 1.0f), core);
	return float4(color, saturate(core + glow) * shapeColor.a);
}
