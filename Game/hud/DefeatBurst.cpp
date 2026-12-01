#include "stdafx.h"
#include "hud/DefeatBurst.h"

#include "actor/BattleCharacter.h"
#include "camera/ScreenPosition.h"
#include "hud/SpeedMeter.h"

namespace
{
	// Vector4 は constexpr にできないので、クラスの定数ではなくここに置く
	const Vector4 SHELL_COLOR(0.55f, 0.85f, 1.0f, 1.0f);		///< 殻の薄いシアン
	const Vector4 SPARK_COLOR_A(0.0f, 0.9f, 1.0f, 1.0f);		///< 光の粒のシアン（#00e5ff）
	const Vector4 SPARK_COLOR_B(1.0f, 0.17f, 0.84f, 1.0f);		///< 光の粒のマゼンタ（#ff2bd6）。交互に使う
	constexpr float TWO_PI = 6.2831853f;
}

void DefeatBurst::Init(const BattleCharacter* player)
{
	m_player = player;
	m_shell.Init("Assets/shader/hudShell.fx", SHELL_SIZE, SHELL_SIZE);
	for (HudShape& shape : m_sparkShapes)
	{
		shape.Init("Assets/shader/hudSpark.fx", SPARK_SIZE, SPARK_SIZE);
	}
	Reset();
}

void DefeatBurst::Reset()
{
	m_shellElapsed = 0.0f;
	m_isShellActive = false;
	m_isArrived = false;
	m_nextSpark = 0;
	for (Spark& spark : m_sparks)
	{
		spark.isActive = false;
	}
	m_lastDefeatCount = (m_player != nullptr) ? m_player->GetDefeatCount() : 0;
}

void DefeatBurst::Update()
{
	m_isArrived = false;
	if (m_player == nullptr)
	{
		return;
	}

	const float dt = g_gameTime->GetFrameDeltaTime();

	// 倒した回数が増えたら、殻を最初から出し直す（やり直しで回数が減ったときは出さない）
	const int defeatCount = m_player->GetDefeatCount();
	if (defeatCount > m_lastDefeatCount)
	{
		m_shellElapsed = 0.0f;
		m_isShellActive = true;
		SpawnSparks();
	}
	m_lastDefeatCount = defeatCount;

	// 現れて、割れて、消えきったら殻をしまう
	if (m_isShellActive)
	{
		m_shellElapsed += dt;
		if (m_shellElapsed >= APPEAR_TIME + BREAK_TIME)
		{
			m_isShellActive = false;
		}
	}

	UpdateSparks(dt);
}

void DefeatBurst::SpawnSparks()
{
	// 出る場所はプレイヤーの胸のまわりの殻の縁。カメラの後ろにいるときは画面の下のほうから出す
	Vector2 center(0.0f, BEHIND_CAMERA_Y);
	nsScreen::CalcScreenPosition(m_player->GetChestPosition(), center);

	const float ringRadius = SHELL_SIZE * 0.5f * SHELL_RING_RATE;
	const float angleOffset = static_cast<float>(m_lastDefeatCount) * BURST_ANGLE_STEP;
	for (int i = 0; i < SPARK_PER_BURST; i++)
	{
		// 殻のまわりに等しい間隔で並べ、そこから外へふくらんでメーターへ向かう
		const float angle = angleOffset + TWO_PI * i / SPARK_PER_BURST;
		const Vector2 direction(cosf(angle), sinf(angle));

		Spark& spark = m_sparks[m_nextSpark];
		spark.start = Vector2(center.x + direction.x * ringRadius, center.y + direction.y * ringRadius);
		spark.control = Vector2(spark.start.x + direction.x * SPARK_SPREAD, spark.start.y + direction.y * SPARK_SPREAD);
		spark.delay = APPEAR_TIME + SPARK_DELAY_STEP * i;
		spark.elapsed = 0.0f;
		spark.isActive = true;
		spark.isLead = (i == 0);
		m_nextSpark = (m_nextSpark + 1) % SPARK_COUNT;
	}
}

void DefeatBurst::UpdateSparks(const float dt)
{
	for (Spark& spark : m_sparks)
	{
		if (!spark.isActive)
		{
			continue;
		}
		spark.elapsed += dt;
		if (spark.elapsed >= spark.delay + SPARK_FLY_TIME)
		{
			spark.isActive = false;
			// メーターを光らせるのは先頭の粒だけ（続く粒で何度も光り直すと、広がる波が見えなくなる）
			if (spark.isLead)
			{
				m_isArrived = true;
			}
		}
	}
}

void DefeatBurst::DrawShell()
{
	if (m_player == nullptr || !m_isShellActive)
	{
		return;
	}

	Vector2 center;
	if (!nsScreen::CalcScreenPosition(m_player->GetChestPosition(), center))
	{
		return;
	}

	// 現れている間: 濃くなりながら、大きめからプレイヤーへ縮む（ease-out）
	// 割れている間: value2 に飛び散り具合（0〜1）を渡す
	const Vector4 color(SHELL_COLOR.x, SHELL_COLOR.y, SHELL_COLOR.z, SHELL_ALPHA);
	if (m_shellElapsed < APPEAR_TIME)
	{
		const float appearRate = m_shellElapsed / APPEAR_TIME;
		const float rest = 1.0f - appearRate;
		const float ease = 1.0f - rest * rest * rest;
		const float scale = APPEAR_START_SCALE + (1.0f - APPEAR_START_SCALE) * ease;
		m_shell.Update(center, color, appearRate, 0.0f, 0.0f, scale);
	}
	else
	{
		const float breakRate = min((m_shellElapsed - APPEAR_TIME) / BREAK_TIME, 1.0f);
		m_shell.Update(center, color, 0.0f, 1.0f, breakRate);
	}
	m_shell.Draw();
}

void DefeatBurst::DrawSparks()
{
	const Vector2 end = SpeedMeter::GetMeterCenter();
	for (int i = 0; i < SPARK_COUNT; i++)
	{
		const Spark& spark = m_sparks[i];
		if (!spark.isActive || spark.elapsed < spark.delay)
		{
			continue;
		}

		// 2 次ベジェ曲線: (1-t)^2・始点 + 2(1-t)t・真ん中の点 + t^2・終点。t を 2 乗して、メーターへ吸い込まれるように速める
		const float rate = min((spark.elapsed - spark.delay) / SPARK_FLY_TIME, 1.0f);
		const float t = rate * rate;
		const float u = 1.0f - t;
		const Vector2 position(
			u * u * spark.start.x + 2.0f * u * t * spark.control.x + t * t * end.x,
			u * u * spark.start.y + 2.0f * u * t * spark.control.y + t * t * end.y);
		const float scale = 1.0f + (SPARK_END_SCALE - 1.0f) * rate;

		m_sparkShapes[i].Update(position, (i % 2 == 0) ? SPARK_COLOR_A : SPARK_COLOR_B, 0.0f, 0.0f, 0.0f, scale);
		m_sparkShapes[i].Draw();
	}
}
