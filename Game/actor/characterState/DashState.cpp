#include "stdafx.h"
#include "actor/characterState/DashState.h"

#include "actor/BattleCharacter.h"

void DashState::Enter()
{
	m_speed = max(m_owner->GetSpeedSystem().GetTargetSpeed(), m_owner->GetParam().dash.minSpeed);
}

void DashState::Update()
{
	// 向きは毎フレーム命令から決める（入った瞬間の命令は、差し替える前の Controller が作ったものなので使わない）
	Vector3 horizontal = m_owner->GetMoveDirection();
	horizontal.y = 0.0f;
	if (horizontal.LengthSq() > 0.0f)
	{
		horizontal.Normalize();
		const float angle = Math::DegToRad(m_owner->GetParam().dash.upAngle);
		m_direction = horizontal * cosf(angle) + Vector3::Up * sinf(angle);
	}

	m_owner->SetMoveSpeed(m_direction * m_speed);
	m_owner->FaceDirection(m_direction);

	// 体の上を進む向きへ向けて、寝かせる（胸を中心に回す）
	Quaternion tilt;
	tilt.SetRotation(Vector3::Up, m_direction);
	m_owner->SetModelTiltTarget(tilt, m_owner->GetParam().body.chestHeight);
}
