#include "stdafx.h"
#include "gimmick/FirewallBreach.h"

#include "actor/BattleCharacter.h"
#include "camera/GameCamera.h"
#include "effect/SpeedAura.h"
#include "gimmick/GiantFirewall.h"
#include "param/GameParam.h"
#include "sound/GameSound.h"

namespace
{
	// Vector4 は constexpr にできないので、クラスの定数ではなくここに置く
	const Vector4 GOAL_COLOR(0.0f, 0.9f, 1.0f, 1.0f);		///< 「GOAL」のシアン
	const Vector4 FAIL_COLOR(1.0f, 0.17f, 0.84f, 1.0f);		///< 「ACCESS DENIED」のマゼンタ

	/** 真ん中そろえの文字を作る */
	void InitText(HudText& hudText, const char* text, const float height, const float y, const Vector4& color)
	{
		hudText.Init(static_cast<int>(strlen(text)), height, HudText::Align::Center);
		hudText.SetText(text);
		hudText.SetPosition(Vector2(0.0f, y));
		hudText.SetColor(color);
	}
}

void FirewallBreach::Init(BattleCharacter* player, IController* playerController, GameCamera* camera, SpeedAura* speedAura, const GiantFirewall* firewall)
{
	m_player = player;
	m_playerController = playerController;
	m_camera = camera;
	m_speedAura = speedAura;
	m_firewall = firewall;
	m_controller.SetOwner(player);

	InitText(m_goalText, "GOAL", TEXT_HEIGHT, TEXT_Y, GOAL_COLOR);
	InitText(m_failText, "ACCESS DENIED", TEXT_HEIGHT, TEXT_Y, FAIL_COLOR);
}

void FirewallBreach::Update()
{
	switch (m_phase)
	{
	case Phase::None:
		if (m_firewall->IsReached())
		{
			Begin();
		}
		break;
	case Phase::Run:
		if (m_firewall->IsBroken())
		{
			// 突き破った。そのまま突撃を続けて、止まったカメラの右上へ抜けていく
			m_phase = Phase::Goal;
			m_timer = 0.0f;
			nsSound::Play(EnSound::Goal);
		}
		else if (m_firewall->IsRejected())
		{
			// 弾き返された。壁へ走り直さないように止める
			m_phase = Phase::Fail;
			m_timer = 0.0f;
			m_controller.SetRunning(false);
			nsSound::Play(EnSound::SignalLost);
		}
		break;
	case Phase::Goal:
	case Phase::Fail:
		m_timer += g_gameTime->GetFrameDeltaTime();
		break;
	}
}

void FirewallBreach::Begin()
{
	m_phase = Phase::Run;
	m_controller.SetRunning(true);
	m_player->SetController(&m_controller);
	// 地面を走らせず、少し上へまっすぐ突撃させる（企画書の表紙の絵）。向きは BreachController の前
	if (m_player->HasState(EnCharacterState::Dash))
	{
		m_player->ChangeState(EnCharacterState::Dash);
	}
	m_camera->StartBreachView(m_firewall->GetFrontZ() - nsGameParam::Get().camera.breachStopDistance);

	// OVERDRIVE のときだけ、炎のオーラをまとう（壊せる＝突っ込む勢いを見せる）
	if (m_firewall->IsReachedInOverdrive())
	{
		m_speedAura->SetEnabled(true);
	}
}

bool FirewallBreach::IsFinished() const
{
	switch (m_phase)
	{
	case Phase::Goal:	return m_timer >= GOAL_TO_RESULT_TIME;
	case Phase::Fail:	return m_timer >= FAIL_TO_RESULT_TIME;
	default:			return false;
	}
}

void FirewallBreach::Draw()
{
	if (m_phase == Phase::Goal)
	{
		m_goalText.Draw();
	}
	else if (m_phase == Phase::Fail)
	{
		m_failText.Draw();
	}
}

void FirewallBreach::Reset()
{
	if (m_phase != Phase::None)
	{
		m_player->SetController(m_playerController);
		m_camera->EndBreachView();
	}
	m_phase = Phase::None;
	m_timer = 0.0f;
	// オーラを消すのは SpeedAura の Reset（Game が呼ぶ）
}
