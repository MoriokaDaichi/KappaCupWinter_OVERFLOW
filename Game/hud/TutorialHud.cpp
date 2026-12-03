#include "stdafx.h"
#include "hud/TutorialHud.h"

#include "actor/BattleCharacter.h"
#include "param/GameParam.h"

void TutorialHud::Init(const BattleCharacter* player)
{
	m_player = player;
	m_panel.Init("Assets/shader/hudTutorial.fx", m_hudParam.tutorialHud.panelWidth, m_hudParam.tutorialHud.panelHeight);
	m_tab.Init("Assets/shader/hudTutorial.fx", m_hudParam.tutorialHud.tabWidth, m_hudParam.tutorialHud.tabHeight);
	m_text.Init(m_hudParam.tutorialHud.textHeight, JapaneseText::Align::Left);
	m_label.Init(LABEL_LENGTH, m_hudParam.tutorialHud.labelHeight, HudText::Align::Left);
	Reset();
}

void TutorialHud::Update()
{
	if (m_player == nullptr)
	{
		return;
	}

	// 読み直し（F5）で数が変わっても外を読まないように、毎回ここから取る
	const TutorialParam& param = nsGameParam::Get().tutorial;
	const int count = static_cast<int>(param.messages.size());
	const float playerZ = m_player->GetPosition().z;

	// ワープで一度に何個も越えたときは、いちばん奥の案内だけを出す（手前のものはもう通り過ぎた場所なので出さない）
	while (m_nextIndex < count && playerZ >= param.messages[m_nextIndex].z)
	{
		m_shownIndex = m_nextIndex;
		m_elapsed = 0.0f;
		m_nextIndex++;
	}

	if (m_shownIndex < 0)
	{
		return;
	}

	m_elapsed += g_gameTime->GetFrameDeltaTime();
	if (m_elapsed >= param.showTime || m_shownIndex >= count)
	{
		m_shownIndex = -1;
	}
}

void TutorialHud::Draw(RenderContext& rc)
{
	if (m_shownIndex < 0)
	{
		return;
	}

	const TutorialParam& param = nsGameParam::Get().tutorial;
	const std::string& text = param.messages[m_shownIndex].text;

	// 消える前の hud.json の tutorialHud.fadeTime 秒で、薄くしながら少し上へ逃がす
	const float remaining = param.showTime - m_elapsed;
	const float fade = min(remaining / m_hudParam.tutorialHud.fadeTime, 1.0f);
	const float panelY = m_hudParam.tutorialHud.panelPositionY + (1.0f - fade) * m_hudParam.tutorialHud.fadeRise;
	const float panelLeft = -m_hudParam.tutorialHud.panelWidth * 0.5f;

	// 帯は左から伸び、伸びきってから文字を 1 文字ずつ打ち出す
	const float reveal = min(m_elapsed / m_hudParam.tutorialHud.panelInTime, 1.0f);
	Vector4 accent = m_hudParam.tutorialHud.accentColor;
	accent.w = fade;
	m_panel.Update(Vector2(0.0f, panelY), accent, reveal);
	m_panel.Draw();

	if (reveal < 1.0f)
	{
		return;
	}

	// 文字は日本語なので、バイトではなく文字の数で打ち出す（JapaneseText が数える）
	const int typed = static_cast<int>((m_elapsed - m_hudParam.tutorialHud.panelInTime) / m_hudParam.tutorialHud.charInterval) + 1;
	Vector4 textColor = m_hudParam.tutorialHud.textColor;
	textColor.w = fade;
	m_text.SetText(text);
	m_text.SetVisibleCount(typed);
	m_text.SetColor(textColor);
	m_text.SetPosition(Vector2(panelLeft + m_hudParam.tutorialHud.textLeftPadding, panelY));
	m_text.Draw(rc);

	// 帯の左上のタブ（背景が明るくても小さな文字が読めるように、帯と同じ紺を敷く）
	const float tabLeft = panelLeft + m_hudParam.tutorialHud.tabLeft;
	const float tabY = panelY + (m_hudParam.tutorialHud.panelHeight + m_hudParam.tutorialHud.tabHeight) * 0.5f + m_hudParam.tutorialHud.tabGap;
	m_tab.Update(Vector2(tabLeft + m_hudParam.tutorialHud.tabWidth * 0.5f, tabY), accent, 1.0f);
	m_tab.Draw();

	char label[32];
	sprintf_s(label, "GUIDE %d/%d", m_shownIndex + 1, static_cast<int>(param.messages.size()));
	m_label.SetText(label);
	m_label.SetColor(accent);
	m_label.SetPosition(Vector2(tabLeft + m_hudParam.tutorialHud.labelLeftPadding, tabY));
	m_label.Draw();
}

void TutorialHud::Reset()
{
	m_nextIndex = 0;
	m_shownIndex = -1;
	m_elapsed = 0.0f;
}
