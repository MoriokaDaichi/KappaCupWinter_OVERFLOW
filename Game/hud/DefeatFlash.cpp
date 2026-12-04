#include "stdafx.h"
#include "hud/DefeatFlash.h"

#include "actor/BattleCharacter.h"
#include "settings/GameSettings.h"

void DefeatFlash::Init(const BattleCharacter* player)
{
	m_player = player;
	m_flash.Init("Assets/modelData/debug/debug_white.DDS",
		static_cast<float>(g_graphicsEngine->GetFrameBufferWidth()),
		static_cast<float>(g_graphicsEngine->GetFrameBufferHeight()));
	Reset();
}

void DefeatFlash::Reset()
{
	m_flashTimer = 0.0f;
	m_lastDefeatCount = (m_player != nullptr) ? m_player->GetDefeatCount() : 0;
}

void DefeatFlash::Update()
{
	if (m_player == nullptr)
	{
		return;
	}

	const int defeatCount = m_player->GetDefeatCount();
	if (defeatCount != m_lastDefeatCount)
	{
		m_flashTimer = m_hudParam.defeatFlash.flashTime;
	}
	m_lastDefeatCount = defeatCount;

	if (m_flashTimer > 0.0f)
	{
		m_flashTimer = max(m_flashTimer - g_gameTime->GetFrameDeltaTime(), 0.0f);
		m_flash.SetMulColor(Vector4(m_hudParam.defeatFlash.flashColor.x, m_hudParam.defeatFlash.flashColor.y, m_hudParam.defeatFlash.flashColor.z, m_flashTimer / m_hudParam.defeatFlash.flashTime * m_hudParam.defeatFlash.flashAlpha * nsSettings::GetEffectRate()));
		m_flash.Update();
	}
}

void DefeatFlash::Draw(RenderContext& rc)
{
	if (m_flashTimer > 0.0f)
	{
		m_flash.Draw(rc);
	}
}
