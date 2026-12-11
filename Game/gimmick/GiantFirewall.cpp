#include "stdafx.h"
#include "gimmick/GiantFirewall.h"

#include "actor/BattleCharacter.h"
#include "param/GameParam.h"
#include "effect/EffectManager.h"
#include "sound/GameSound.h"

void GiantFirewall::Init(BattleCharacter* player)
{
	m_player = player;

	const StageParam::Block& wall = nsGameParam::Get().stage.giantFirewall;

	const Vector3 position(wall.position[0], wall.position[1], wall.position[2]);
	const Vector3 size(wall.size[0], wall.size[1], wall.size[2]);

	m_collider.Create(size);

	InitBody();

	// ライトに関係なく光らせるので、専用のシェーダーでフォワード描画する
	m_constant.center.Set(position.x, position.y, position.z, m_gimmickParam.giantFirewall.textFloorY);
	m_constant.halfSize.Set(size.x * 0.5f, size.y * 0.5f, size.z * 0.5f, 0.0f);
	m_textTexture.InitFromDDSFile(L"Assets/modelData/stage/giant_firewall_text.DDS");

	ModelInitData initData;
	initData.m_tkmFilePath = "Assets/modelData/debug/debug_wall.tkm";
	initData.m_fxFilePath = "Assets/shader/giantFirewall.fx";
	initData.m_expandShaderResoruceView[0] = &m_textTexture;
	initData.m_expandConstantBuffer = &m_constant;
	initData.m_expandConstantBufferSize = sizeof(m_constant);
	initData.m_colorBufferFormat[0] = DXGI_FORMAT_R16G16B16A16_FLOAT;
	m_model.InitForwardRendering(initData);
	m_model.SetPosition(position);
	m_model.SetScale(size.x / MODEL_SIZE, size.y / MODEL_SIZE, size.z / MODEL_SIZE);
	m_model.Update();

	m_flash.Init("Assets/modelData/debug/debug_white.DDS",
		static_cast<float>(g_graphicsEngine->GetFrameBufferWidth()),
		static_cast<float>(g_graphicsEngine->GetFrameBufferHeight()));
}

void GiantFirewall::Reset()
{
	m_flashTimer = 0.0f;
	m_isReached = false;
	m_isReachedInOverdrive = false;
	m_isBroken = false;
	m_isRejected = false;

	// 壊したとき・線を越えたときに物理の世界から外していたら、置き直す
	if (!m_hasBody)
	{
		InitBody();
	}
}

void GiantFirewall::InitBody()
{
	const StageParam::Block& wall = nsGameParam::Get().stage.giantFirewall;

	RigidBodyInitData data;
	data.pos = Vector3(wall.position[0], wall.position[1], wall.position[2]);
	data.collider = &m_collider;
	m_body.Init(data);
	m_hasBody = true;
}

void GiantFirewall::ReleaseBody()
{
	if (!m_hasBody)
	{
		return;
	}
	m_body.Release();
	m_hasBody = false;
}

float GiantFirewall::GetFrontZ() const
{
	const StageParam::Block& wall = nsGameParam::Get().stage.giantFirewall;
	return wall.position[2] - wall.size[2] * 0.5f;
}

void GiantFirewall::Update()
{
	m_constant.cameraPos = g_camera3D->GetPosition();
	m_constant.time += g_gameTime->GetFrameDeltaTime();

	if (m_flashTimer > 0.0f)
	{
		m_flashTimer = max(m_flashTimer - g_gameTime->GetFrameDeltaTime(), 0.0f);
		m_flash.SetMulColor(Vector4(m_flashColor.x, m_flashColor.y, m_flashColor.z, m_flashTimer / m_gimmickParam.giantFirewall.flashTime));
		m_flash.Update();
	}

	// 壊れた後・弾き返された後は、もう調べない（弾き返された後に、また触れて何度もはじかれないように）
	if (m_isBroken || m_isRejected)
	{
		return;
	}

	UpdateReach();

	const StageParam::Block& wall = nsGameParam::Get().stage.giantFirewall;
	const Vector3& player = m_player->GetPosition();

	const float halfX = wall.size[0] * 0.5f;
	const float halfY = wall.size[1] * 0.5f;
	const float front = GetFrontZ();								// 手前の面（プレイヤーが来る側）
	const float back = wall.position[2] + wall.size[2] * 0.5f;	// 奥の面

	const bool isTouchZ = player.z >= front - m_gimmickParam.giantFirewall.touchDistance && player.z <= back;
	const bool isTouchX = fabsf(player.x - wall.position[0]) <= halfX;
	const bool isTouchY = player.y >= wall.position[1] - halfY && player.y <= wall.position[1] + halfY;

	if (!(isTouchZ && isTouchX && isTouchY))
	{
		return;
	}

	// 線を越えていたら、線で決めたとおりにする（壁の直前で OVERDRIVE が変わっても、結果は変えない）
	const bool canBreak = m_isReached ? m_isReachedInOverdrive : m_player->GetSpeedSystem().IsOverdrive();
	if (canBreak)
	{
		Break();
	}
	else
	{
		Bounce();
	}
}

void GiantFirewall::UpdateReach()
{
	if (m_isReached)
	{
		return;
	}

	const StageParam::Block& wall = nsGameParam::Get().stage.giantFirewall;
	const Vector3& player = m_player->GetPosition();

	// 壁の正面（横と高さが壁の中）で、線より奥へ来たら越えた
	const bool isInFrontX = fabsf(player.x - wall.position[0]) <= wall.size[0] * 0.5f;
	const bool isInFrontY = fabsf(player.y - wall.position[1]) <= wall.size[1] * 0.5f;
	if (!(isInFrontX && isInFrontY && player.z >= GetFrontZ() - m_gimmickParam.giantFirewall.triggerDistance))
	{
		return;
	}

	m_isReached = true;
	m_isReachedInOverdrive = m_player->GetSpeedSystem().IsOverdrive();

	// 壊せるなら、先に当たり判定を外しておく
	// （触れたかは Update の最初に調べるので、速いと、調べる前に当たり判定にぶつかって一瞬止まってしまうため）
	if (m_isReachedInOverdrive)
	{
		ReleaseBody();
	}
}

void GiantFirewall::Draw(RenderContext& rc)
{
	if (!m_isBroken)
	{
		m_model.Draw(rc);
	}

	if (m_flashTimer > 0.0f)
	{
		m_flash.Draw(rc);
	}
}

void GiantFirewall::Break()
{
	m_flashTimer = m_gimmickParam.giantFirewall.flashTime;
	m_flashColor = m_gimmickParam.giantFirewall.breakFlashColor;

	ReleaseBody();
	m_isBroken = true;

	const Vector3 chest = m_player->GetChestPosition();
	const Vector3 position(chest.x, chest.y, GetFrontZ());

	nsEffect::Play(EnEffect::Defeat, position, m_gimmickParam.giantFirewall.breakEffectScale);
	nsSound::Play(EnSound::FirewallBreak);
}

void GiantFirewall::Bounce()
{
	// しびれさせてはじく（しびれている間は入力が効かないので、はじかれた勢いがそのまま見える）
	m_player->Stun(Vector3(0.0f, m_gimmickParam.giantFirewall.bounceUpSpeed, -m_gimmickParam.giantFirewall.bounceBackSpeed));
	nsSound::Play(EnSound::FenceShock);

	// 線を越えた後なら、突破の失敗にする（線の外で触れたときは、ふだんどおりやり直せる）
	if (m_isReached)
	{
		m_isRejected = true;
		m_flashTimer = m_gimmickParam.giantFirewall.flashTime;
		m_flashColor = m_gimmickParam.giantFirewall.rejectFlashColor;
	}
}
