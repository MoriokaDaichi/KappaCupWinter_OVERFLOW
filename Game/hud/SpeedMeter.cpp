#include "stdafx.h"
#include "hud/SpeedMeter.h"

#include "actor/BattleCharacter.h"
#include "effect/SpeedFlame.h"

namespace
{
	// Vector4 は constexpr にできないので、クラスの定数ではなくここに置く
	const Vector4 LEVEL_COLOR(1.0f, 1.0f, 1.0f, 1.0f);			///< Lv の数字の色
	const Vector4 LABEL_COLOR(0.71f, 0.30f, 1.0f, 1.0f);		///< 「Lv」の文字の紫（#b44dff）
	const Vector4 OVERDRIVE_COLOR(0.0f, 0.90f, 1.0f, 1.0f);		///< OVERDRIVE 中の文字のシアン（#00e5ff）
	// 光る色。a はメーターを暗くする強さ（hudSpeedMeter.fx の shapeColor.a）
	const Vector4 DEFEAT_PULSE_COLOR(1.0f, 0.17f, 0.84f, 0.0f);	///< 撃破の光が届いたときのマゼンタ（#ff2bd6）
	const Vector4 LEVEL_UP_COLOR(0.0f, 0.90f, 1.0f, 0.0f);		///< Lv アップのシアン（#00e5ff）
	const Vector4 LEVEL_DOWN_COLOR(1.0f, 0.15f, 0.2f, 0.0f);	///< Lv ダウンの赤
	constexpr float DIGITAL_CELL_ASPECT = 64.0f / 96.0f;		///< デジタルのフォントの 1 マスの幅÷高さ（HudText の CELL_ASPECT と同じ）
	constexpr int TEXT_BUFFER_SIZE = 8;							///< 数字を文字にするときの入れ物の大きさ
}

void SpeedMeter::Init(const BattleCharacter* player)
{
	m_player = player;
	m_meter.Init("Assets/shader/hudSpeedMeter.fx", METER_SIZE, METER_SIZE);
	m_shockwave.Init("Assets/shader/hudShockwave.fx", SHOCK_SIZE, SHOCK_SIZE);
	m_flame.Init("Assets/shader/hudMeterFlame.fx", METER_SIZE * FLAME_PLATE_RATE, METER_SIZE * FLAME_PLATE_RATE);
	m_levelText.Init(LEVEL_LENGTH, LEVEL_HEIGHT, HudText::Align::Center);
	m_levelText.SetColor(LEVEL_COLOR);
	m_levelGhost.Init(LEVEL_LENGTH, LEVEL_HEIGHT, HudText::Align::Center);
	m_labelText.Init(LABEL_LENGTH, LABEL_HEIGHT, HudText::Align::Right);
	m_speedText.Init(SPEED_LENGTH, SPEED_HEIGHT, HudText::Align::Center);
	m_speedText.SetColor(LEVEL_COLOR);
	Reset();
}

void SpeedMeter::Reset()
{
	m_pulseTimer = 0.0f;
	m_glitchTimer = 0.0f;
	m_shockTimer = 0.0f;
	m_flameStrength = 0.0f;
	m_flameOverdrive = 0.0f;
	m_lastLevel = (m_player != nullptr) ? m_player->GetSpeedSystem().GetLevel() : 1;
	m_oldLevel = m_lastLevel;
}

void SpeedMeter::Pulse()
{
	StartPulse(DEFEAT_PULSE_COLOR, 0.0f);
}

void SpeedMeter::StartPulse(const Vector4& color, const float dim)
{
	m_pulseTimer = PULSE_TIME;
	m_pulseColor = Vector4(color.x, color.y, color.z, dim);
}

Vector2 SpeedMeter::GetMeterCenter()
{
	const float cornerX = UI_SPACE_WIDTH * 0.5f - SCREEN_MARGIN;
	const float cornerY = -(UI_SPACE_HEIGHT * 0.5f - SCREEN_MARGIN);
	return Vector2(cornerX - METER_SIZE * 0.5f, cornerY + METER_SIZE * 0.5f);
}

void SpeedMeter::CheckLevelChange(const int level)
{
	if (level == m_lastLevel)
	{
		return;
	}

	// 上がったらシアンで光らせて衝撃波、下がったら赤で光らせてメーターを暗くする
	m_isLevelUp = (level > m_lastLevel);
	m_oldLevel = m_lastLevel;
	m_glitchTimer = GLITCH_TIME;
	if (m_isLevelUp)
	{
		StartPulse(LEVEL_UP_COLOR, 0.0f);
		m_shockTimer = SHOCK_TIME;
	}
	else
	{
		StartPulse(LEVEL_DOWN_COLOR, LEVEL_DOWN_DIM);
	}
	m_lastLevel = level;
}

void SpeedMeter::Draw()
{
	if (m_player == nullptr)
	{
		return;
	}

	const SpeedSystem& speed = m_player->GetSpeedSystem();
	const bool isOverdrive = speed.IsOverdrive();
	const int level = speed.GetLevel();
	const float dt = g_gameTime->GetFrameDeltaTime();
	CheckLevelChange(level);

	// 右下の角
	const float cornerX = UI_SPACE_WIDTH * 0.5f - SCREEN_MARGIN;
	const float cornerY = -(UI_SPACE_HEIGHT * 0.5f - SCREEN_MARGIN);

	// 実際の速さ（デバッグ表示の「横の速さ」と同じく、縦の速さは入れない）
	Vector3 horizontal = m_player->GetMoveSpeed();
	horizontal.y = 0.0f;
	const float actualSpeed = horizontal.Length();

	// 衝撃波はメーターの下に敷く（2D は描く予約をした順に重なる）
	m_shockTimer = max(m_shockTimer - dt, 0.0f);
	DrawShockwave(Vector2(cornerX, cornerY));
	DrawFlame(Vector2(cornerX, cornerY), speed, dt);

	// 光ったら、メーター全体を光る色に染めて針を跳ねさせる（はじめ強く、すぐ消える）
	// シェーダーには残りの割合（1 から 0）をそのまま渡し、光の強さと波の位置はシェーダーで決める
	m_pulseTimer = max(m_pulseTimer - dt, 0.0f);
	const float pulseRate = m_pulseTimer / PULSE_TIME;
	const float pulse = pulseRate * pulseRate;
	const float needleRate = isOverdrive ? 1.0f : min(speed.GetLevelRate() + PULSE_NEEDLE_KICK * pulse, 1.0f);
	m_meter.Update(GetMeterCenter(), m_pulseColor, needleRate, isOverdrive ? 1.0f : 0.0f, pulseRate);
	m_meter.Draw();

	const Vector2 levelPos(cornerX - METER_SIZE * LEVEL_X_RATE, cornerY + METER_SIZE * LEVEL_Y_RATE);
	m_glitchTimer = max(m_glitchTimer - dt, 0.0f);
	DrawLevel(level, levelPos, pulse);

	m_labelText.SetText(isOverdrive ? "OVERDRIVE" : "Lv");
	m_labelText.SetColor(isOverdrive ? OVERDRIVE_COLOR : LABEL_COLOR);
	// 「Lv」は数字の左に置く（数字の幅 ＝ 高さ × 1 マスの幅÷高さ）
	const float levelHalfWidth = LEVEL_HEIGHT * DIGITAL_CELL_ASPECT * LEVEL_LENGTH * 0.5f;
	const float labelX = levelPos.x - levelHalfWidth - LABEL_GAP;
	const float labelY = cornerY + METER_SIZE * LABEL_Y_RATE;
	m_labelText.SetPosition(Vector2(labelX, labelY));
	m_labelText.Draw();

	char speedText[TEXT_BUFFER_SIZE];
	sprintf_s(speedText, "%.0f", min(actualSpeed, SPEED_MAX_SHOW));
	m_speedText.SetText(speedText);
	m_speedText.SetPosition(Vector2(cornerX - METER_SIZE * SPEED_X_RATE, cornerY + METER_SIZE * SPEED_Y_RATE));
	m_speedText.Draw();
}

void SpeedMeter::DrawShockwave(const Vector2& corner)
{
	if (m_shockTimer <= 0.0f)
	{
		return;
	}
	// value: 広がり具合（0 から 1）。中心はメーターの針の根元（右下の角）
	const float progress = 1.0f - m_shockTimer / SHOCK_TIME;
	m_shockwave.Update(corner, LEVEL_UP_COLOR, progress);
	m_shockwave.Draw();
}

void SpeedMeter::DrawFlame(const Vector2& corner, const SpeedSystem& speed, const float dt)
{
	m_flameStrength = nsSpeedFlame::Follow(m_flameStrength, speed, dt);
	const float overdriveTarget = speed.IsOverdrive() ? 1.0f : 0.0f;
	m_flameOverdrive += (overdriveTarget - m_flameOverdrive) * min(FLAME_OVERDRIVE_RATE * dt, 1.0f);
	if (m_flameStrength < nsSpeedFlame::HIDE_STRENGTH)
	{
		return;
	}

	// 板の右下の角を、メーターの右下の角（針の根元）にそろえる
	const float plateSize = METER_SIZE * FLAME_PLATE_RATE;
	const Vector2 center(corner.x - plateSize * 0.5f, corner.y + plateSize * 0.5f);
	// value: 炎の強さ、value2: OVERDRIVE の色にする割合
	m_flame.Update(center, Vector4::White, m_flameStrength, 0.0f, m_flameOverdrive);
	m_flame.Draw();
}

void SpeedMeter::DrawLevel(const int level, const Vector2& levelPos, const float pulse)
{
	// 光っている間は、数字も光る色に染める
	const Vector4 textColor(
		LEVEL_COLOR.x + (m_pulseColor.x - LEVEL_COLOR.x) * pulse,
		LEVEL_COLOR.y + (m_pulseColor.y - LEVEL_COLOR.y) * pulse,
		LEVEL_COLOR.z + (m_pulseColor.z - LEVEL_COLOR.z) * pulse,
		1.0f);
	m_levelText.SetColor(textColor);

	char levelText[TEXT_BUFFER_SIZE];
	if (m_glitchTimer <= 0.0f)
	{
		sprintf_s(levelText, "%d", level);
		m_levelText.SetText(levelText);
		m_levelText.SetPosition(levelPos);
		m_levelText.Draw();
		return;
	}

	// グリッチ: GLITCH_STEP ごとに、古い数字と新しい数字を入れ替え、左右へずらす向きを変える
	const float elapsed = GLITCH_TIME - m_glitchTimer;
	const int step = static_cast<int>(elapsed / GLITCH_STEP);
	const bool isOddStep = (step % 2 == 1);
	const bool showOld = (elapsed < GLITCH_SWAP_TIME) && isOddStep;
	const float glitchRate = m_glitchTimer / GLITCH_TIME;	// 1 から 0 へ
	const float jitter = GLITCH_JITTER * glitchRate * (isOddStep ? -1.0f : 1.0f);
	sprintf_s(levelText, "%d", showOld ? m_oldLevel : level);

	// Lv アップは大きく出てから縮み、Lv ダウンは大きさを変えずに震えるだけ
	const float scale = m_isLevelUp ? 1.0f + LEVEL_UP_POP * glitchRate * glitchRate : 1.0f;
	const Vector2 position(levelPos.x + jitter, levelPos.y);

	// 後ろに、光る色の数字を逆の向きへずらして重ねる（色ずれ）
	m_levelGhost.SetText(levelText);
	m_levelGhost.SetColor(Vector4(m_pulseColor.x, m_pulseColor.y, m_pulseColor.z, glitchRate));
	m_levelGhost.SetPosition(Vector2(levelPos.x - jitter - GLITCH_GHOST, levelPos.y), scale);
	m_levelGhost.Draw();

	m_levelText.SetText(levelText);
	m_levelText.SetPosition(position, scale);
	m_levelText.Draw();
}
