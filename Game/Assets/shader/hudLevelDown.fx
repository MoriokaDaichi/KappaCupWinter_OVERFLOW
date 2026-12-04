/*!
 * @brief	速度 Lv ダウンの、画面の端の赤いにじみ。端ほど濃く、横に走るノイズの帯で画面を乱す
 * value: にじみの残り（1 から 0）、shapeColor: にじみの色（a は濃さの倍率）
 */

static const float EDGE_START = 0.55f;		// にじみが始まる、中心からの距離（板の半分を 1 とした割合）
static const float EDGE_END = 1.35f;		// にじみがいちばん濃くなる距離（画面の角あたり）
static const float EDGE_ALPHA = 0.85f;		// いちばん濃いところの濃さ
static const float BAND_COUNT = 48.0f;		// ノイズの帯を区切る数（縦に）
static const float BAND_RATE = 30.0f;		// ノイズの帯が切り替わる速さ（1 秒あたり）
static const float BAND_CHANCE = 0.12f;		// 帯が出る割合
static const float BAND_ALPHA = 0.5f;		// 帯の濃さ
static const float BAND_INNER = 0.35f;		// 帯が出始める、中心からの横の距離（真ん中は乱さない）

cbuffer cb : register(b0){
	float4x4 mvp;		// モデルビュープロジェクション行列
	float4 mulColor;	// 乗算カラー（使わない）
};

// HudShape の ShapeData と同じ並び
cbuffer ShapeCb : register(b1){
	float4 shapeColor;	// にじみの色
	float value;		// にじみの残り（1 から 0）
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

float4 PSMain(PSInput In) : SV_Target0
{
	const float2 p = (In.uv - 0.5f) * 2.0f;

	// 端ほど濃い赤（2 乗して、端に寄せる）
	const float edgeRate = saturate((length(p) - EDGE_START) / (EDGE_END - EDGE_START));
	const float edge = edgeRate * edgeRate * EDGE_ALPHA;

	// 横に走るノイズの帯: 行ごと・時間ごとの乱数で、ときどき出す。画面の左右の端だけ
	const float row = floor(In.uv.y * BAND_COUNT);
	const float frame = floor(time * BAND_RATE);
	const float band = step(1.0f - BAND_CHANCE, Hash(float2(row, frame)));
	const float side = smoothstep(BAND_INNER, 1.0f, abs(p.x));
	const float bands = band * side * BAND_ALPHA;

	// shapeColor.a は設定画面の「画面演出の強さ」（LevelUpFlash が掛けて渡す）
	const float alpha = saturate(max(edge, bands)) * saturate(value) * shapeColor.a;
	if (alpha <= 0.001f)
	{
		discard;
	}
	return float4(shapeColor.rgb, alpha);
}
