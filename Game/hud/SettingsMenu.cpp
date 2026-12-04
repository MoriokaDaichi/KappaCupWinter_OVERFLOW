#include "stdafx.h"
#include "hud/SettingsMenu.h"

#include "input/InputManager.h"
#include "settings/GameSettings.h"
#include "sound/GameSound.h"

namespace
{
	/** 値をどんな文字で見せるか */
	enum class Display : int
	{
		Level,			///< 段階の数字そのまま（音量の「7」）
		Rate,			///< 倍率（カメラの速さ。10 を「1.0X」）
		OnOff,			///< 0 を「OFF」、1 を「ON」
		TenPercent,		///< 10 倍して %（画面演出の強さ。10 を「100%」）
		Percent,		///< そのまま %（デッドゾーンの「24%」）
		Action,			///< 値を持たず、A で何かする（初期値に戻す）
	};

	/** 設定画面の 1 行。項目を足すときは、この表に 1 行足して、SettingsMenu.h の ROW_NUM を合わせる */
	struct Row
	{
		const char* label;					///< 名前（UTF-8。フォントの画像にある文字だけ）
		int GameSettings::* value;			///< どの値を変えるか（Action の行は nullptr）
		int minValue;						///< いちばん小さい値
		int maxValue;						///< いちばん大きい値
		int step;							///< 左右 1 回で変える量
		Display display;					///< 見せ方
	};

	const Row ROWS[] =
	{
		{ u8"BGMの音量",		&GameSettings::bgmVolume,		0, nsSettings::VOLUME_MAX, 1, Display::Level },
		{ u8"効果音の音量",		&GameSettings::seVolume,		0, nsSettings::VOLUME_MAX, 1, Display::Level },
		{ u8"カメラ感度（横）",	&GameSettings::cameraSpeedX,	nsSettings::CAMERA_SPEED_MIN, nsSettings::CAMERA_SPEED_MAX, 1, Display::Rate },
		{ u8"カメラ感度（縦）",	&GameSettings::cameraSpeedY,	nsSettings::CAMERA_SPEED_MIN, nsSettings::CAMERA_SPEED_MAX, 1, Display::Rate },
		{ u8"カメラの上下反転",	&GameSettings::isInvertY,		0, 1, 1, Display::OnOff },
		{ u8"画面演出の強さ",	&GameSettings::effectStrength,	0, nsSettings::EFFECT_MAX, 1, Display::TenPercent },
		{ u8"デッドゾーン",		&GameSettings::deadZone,		nsSettings::DEAD_ZONE_MIN, nsSettings::DEAD_ZONE_MAX, nsSettings::DEAD_ZONE_STEP, Display::Percent },
		{ u8"初期値に戻す",		nullptr,						0, 0, 0, Display::Action },
	};

	const char* const HEADER_TEXT = "SETTINGS";
}

Vector4 SettingsMenu::MulAlpha(const Vector4& color, const float alpha)
{
	return Vector4(color.x, color.y, color.z, color.w * alpha);
}

std::string SettingsMenu::MakeValueText(const int row)
{
	const Row& r = ROWS[row];
	if (r.display == Display::Action)
	{
		return "";
	}

	const int value = nsSettings::Get().*r.value;
	char body[VALUE_TEXT_LENGTH + 1] = {};
	switch (r.display)
	{
	case Display::Level:
		sprintf_s(body, "%d", value);
		break;
	case Display::Rate:
		sprintf_s(body, "%.1fX", static_cast<float>(value) / nsSettings::CAMERA_SPEED_UNIT);
		break;
	case Display::OnOff:
		sprintf_s(body, "%s", (value != 0) ? "ON" : "OFF");
		break;
	case Display::TenPercent:
		sprintf_s(body, "%d%%", value * 10);
		break;
	case Display::Percent:
		sprintf_s(body, "%d%%", value);
		break;
	case Display::Action:
		break;
	}

	// まだ変えられる側にだけ矢印を出す（端まで行ったことが分かるように）
	const char* left = (value > r.minValue) ? "< " : "  ";
	const char* right = (value < r.maxValue) ? " >" : "  ";
	return std::string(left) + body + right;
}

void SettingsMenu::Init()
{
	static_assert(ARRAYSIZE(ROWS) == ROW_NUM, "ROWS の数を SettingsMenu.h の ROW_NUM と合わせてください");

	m_dim.Init("Assets/shader/hudFill.fx", UI_SPACE_WIDTH, UI_SPACE_HEIGHT);
	m_cursor.Init("Assets/shader/hudTutorial.fx", m_param.cursorWidth, m_param.cursorHeight);

	m_header.Init(static_cast<int>(strlen(HEADER_TEXT)), m_param.headerHeight, HudText::Align::Center);
	m_header.SetText(HEADER_TEXT);

	for (int i = 0; i < ROW_NUM; i++)
	{
		m_labels[i].Init(m_param.labelHeight, JapaneseText::Align::Left);
		m_labels[i].SetText(ROWS[i].label);
		m_values[i].Init(VALUE_TEXT_LENGTH, m_param.valueHeight, HudText::Align::Center);
	}

	m_guide.Init(m_param.guideHeight, JapaneseText::Align::Center);
	m_guide.SetText(u8"[←→] 変える　[A] 決定　[B] 戻る");
}

void SettingsMenu::Open()
{
	m_selector.Reset(0);
}

bool SettingsMenu::Update(const InputManager& input)
{
	// B と Start で閉じる。閉じるときに保存する（変えるたびに書くと、左右を押すたびにファイルを書くため）
	if (input.IsTrigger(EnInputAction::Cancel) || input.IsTrigger(EnInputAction::Pause))
	{
		nsSettings::Save();
		nsSound::Play(EnSound::UiCancel);
		return true;
	}

	if (m_selector.Update(input, ROW_NUM))
	{
		nsSound::Play(EnSound::UiCursor);
	}

	const Row& row = ROWS[m_selector.GetIndex()];
	if (row.display == Display::Action)
	{
		// 今は「初期値に戻す」だけ
		if (input.IsTrigger(EnInputAction::Jump))
		{
			nsSettings::Set(GameSettings());
			nsSound::RefreshVolumes();
			nsSound::Play(EnSound::UiDecide);
		}
		return false;
	}

	const int side = m_selector.UpdateSide(input);
	if (side == 0)
	{
		return false;
	}
	GameSettings settings = nsSettings::Get();
	const int before = settings.*row.value;
	const int after = max(row.minValue, min(before + side * row.step, row.maxValue));
	if (after == before)
	{
		return false;
	}
	settings.*row.value = after;
	nsSettings::Set(settings);
	// 鳴っている BGM にもすぐ効かせる。カーソルの音は新しい効果音の音量で鳴るので、大きさを確かめられる
	nsSound::RefreshVolumes();
	nsSound::Play(EnSound::UiCursor);
	return false;
}

void SettingsMenu::Draw(RenderContext& rc, const Vector2& center, const float scale, const float alpha, const bool isDimBack)
{
	if (alpha <= 0.0f)
	{
		return;
	}

	if (isDimBack)
	{
		m_dim.Update(Vector2::Zero, MulAlpha(m_param.dimColor, alpha), 0.0f);
		m_dim.Draw();
	}

	m_header.SetColor(MulAlpha(m_param.headerColor, alpha));
	m_header.SetPosition(Vector2(center.x, center.y + m_param.headerY * scale), scale);
	m_header.Draw();

	// 帯を先に描き、その上に文字を重ねる（2D は描く予約をした順に重なる）
	const int selected = m_selector.GetIndex();
	const float selectedY = m_param.itemTopY - m_param.itemSpacing * selected;
	m_cursor.Update(Vector2(center.x + m_param.cursorX * scale, center.y + selectedY * scale), MulAlpha(m_param.cursorColor, alpha), 1.0f, 0.0f, 0.0f, scale);
	m_cursor.Draw();

	for (int i = 0; i < ROW_NUM; i++)
	{
		const float y = center.y + (m_param.itemTopY - m_param.itemSpacing * i) * scale;
		const Vector4& labelColor = (i == selected) ? m_param.selectedColor : m_param.unselectedColor;
		m_labels[i].SetColor(MulAlpha(labelColor, alpha));
		m_labels[i].SetPosition(Vector2(center.x + m_param.labelX * scale, y), scale);
		m_labels[i].Draw(rc);

		if (ROWS[i].display == Display::Action)
		{
			continue;
		}
		const Vector4& valueColor = (i == selected) ? m_param.valueColor : m_param.unselectedColor;
		m_values[i].SetText(MakeValueText(i).c_str());
		m_values[i].SetColor(MulAlpha(valueColor, alpha));
		m_values[i].SetPosition(Vector2(center.x + m_param.valueX * scale, y), scale);
		m_values[i].Draw();
	}

	m_guide.SetColor(MulAlpha(m_param.guideColor, alpha));
	m_guide.SetPosition(Vector2(center.x, center.y + m_param.guideY * scale), scale);
	m_guide.Draw(rc);
}
