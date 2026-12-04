#include "stdafx.h"
#include "scene/MenuSelector.h"

#include "input/InputManager.h"

void MenuSelector::Reset(const int index)
{
	m_index = index;
	// 開いた瞬間にスティックを倒していても、すぐには動かさない
	m_lastStickDirection = 0;
	m_lastStickSide = 0;
}

int MenuSelector::ToStickDirection(const float value)
{
	if (value > STICK_THRESHOLD)
	{
		return 1;
	}
	if (value < -STICK_THRESHOLD)
	{
		return -1;
	}
	return 0;
}

int MenuSelector::UpdateSide(const InputManager& input)
{
	// 上下と同じく、倒した瞬間だけ 1 回動かす（倒しっぱなしで毎フレーム値が変わらないように）
	const int stickSide = ToStickDirection(input.GetMove().x);
	const bool isStickMoved = stickSide != 0 && stickSide != m_lastStickSide;
	m_lastStickSide = stickSide;

	if (input.IsTrigger(EnInputAction::MenuLeft) || (isStickMoved && stickSide < 0))
	{
		return -1;
	}
	if (input.IsTrigger(EnInputAction::MenuRight) || (isStickMoved && stickSide > 0))
	{
		return 1;
	}
	return 0;
}

bool MenuSelector::Update(const InputManager& input, const int count)
{
	if (count <= 0)
	{
		return false;
	}

	// スティックは上がプラスなので、符号を逆にして上を -1（番号が減る向き）にそろえる
	const int stickDirection = -ToStickDirection(input.GetMove().y);
	const bool isStickMoved = stickDirection != 0 && stickDirection != m_lastStickDirection;
	m_lastStickDirection = stickDirection;

	int move = 0;
	if (input.IsTrigger(EnInputAction::MenuUp) || (isStickMoved && stickDirection < 0))
	{
		move = -1;
	}
	else if (input.IsTrigger(EnInputAction::MenuDown) || (isStickMoved && stickDirection > 0))
	{
		move = 1;
	}

	if (move == 0)
	{
		return false;
	}

	// 端まで行ったら反対の端へ回る（+ count してから割るのは、-1 のときもマイナスにしないため）
	m_index = (m_index + move + count) % count;
	return true;
}
