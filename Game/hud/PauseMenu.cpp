#include "stdafx.h"
#include "hud/PauseMenu.h"

#include "input/InputManager.h"
#include "sound/GameSound.h"

namespace
{
	// 並びは PauseMenu::Choice の Resume からの順と同じ。「やり直す」はチェックポイントからやり直す
	const char* ITEM_TEXTS[] = { u8"再開", u8"やり直す", u8"設定", u8"タイトルに戻る" };
}

void PauseMenu::Init()
{
	static_assert(ARRAYSIZE(ITEM_TEXTS) == ITEM_NUM, "ITEM_TEXTS の数を ITEM_NUM と合わせてください");

	m_dim.Init("Assets/shader/hudFill.fx", UI_SPACE_WIDTH, UI_SPACE_HEIGHT);
	m_cursor.Init("Assets/shader/hudTutorial.fx", m_hudParam.pauseMenu.cursorWidth, m_hudParam.pauseMenu.cursorHeight);

	const char* header = "PAUSE";
	m_header.Init(static_cast<int>(strlen(header)), m_hudParam.pauseMenu.headerHeight, HudText::Align::Center);
	m_header.SetText(header);
	m_header.SetColor(m_hudParam.pauseMenu.headerColor);
	m_header.SetPosition(Vector2(0.0f, m_hudParam.pauseMenu.headerY));

	for (int i = 0; i < ITEM_NUM; i++)
	{
		m_items[i].Init(m_hudParam.pauseMenu.itemHeight, JapaneseText::Align::Center);
		m_items[i].SetText(ITEM_TEXTS[i]);
		m_items[i].SetPosition(Vector2(0.0f, m_hudParam.pauseMenu.itemTopY - m_hudParam.pauseMenu.itemSpacing * i));
	}

	m_guide.Init(m_hudParam.pauseMenu.guideHeight, JapaneseText::Align::Center);
	m_guide.SetText(u8"[A] 決定　[B] 戻る");
	m_guide.SetColor(m_hudParam.pauseMenu.guideColor);
	m_guide.SetPosition(Vector2(0.0f, m_hudParam.pauseMenu.guideY));
}

void PauseMenu::Open()
{
	m_selector.Reset(0);
}

PauseMenu::Choice PauseMenu::Update(const InputManager& input)
{
	if (m_selector.Update(input, ITEM_NUM))
	{
		nsSound::Play(EnSound::UiCursor);
	}

	// B と、開いたときと同じ Start は「再開」（閉じる）
	if (input.IsTrigger(EnInputAction::Cancel) || input.IsTrigger(EnInputAction::Pause))
	{
		nsSound::Play(EnSound::UiCancel);
		return Choice::Resume;
	}

	if (input.IsTrigger(EnInputAction::Jump))
	{
		nsSound::Play(EnSound::UiDecide);
		// 0 番が Resume なので、1 つずらして Choice にする
		return static_cast<Choice>(m_selector.GetIndex() + static_cast<int>(Choice::Resume));
	}

	return Choice::None;
}

void PauseMenu::Draw(RenderContext& rc)
{
	m_dim.Update(Vector2::Zero, m_hudParam.pauseMenu.dimColor, 0.0f);
	m_dim.Draw();

	m_header.Draw();

	// 帯を先に描き、その上に文字を重ねる
	const int selected = m_selector.GetIndex();
	m_cursor.Update(Vector2(0.0f, m_hudParam.pauseMenu.itemTopY - m_hudParam.pauseMenu.itemSpacing * selected), m_hudParam.pauseMenu.cursorColor, 1.0f);
	m_cursor.Draw();

	for (int i = 0; i < ITEM_NUM; i++)
	{
		m_items[i].SetColor(i == selected ? m_hudParam.pauseMenu.selectedColor : m_hudParam.pauseMenu.unselectedColor);
		m_items[i].Draw(rc);
	}

	m_guide.Draw(rc);
}
