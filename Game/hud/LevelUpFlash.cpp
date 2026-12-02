#include "stdafx.h"
#include "hud/LevelUpFlash.h"

#include "actor/BattleCharacter.h"
#include "sound/GameSound.h"

namespace
{
	// Vector4 は constexpr にできないので、クラスの定数ではなくここに置く
	const Vector3 FLASH_COLOR(0.0f, 0.9f, 1.0f);			///< 光の色（シアン #00e5ff）
	const Vector4 DOWN_COLOR(1.0f, 0.1f, 0.15f, 1.0f);		///< Lv ダウンのにじみの赤
}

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
		m_flashTimer = FLASH_TIME;
		nsSound::Play(EnSound::LevelUp);
	}
	else if (level < m_lastLevel)
	{
		m_downTimer = DOWN_TIME;
		nsSound::Play(EnSound::LevelDown);
	}
	m_lastLevel = level;

	const float dt = g_gameTime->GetFrameDeltaTime();
	if (m_flashTimer > 0.0f)
	{
		m_flashTimer = max(m_flashTimer - dt, 0.0f);
		m_flash.SetMulColor(Vector4(FLASH_COLOR.x, FLASH_COLOR.y, FLASH_COLOR.z, m_flashTimer / FLASH_TIME * FLASH_ALPHA));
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
		m_downEdge.Update(Vector2::Zero, DOWN_COLOR, m_downTimer / DOWN_TIME);
		m_downEdge.Draw();
	}
}
