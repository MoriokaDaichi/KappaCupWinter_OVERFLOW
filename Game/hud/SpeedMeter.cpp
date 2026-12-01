#include "stdafx.h"
#include "hud/SpeedMeter.h"

#include "actor/BattleCharacter.h"

namespace
{
	// Vector4 は constexpr にできないので、クラスの定数ではなくここに置く
	const Vector4 LEVEL_COLOR(1.0f, 1.0f, 1.0f, 1.0f);			///< Lv の数字の色
	const Vector4 LABEL_COLOR(0.71f, 0.30f, 1.0f, 1.0f);		///< 「Lv」の文字の紫（#b44dff）
	const Vector4 OVERDRIVE_COLOR(0.0f, 0.90f, 1.0f, 1.0f);		///< OVERDRIVE 中の文字のシアン（#00e5ff）
	const Vector4 PULSE_TEXT_COLOR(1.0f, 0.17f, 0.84f, 1.0f);	///< 撃破の光が届いた瞬間の Lv の数字のマゼンタ（#ff2bd6）
	constexpr float DIGITAL_CELL_ASPECT = 64.0f / 96.0f;		///< デジタルのフォントの 1 マスの幅÷高さ（HudText の CELL_ASPECT と同じ）
}

void SpeedMeter::Init(const BattleCharacter* player)
{
	m_player = player;
	m_meter.Init("Assets/shader/hudSpeedMeter.fx", METER_SIZE, METER_SIZE);
	m_levelText.Init(LEVEL_LENGTH, LEVEL_HEIGHT, HudText::Align::Center);
	m_levelText.SetColor(LEVEL_COLOR);
	m_labelText.Init(LABEL_LENGTH, LABEL_HEIGHT, HudText::Align::Right);
	m_speedText.Init(SPEED_LENGTH, SPEED_HEIGHT, HudText::Align::Center);
	m_speedText.SetColor(LEVEL_COLOR);
}

Vector2 SpeedMeter::GetMeterCenter()
{
	const float cornerX = UI_SPACE_WIDTH * 0.5f - SCREEN_MARGIN;
	const float cornerY = -(UI_SPACE_HEIGHT * 0.5f - SCREEN_MARGIN);
	return Vector2(cornerX - METER_SIZE * 0.5f, cornerY + METER_SIZE * 0.5f);
}

void SpeedMeter::Draw()
{
	if (m_player == nullptr)
	{
		return;
	}

	const SpeedSystem& speed = m_player->GetSpeedSystem();
	const bool isOverdrive = speed.IsOverdrive();

	// 右下の角
	const float cornerX = UI_SPACE_WIDTH * 0.5f - SCREEN_MARGIN;
	const float cornerY = -(UI_SPACE_HEIGHT * 0.5f - SCREEN_MARGIN);

	// 実際の速さ（デバッグ表示の「横の速さ」と同じく、縦の速さは入れない）
	Vector3 horizontal = m_player->GetMoveSpeed();
	horizontal.y = 0.0f;
	const float actualSpeed = horizontal.Length();

	// 撃破の光が届いたら、メーター全体をマゼンタに光らせて針を跳ねさせる（はじめ強く、すぐ消える）
	// シェーダーには残りの割合（1 から 0）をそのまま渡し、光の強さと波の位置はシェーダーで決める
	m_pulseTimer = max(m_pulseTimer - g_gameTime->GetFrameDeltaTime(), 0.0f);
	const float pulseRate = m_pulseTimer / PULSE_TIME;
	const float pulse = pulseRate * pulseRate;
	const float needleRate = isOverdrive ? 1.0f : min(speed.GetLevelRate() + PULSE_NEEDLE_KICK * pulse, 1.0f);
	m_meter.Update(GetMeterCenter(), LEVEL_COLOR, needleRate, isOverdrive ? 1.0f : 0.0f, pulseRate);
	m_meter.Draw();

	const Vector2 levelPos(cornerX - METER_SIZE * LEVEL_X_RATE, cornerY + METER_SIZE * LEVEL_Y_RATE);
	char levelText[8];
	sprintf_s(levelText, "%d", speed.GetLevel());
	m_levelText.SetText(levelText);
	// Lv の数字も、光った瞬間はマゼンタにする
	m_levelText.SetColor(Vector4(
		LEVEL_COLOR.x + (PULSE_TEXT_COLOR.x - LEVEL_COLOR.x) * pulse,
		LEVEL_COLOR.y + (PULSE_TEXT_COLOR.y - LEVEL_COLOR.y) * pulse,
		LEVEL_COLOR.z + (PULSE_TEXT_COLOR.z - LEVEL_COLOR.z) * pulse,
		1.0f));
	m_levelText.SetPosition(levelPos);
	m_levelText.Draw();

	m_labelText.SetText(isOverdrive ? "OVERDRIVE" : "Lv");
	m_labelText.SetColor(isOverdrive ? OVERDRIVE_COLOR : LABEL_COLOR);
	// 「Lv」は数字の左に置く（数字の幅 ＝ 高さ × 1 マスの幅÷高さ）
	const float levelHalfWidth = LEVEL_HEIGHT * DIGITAL_CELL_ASPECT * LEVEL_LENGTH * 0.5f;
	const float labelX = levelPos.x - levelHalfWidth - LABEL_GAP;
	const float labelY = cornerY + METER_SIZE * LABEL_Y_RATE;
	m_labelText.SetPosition(Vector2(labelX, labelY));
	m_labelText.Draw();

	char speedText[8];
	sprintf_s(speedText, "%.0f", min(actualSpeed, SPEED_MAX_SHOW));
	m_speedText.SetText(speedText);
	m_speedText.SetPosition(Vector2(cornerX - METER_SIZE * SPEED_X_RATE, cornerY + METER_SIZE * SPEED_Y_RATE));
	m_speedText.Draw();
}
