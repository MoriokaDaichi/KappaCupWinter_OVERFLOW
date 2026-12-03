#include "stdafx.h"
#include "hud/HitMarker.h"

#include "actor/BattleCharacter.h"

void HitMarker::Init(const BattleCharacter* player)
{
	m_player = player;
	m_hitMark.Init("Assets/shader/hudHitMarker.fx", m_hudParam.hitMarker.hitSize, m_hudParam.hitMarker.hitSize);
	m_defeatMark.Init("Assets/shader/hudHitMarker.fx", m_hudParam.hitMarker.defeatSize, m_hudParam.hitMarker.defeatSize);
	Reset();
}

void HitMarker::Reset()
{
	m_hitTimer = 0.0f;
	m_defeatTimer = 0.0f;
	m_lastHitCount = (m_player != nullptr) ? m_player->GetHitCount() : 0;
	m_lastDefeatCount = (m_player != nullptr) ? m_player->GetDefeatCount() : 0;
}

void HitMarker::Update()
{
	if (m_player == nullptr)
	{
		return;
	}

	// 1 フレームに何発当たっても 1 回出せばよいので、前のフレームと違うかだけを見る（何発増えたかは数えない）
	const int hitCount = m_player->GetHitCount();
	if (hitCount != m_lastHitCount)
	{
		m_hitTimer = m_hudParam.hitMarker.hitTime;
	}
	m_lastHitCount = hitCount;

	const int defeatCount = m_player->GetDefeatCount();
	if (defeatCount != m_lastDefeatCount)
	{
		m_defeatTimer = m_hudParam.hitMarker.defeatTime;
	}
	m_lastDefeatCount = defeatCount;

	const float dt = g_gameTime->GetFrameDeltaTime();
	m_hitTimer = max(m_hitTimer - dt, 0.0f);
	m_defeatTimer = max(m_defeatTimer - dt, 0.0f);
}

void HitMarker::Draw()
{
	// 倒したときは、当たったときのマークを重ねない（赤い大きいほうだけを見せる）
	if (m_defeatTimer > 0.0f)
	{
		m_defeatMark.Update(Vector2::Zero, m_hudParam.hitMarker.defeatColor, m_defeatTimer / m_hudParam.hitMarker.defeatTime);
		m_defeatMark.Draw();
		return;
	}
	if (m_hitTimer > 0.0f)
	{
		m_hitMark.Update(Vector2::Zero, m_hudParam.hitMarker.hitColor, m_hitTimer / m_hudParam.hitMarker.hitTime);
		m_hitMark.Draw();
	}
}
