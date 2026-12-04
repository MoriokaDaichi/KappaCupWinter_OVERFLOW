#include "stdafx.h"
#include "hud/LevelUpFlash.h"

#include "actor/BattleCharacter.h"
#include "sound/GameSound.h"
#include "settings/GameSettings.h"

void LevelUpFlash::Init(const BattleCharacter* player)
{
	m_player = player;
	m_flash.Init("Assets/modelData/debug/debug_white.DDS",
		static_cast<float>(g_graphicsEngine->GetFrameBufferWidth()),
		static_cast<float>(g_graphicsEngine->GetFrameBufferHeight()));
	m_downEdge.Init("Assets/shader/hudLevelDown.fx", UI_SPACE_WIDTH, UI_SPACE_HEIGHT);
	Reset();
}

void LevelUpFlash::Reset()
{
	m_flashTimer = 0.0f;
	m_downTimer = 0.0f;
	m_lastLevel = (m_player != nullptr) ? m_player->GetSpeedSystem().GetLevel() : 1;
}

void LevelUpFlash::Update()
{
	if (m_player == nullptr)
	{
		return;
	}

	const int level = m_player->GetSpeedSystem().GetLevel();
	if (level > m_lastLevel)
	{
		m_flashTimer = m_hudParam.levelUpFlash.flashTime;
		nsSound::Play(EnSound::LevelUp);
	}
	else if (level < m_lastLevel)
	{
		m_downTimer = m_hudParam.levelUpFlash.downTime;
		nsSound::Play(EnSound::LevelDown);
	}
	m_lastLevel = level;

	const float dt = g_gameTime->GetFrameDeltaTime();
	if (m_flashTimer > 0.0f)
	{
		m_flashTimer = max(m_flashTimer - dt, 0.0f);
		m_flash.SetMulColor(Vector4(m_hudParam.levelUpFlash.flashColor.x, m_hudParam.levelUpFlash.flashColor.y, m_hudParam.levelUpFlash.flashColor.z, m_flashTimer / m_hudParam.levelUpFlash.flashTime * m_hudParam.levelUpFlash.flashAlpha * nsSettings::GetEffectRate()));
		m_flash.Update();
	}
	m_downTimer = max(m_downTimer - dt, 0.0f);
}

void LevelUpFlash::Draw(RenderContext& rc)
{
	if (m_flashTimer > 0.0f)
	{
		m_flash.Draw(rc);
	}
	if (m_downTimer > 0.0f)
	{
		// value: にじみの残り（1 から 0）
		// 設定画面の「画面演出の強さ」で、にじみの濃さ（色の a）を弱める
		const Vector4& downColor = m_hudParam.levelUpFlash.downColor;
		const Vector4 color(downColor.x, downColor.y, downColor.z, downColor.w * nsSettings::GetEffectRate());
		m_downEdge.Update(Vector2::Zero, color, m_downTimer / m_hudParam.levelUpFlash.downTime);
		m_downEdge.Draw();
	}
}
