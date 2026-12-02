#include "stdafx.h"
#include "hud/SpeedLines.h"

#include "actor/BattleCharacter.h"
#include "effect/SpeedFlame.h"

namespace
{
	// Vector3 は constexpr にできないので、クラスの定数ではなくここに置く
	const Vector3 LINE_COLOR(1.0f, 0.75f, 0.95f);				///< ふだんの集中線の色（白っぽいピンク）
	const Vector3 OD_LINE_COLOR(0.6f, 1.0f, 1.0f);				///< OVERDRIVE 中の集中線の色（白っぽいシアン）
	const Vector3 VIGNETTE_COLOR(0.85f, 0.05f, 0.65f);			///< ふだんの端の色（マゼンタ。暗い色だと紫のステージに溶けて見えない）
	const Vector3 OD_VIGNETTE_COLOR(0.0f, 0.65f, 0.9f);		///< OVERDRIVE 中の端の色（シアン）
	constexpr int TEXT_BUFFER_SIZE = 64;						///< 画像のパスを作る入れ物の大きさ

	/** a から b へ rate の割合で近づけた色 */
	Vector3 LerpColor(const Vector3& a, const Vector3& b, const float rate)
	{
		return Vector3(a.x + (b.x - a.x) * rate, a.y + (b.y - a.y) * rate, a.z + (b.z - a.z) * rate);
	}
}

void SpeedLines::Init(const BattleCharacter* player)
{
	m_player = player;
	const float width = static_cast<float>(g_graphicsEngine->GetFrameBufferWidth());
	const float height = static_cast<float>(g_graphicsEngine->GetFrameBufferHeight());
	for (int i = 0; i < FRAME_COUNT; i++)
	{
		char path[TEXT_BUFFER_SIZE];
		sprintf_s(path, "Assets/sprite/hud/speed_lines_%d.DDS", i);
		m_lines[i].Init(path, width, height);
	}
	m_vignette.Init("Assets/sprite/hud/speed_vignette.DDS", width, height);
	Reset();
}

void SpeedLines::Reset()
{
	m_strength = 0.0f;
	m_overdrive = 0.0f;
	m_frameTimer = 0.0f;
	m_isVisible = false;
}

void SpeedLines::Update()
{
	m_isVisible = false;
	if (m_player == nullptr)
	{
		return;
	}

	const float dt = g_gameTime->GetFrameDeltaTime();
	const SpeedSystem& speed = m_player->GetSpeedSystem();
	m_strength = nsSpeedFlame::Follow(m_strength, speed, dt);
	const float overdriveTarget = speed.IsOverdrive() ? 1.0f : 0.0f;
	m_overdrive += (overdriveTarget - m_overdrive) * min(OVERDRIVE_FOLLOW_RATE * dt, 1.0f);
	if (m_strength < nsSpeedFlame::HIDE_STRENGTH)
	{
		return;
	}

	// 間隔ごとに次の集中線へ切り替える（同じ絵が続かないように、番号を 1〜3 進め、ときどき裏返す）
	m_frameTimer += dt;
	if (m_frameTimer >= m_frameTime)
	{
		m_frameTimer = 0.0f;
		m_frame = (m_frame + 1 + rand() % (FRAME_COUNT - 1)) % FRAME_COUNT;
		m_isFlipped = (rand() % 2 == 0);
		m_frameTime = SLOW_FRAME_TIME + (FAST_FRAME_TIME - SLOW_FRAME_TIME) * m_strength;
	}
	const float phase = min(m_frameTimer / m_frameTime, 1.0f);

	// 1 枚目はいつも、2 枚目は強いときだけ重ねる（線が増えて見える）。2 枚目は別の絵を、半分ずらした大きさで出す
	// 濃さは強さの平方根にする（弱いうちから見えるように）
	const float visibility = sqrtf(m_strength);
	UpdateLine(m_lines[m_frame], phase, m_isFlipped, visibility * LINE_ALPHA);
	const float secondRate = (m_strength - SECOND_LAYER_START) / (1.0f - SECOND_LAYER_START);
	if (secondRate > 0.0f)
	{
		const int second = (m_frame + FRAME_COUNT / 2) % FRAME_COUNT;
		const float secondPhase = phase + 0.5f - floorf(phase + 0.5f);
		UpdateLine(m_lines[second], secondPhase, !m_isFlipped, secondRate * LINE_ALPHA);
	}

	const Vector3 vignetteColor = LerpColor(VIGNETTE_COLOR, OD_VIGNETTE_COLOR, m_overdrive);
	m_vignette.SetMulColor(Vector4(vignetteColor.x, vignetteColor.y, vignetteColor.z, visibility * VIGNETTE_ALPHA));
	m_vignette.Update();
	m_isVisible = true;
}

void SpeedLines::UpdateLine(SpriteRender& sprite, const float phase, const bool isFlipped, const float alpha)
{
	// 出た瞬間は大きく、だんだん 1 へ縮める（線が真ん中へ流れ込んで見える）。最後は薄くして次の絵へつなぐ
	const float scale = START_SCALE + (1.0f - START_SCALE) * phase;
	Quaternion rotation;
	rotation.SetRotationDegZ(isFlipped ? FLIP_DEGREE : 0.0f);
	const Vector3 color = LerpColor(LINE_COLOR, OD_LINE_COLOR, m_overdrive);
	const float fade = 1.0f - phase * phase * phase;
	sprite.SetScale(Vector3(scale, scale, 1.0f));
	sprite.SetRotation(rotation);
	sprite.SetMulColor(Vector4(color.x, color.y, color.z, alpha * fade));
	sprite.Update();
}

void SpeedLines::Draw(RenderContext& rc)
{
	if (!m_isVisible)
	{
		return;
	}

	// 端の色を下に、集中線を上に重ねる（2D は描く予約をした順に重なる）
	m_vignette.Draw(rc);
	m_lines[m_frame].Draw(rc);
	const float secondRate = (m_strength - SECOND_LAYER_START) / (1.0f - SECOND_LAYER_START);
	if (secondRate > 0.0f)
	{
		m_lines[(m_frame + FRAME_COUNT / 2) % FRAME_COUNT].Draw(rc);
	}
}
