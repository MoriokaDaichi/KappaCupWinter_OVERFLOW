/*!
 * @brief	プレイヤーのまわりの「抵抗の殻」（敵の妨害）。六角形の網でできた、回る透けた球
 * 敵を倒した直後だけ出る: 一瞬で現れ、六角形のマスごとに外へ飛び散りながら、ばらばらに消える
 * value: 現れている途中の濃さ（0〜1）、flag: 割れている間 1、value2: 破片の飛び散り具合（0〜1）
 */

static const float SPHERE_RADIUS = 0.62f;	// 球の半径（板の半分を 1 とした割合。DefeatBurst.h の SHELL_RING_RATE と同じ）
static const float HEX_COUNT = 14.0f;		// 赤道を一周する六角形の数（整数にする。継ぎ目がずれないように）
static const float EDGE_WIDTH = 0.08f;		// 六角形の線の太さ
static const float FILL_ALPHA = 0.10f;		// 六角形の中の薄い塗り
static const float FRONT_ALPHA = 0.35f;		// 手前の面の、真ん中あたりの濃さ（プレイヤーが隠れないように薄く）
static const float BACK_ALPHA = 0.30f;		// 透けて見える奥の面の濃さ
static const float RIM_POWER = 2.5f;		// 縁ほど濃くする強さ（大きいほど縁だけに寄る）
static const float RIM_LINE = 0.06f;		// 球の輪郭の光る線の太さ（球の半径に対する割合）
static const float SPIN_SPEED = 0.9f;		// 球が回る速さ（ラジアン／秒）
static const float TILT = 0.35f;			// 回る軸の傾き（ラジアン。真横から見ると模様が平らに見えるので）
static const float FLICKER_SPEED = 6.0f;	// マスのちらつきの速さ
static const float HIGHLIGHT_POWER = 24.0f;	// 左上のてかりの小ささ
static const float3 LIGHT_DIR = float3(-0.45f, 0.6f, 0.66f);	// てかりを出す光の向き（左上手前）
static const float BURST_SPREAD = 0.7f;		// 割れた破片が外へ広がる量（球の半径に対する割合）
static const float PI = 3.1415927f;
static const float TWO_PI = 6.2831853f;
static const float SQRT3 = 1.7320508f;

cbuffer cb : register(b0){
	float4x4 mvp;		// モデルビュープロジェクション行列
	float4 mulColor;	// 乗算カラー（使わない）
};

// HudShape の ShapeData と同じ並び
cbuffer ShapeCb : register(b1){
	float4 shapeColor;	// 殻の色（a で全体の濃さ）
	float value;		// 現れている途中の濃さ（0〜1）
	float time;			// 経過時間（秒）
	float flag;			// 割れている間 1
	float value2;		// 破片の飛び散り具合（0〜1）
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

/** 負の数でもくり返す余り */
float2 Repeat(const float2 x, const float2 size)
{
	return x - size * floor(x / size);
}

/**
 * 六角形の網の中で、p がどのマスにあるか
 * xy: マスの中心からの位置、zw: マスの番号（中心の位置）
 */
float4 HexCell(const float2 p)
{
	const float2 size = float2(1.0f, SQRT3);
	const float2 half_ = size * 0.5f;
	const float2 a = Repeat(p, size) - half_;
	const float2 b = Repeat(p - half_, size) - half_;
	const float2 local = (dot(a, a) < dot(b, b)) ? a : b;
	return float4(local, p - local);
}

/** マスの中心から六角形の縁までの近さ（縁で 0、中心で 0.5） */
float HexEdge(const float2 local)
{
	const float2 q = abs(local);
	return 0.5f - max(dot(q, normalize(float2(1.0f, SQRT3))), q.x);
}

/** 軸 x のまわりに回す */
float3 RotateX(const float3 v, const float angle)
{
	const float c = cos(angle);
	const float s = sin(angle);
	return float3(v.x, c * v.y - s * v.z, s * v.y + c * v.z);
}

/** 軸 y のまわりに回す */
float3 RotateY(const float3 v, const float angle)
{
	const float c = cos(angle);
	const float s = sin(angle);
	return float3(c * v.x + s * v.z, v.y, -s * v.x + c * v.z);
}

/**
 * 球の表面の点 n（長さ 1）の六角形の模様
 * x: 線と塗りの濃さ、y: マスごとの乱数（0〜1）
 * 球を回してから、経度と緯度を六角形の網の座標にする（地図のように球に貼る）
 */
float2 SpherePattern(const float3 n)
{
	const float3 m = RotateY(RotateX(n, TILT), time * SPIN_SPEED);
	const float longitude = atan2(m.x, m.z);
	const float latitude = asin(clamp(m.y, -1.0f, 1.0f));
	const float2 grid = float2(longitude, latitude) / TWO_PI * HEX_COUNT;

	const float4 cell = HexCell(grid);
	const float edge = 1.0f - smoothstep(0.0f, EDGE_WIDTH, HexEdge(cell.xy));
	// 経度の継ぎ目の両側で同じマスが同じ乱数になるように、番号を一周ぶんで折り返す
	const float id = Hash(float2(cell.z - HEX_COUNT * floor(cell.z / HEX_COUNT), cell.w));
	const float flicker = 0.6f + 0.4f * sin(id * TWO_PI + time * FLICKER_SPEED);
	return float2((edge + FILL_ALPHA) * flicker, id);
}

float4 PSMain(PSInput In) : SV_Target0
{
	// 板の中心を 0,0、球の縁を 1 にする（上をプラスにする）
	const float2 p = float2(In.uv.x - 0.5f, 0.5f - In.uv.y) * 2.0f / SPHERE_RADIUS;

	// 割れている間は、模様を内側から拾うことで、マスが外へ広がって見える
	const float burst = saturate(value2) * step(0.5f, flag);
	const float2 s = p / (1.0f + burst * BURST_SPREAD);
	const float r2 = dot(s, s);
	if (r2 >= 1.0f)
	{
		discard;
	}

	// 手前の面と、透けて見える奥の面
	const float z = sqrt(1.0f - r2);
	const float3 front = float3(s, z);
	const float3 back = float3(s, -z);
	const float2 frontPattern = SpherePattern(front);
	const float2 backPattern = SpherePattern(back);

	// 縁ほど濃く（球に見せる）、輪郭に光る線、左上にてかり
	const float rim = pow(1.0f - z, RIM_POWER);
	const float outline = 1.0f - smoothstep(0.0f, RIM_LINE, 1.0f - sqrt(r2));
	const float highlight = pow(saturate(dot(front, normalize(LIGHT_DIR))), HIGHLIGHT_POWER);
	const float frontAlpha = frontPattern.x * (FRONT_ALPHA + rim);
	const float backAlpha = backPattern.x * BACK_ALPHA;
	const float pattern = saturate(max(frontAlpha, backAlpha) + outline + highlight);

	// 現れている間は value の濃さ。割れている間は、マスごとの乱数が進み具合より小さいものから消え、だんだん薄くなる
	const float alive = step(burst, frontPattern.y);
	const float shard = step(0.5f, flag) * alive * (1.0f - burst);
	const float alpha = pattern * max(saturate(value), shard) * shapeColor.a;
	if (alpha <= 0.001f)
	{
		discard;
	}
	// 割れている破片と、てかりは白っぽく光らせる
	const float white = saturate(shard * 0.6f + highlight);
	const float3 color = lerp(shapeColor.rgb, float3(1.0f, 1.0f, 1.0f), white);
	return float4(color, alpha);
}
