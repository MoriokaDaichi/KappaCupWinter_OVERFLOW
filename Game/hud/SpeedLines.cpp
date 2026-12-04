#include "stdafx.h"
#include "hud/SpeedLines.h"

#include "actor/BattleCharacter.h"
#include "effect/SpeedFlame.h"
#include "settings/GameSettings.h"

namespace
{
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
	m_overdrive += (overdriveTarget - m_overdrive) * min(m_hudParam.speedLines.overdriveFollowRate * dt, 1.0f);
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
		m_frameTime = m_hudParam.speedLines.slowFrameTime + (m_hudParam.speedLines.fastFrameTime - m_hudParam.speedLines.slowFrameTime) * m_strength;
	}
	const float phase = min(m_frameTimer / m_frameTime, 1.0f);

	// 1 枚目はいつも、2 枚目は強いときだけ重ねる（線が増えて見える）。2 枚目は別の絵を、半分ずらした大きさで出す
	// 濃さは強さの平方根にする（弱いうちから見えるように）
	// 設定画面の「画面演出の強さ」も掛ける（線と画面の端の色の両方）
	const float visibility = sqrtf(m_strength) * nsSettings::GetEffectRate();
	UpdateLine(m_lines[m_frame], phase, m_isFlipped, visibility * m_hudParam.speedLines.lineAlpha);
	const float secondRate = (m_strength - m_hudParam.speedLines.secondLayerStart) / (1.0f - m_hudParam.speedLines.secondLayerStart);
	if (secondRate > 0.0f)
	{
		const int second = (m_frame + FRAME_COUNT / 2) % FRAME_COUNT;
		const float secondPhase = phase + 0.5f - floorf(phase + 0.5f);
		UpdateLine(m_lines[second], secondPhase, !m_isFlipped, secondRate * nsSettings::GetEffectRate() * m_hudParam.speedLines.lineAlpha);
	}

	const Vector3 vignetteColor = LerpColor(m_hudParam.speedLines.vignetteColor, m_hudParam.speedLines.odVignetteColor, m_overdrive);
	m_vignette.SetMulColor(Vector4(vignetteColor.x, vignetteColor.y, vignetteColor.z, visibility * m_hudParam.speedLines.vignetteAlpha));
	m_vignette.Update();
	m_isVisible = true;
}

void SpeedLines::UpdateLine(SpriteRender& sprite, const float phase, const bool isFlipped, const float alpha)
{
	// 出た瞬間は大きく、だんだん 1 へ縮める（線が真ん中へ流れ込んで見える）。最後は薄くして次の絵へつなぐ
	const float scale = m_hudParam.speedLines.startScale + (1.0f - m_hudParam.speedLines.startScale) * phase;
	Quaternion rotation;
	rotation.SetRotationDegZ(isFlipped ? FLIP_DEGREE : 0.0f);
	const Vector3 color = LerpColor(m_hudParam.speedLines.lineColor, m_hudParam.speedLines.odLineColor, m_overdrive);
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
	const float secondRate = (m_strength - m_hudParam.speedLines.secondLayerStart) / (1.0f - m_hudParam.speedLines.secondLayerStart);
	if (secondRate > 0.0f)
	{
		m_lines[(m_frame + FRAME_COUNT / 2) % FRAME_COUNT].Draw(rc);
	}
}
