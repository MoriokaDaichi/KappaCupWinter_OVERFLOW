#include "stdafx.h"
#include "effect/SpeedAura.h"

#include "actor/BattleCharacter.h"
#include "effect/SpeedFlame.h"

void SpeedAura::Init(const BattleCharacter* player)
{
	m_player = player;
	ModelInitData initData;
	initData.m_tkmFilePath = "Assets/modelData/debug/debug_wire.tkm";
	initData.m_fxFilePath = "Assets/shader/speedAura.fx";
	// 既定の Z-up だとエンジンが X 軸で -90 度回すので、長さの軸（Z）がずれる。回さない Y-up で読む（WarningLine と同じ）
	initData.m_modelUpAxis = enModelUpAxisY;
	initData.m_expandConstantBuffer = &m_constant;
	initData.m_expandConstantBufferSize = sizeof(m_constant);
	// 光なので加算で描く。深度は比べる（体の手前に出ない）が書かない（奥の物を隠さない）
	initData.m_alphaBlendMode = AlphaBlendMode_Add;
	initData.m_isDepthWrite = false;
	// 裏面は描かない（既定のまま）。筒を板に直すと表の半分と裏の半分が同じ板に重なり、向きが逆になるので、片方だけが描かれて 1 枚になる
	m_model.InitForwardRendering(initData);
	m_model.SetShadowCasterFlag(false);
	Reset();
}

void SpeedAura::Reset()
{
	m_strength = 0.0f;
	m_overdrive = 0.0f;
	m_moveDirection = Vector3::Zero;
	m_isVisible = false;
	m_isEnabled = false;
}

void SpeedAura::Update()
{
	m_isVisible = false;
	if (m_player == nullptr)
	{
		return;
	}
	// 出さない間は強さを 0 に戻しておく（出し始めたときに、0 からふくらむように）
	if (!m_isEnabled)
	{
		m_strength = 0.0f;
		return;
	}

	const float dt = g_gameTime->GetFrameDeltaTime();
	m_time += dt;
	const SpeedSystem& speed = m_player->GetSpeedSystem();
	m_strength = nsSpeedFlame::Follow(m_strength, speed, dt);
	const float overdriveTarget = speed.IsOverdrive() ? 1.0f : 0.0f;
	m_overdrive += (overdriveTarget - m_overdrive) * min(m_effectParam.speedAura.overdriveFollowRate * dt, 1.0f);

	// 進む向きをなめらかに追いかける（止まっているときは 0 へ。オーラは上へ立ちのぼるだけになる）
	Vector3 target = m_player->GetMoveSpeed();
	if (target.Length() > MIN_MOVE_SPEED)
	{
		target.Normalize();
	}
	else
	{
		target = Vector3::Zero;
	}
	m_moveDirection += (target - m_moveDirection) * min(m_effectParam.speedAura.directionFollowRate * dt, 1.0f);

	if (m_strength < nsSpeedFlame::HIDE_STRENGTH)
	{
		return;
	}

	// 板は胸から少しカメラの奥へ置く（体が手前に重なるように）
	const Vector3 chest = m_player->GetChestPosition();
	Vector3 away = chest - g_camera3D->GetPosition();
	away.Normalize();
	const Vector3 center = chest + away * m_effectParam.speedAura.depthOffset;

	// モデルの位置と大きさは、エンジンが画面の外かを調べるのに使うので、板が入る箱にしておく（形はシェーダーで作り直す）
	const float sizeScale = HALF_SIZE;
	m_model.SetTRS(center - Vector3::AxisZ * HALF_SIZE, Quaternion::Identity, Vector3(sizeScale, sizeScale, HALF_SIZE * 2.0f / MODEL_LENGTH));
	m_model.Update();

	m_constant.center = center;
	m_constant.halfSize = HALF_SIZE;
	m_constant.moveDirection = m_moveDirection;
	m_constant.strength = m_strength;
	m_constant.time = m_time;
	m_constant.overdrive = m_overdrive;
	m_isVisible = true;
}

void SpeedAura::Draw(RenderContext& rc)
{
	if (m_isVisible)
	{
		m_model.Draw(rc);
	}
}
