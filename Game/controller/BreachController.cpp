#include "stdafx.h"
#include "controller/BreachController.h"

#include "actor/BattleCharacter.h"

void BreachController::MakeCommand(CharacterCommand& command)
{
	command = CharacterCommand();

	// スイングの途中で演出に入ったときに、ぶら下がったままにならないように、いつも「離した」にする
	// （GrappleRelease はスイングの行にしかないので、ほかの State では何も起きない）
	command.grappleRelease = true;

	if (m_owner != nullptr)
	{
		command.aimOrigin = m_owner->GetChestPosition();
	}
	command.aimDirection = Vector3::Front;

	if (m_isRunning)
	{
		command.moveDir = Vector3::Front;
	}
}
