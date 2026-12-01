/*!
 * @brief	リザルトの速度グラフ（横がタイム、縦が速度 Lv）。紺の板に Lv の境目の線を引き、速度の線を左から右へ描く
 * 線の色は低いほどシアン、高いほどマゼンタ。Lv5 の上（OVERDRIVE の手前）は金の帯にする
 */

static const int MAX_SAMPLES = 64;		// 点の数の上限（ResultSpeedGraph::SAMPLE_COUNT と同じ）
static const float PAD = 0.08f;			// 板の端からグラフまでの空き（板の高さに対する割合）
static const float BORDER = 0.012f;		// 板の枠の太さ（板の高さに対する割合）
static const float LINE_WIDTH = 0.012f;	// 速度の線の太さの半分（板の高さに対する割合）
static const float LINE_GLOW = 0.035f;	// 速度の線のまわりの光の広がり
static const float GRID_WIDTH = 0.003f;	// Lv の境目の線の太さの半分
static const float DASH_COUNT = 48.0f;	// Lv の境目の点線の数
static const float LEVEL_STEPS = 5.0f;	// 縦の Lv の段の数（Lv1〜振り切り）
static const float FILL_ALPHA = 0.35f;	// 線の下の塗りの濃さ
static const float HEAD_RADIUS = 0.03f;	// 描いている先の点の大きさ
static const float HEAD_BLINK = 10.0f;	// 先の点の明滅の速さ
static const float3 BACK_COLOR = float3(0.05f, 0.06f, 0.18f);	// 板の紺
static const float BACK_ALPHA = 0.8f;
static const float3 CYAN = float3(0.0f, 0.9f, 1.0f);
static const float3 MAGENTA = float3(1.0f, 0.17f, 0.84f);
static const float3 GOLD = float3(1.0f, 0.83f, 0.0f);

cbuffer cb : register(b0){
	float4x4 mvp;		// モデルビュープロジェクション行列
	float4 mulColor;	// 乗算カラー（使わない）
};

// ResultSpeedGraph の GraphData と同じ並び
cbuffer GraphCb : register(b1){
	float4 values[MAX_SAMPLES / 4];	// 点の高さ（0 で Lv1、1 で振り切り）。4 つずつ詰めてある
	float revealRate;				// 線をどこまで描くか（0〜1）
	float time;						// 経過時間（秒）
	float sampleCount;				// 使っている点の数
	float aspect;					// 板の幅÷高さ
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

/** i 番目の点の高さ */
float GetSample(const int i)
{
	// 4 つずつ詰めてあるので、何番目の float4 の何番目かに分ける（int の割り算は遅いので uint のビット演算で）
	const uint index = (uint)i;
	return values[index >> 2][index & 3];
}

/** 横の位置 x（0〜1）での線の高さと、傾き（高さ÷横の割合）を返す */
float2 GetLine(const float x)
{
	const float last = max(sampleCount - 1.0f, 1.0f);
	const float pos = saturate(x) * last;
	const int i0 = min((int)pos, (int)last - 1);
	const int i1 = min(i0 + 1, (int)sampleCount - 1);
	const float v0 = GetSample(max(i0, 0));
	const float v1 = GetSample(max(i1, 0));
	return float2(lerp(v0, v1, saturate(pos - i0)), (v1 - v0) * last);
}

float4 PSMain(PSInput In) : SV_Target0
{
	// 長さは板の高さを 1 とした単位で測る（横に長い板でも線の太さをそろえるため）
	const float2 p = float2(In.uv.x * aspect, 1.0f - In.uv.y);
	const float plotWidth = aspect - PAD * 2.0f;
	const float plotHeight = 1.0f - PAD * 2.0f;
	// グラフの中の位置（0〜1。左下が 0,0）
	const float2 g = float2((p.x - PAD) / plotWidth, (p.y - PAD) / plotHeight);
	const bool isInPlot = all(g >= 0.0f) && all(g <= 1.0f);

	// 板と枠
	const float edge = min(min(p.x, aspect - p.x), min(p.y, 1.0f - p.y));
	float3 color = BACK_COLOR;
	color = lerp(color, CYAN * 0.6f, step(edge, BORDER));

	if (isInPlot)
	{
		// Lv5 の上（振り切りの手前）は金の帯
		const float topBand = step((LEVEL_STEPS - 1.0f) / LEVEL_STEPS, g.y);
		color = lerp(color, GOLD, topBand * 0.12f);

		// Lv の境目の点線
		const float gridY = g.y * LEVEL_STEPS;
		const float gridDistance = abs(gridY - round(gridY)) / LEVEL_STEPS * plotHeight;
		const float dash = step(0.5f, frac(g.x * DASH_COUNT));
		const float grid = (1.0f - step(GRID_WIDTH, gridDistance)) * dash;
		color = lerp(color, CYAN, grid * 0.35f);

		if (sampleCount >= 2.0f && g.x <= revealRate)
		{
			const float2 lineInfo = GetLine(g.x);
			const float lineY = lineInfo.x;
			// 傾きを板の単位に直し、線までの本当の距離に近い値を出す
			const float slope = lineInfo.y * plotHeight / plotWidth;
			const float distance = abs(g.y - lineY) * plotHeight / sqrt(1.0f + slope * slope);
			const float3 lineColor = lerp(CYAN, MAGENTA, saturate(lineY));

			// 線の下の塗り（線に近いほど濃い）
			if (g.y < lineY)
			{
				const float fill = FILL_ALPHA * saturate(g.y / max(lineY, 0.001f));
				color = lerp(color, lineColor, fill);
			}
			// 光と線
			color = lerp(color, lineColor, exp(-distance / LINE_GLOW) * 0.5f);
			color = lerp(color, lerp(lineColor, float3(1.0f, 1.0f, 1.0f), 0.3f), 1.0f - smoothstep(LINE_WIDTH, LINE_WIDTH + 0.004f, distance));
		}

		// 描いている先の点（描き終わったら消す）
		if (sampleCount >= 2.0f && revealRate < 1.0f)
		{
			const float headY = GetLine(revealRate).x;
			const float2 toHead = float2((g.x - revealRate) * plotWidth, (g.y - headY) * plotHeight);
			const float blink = 0.7f + 0.3f * sin(time * HEAD_BLINK);
			const float head = 1.0f - smoothstep(HEAD_RADIUS * 0.6f, HEAD_RADIUS, length(toHead));
			color = lerp(color, float3(1.0f, 1.0f, 1.0f), head * blink);
		}
	}

	return float4(color, BACK_ALPHA);
}
