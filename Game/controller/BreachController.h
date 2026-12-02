#pragma once
#include "controller/IController.h"

class BattleCharacter;

/**
 * 巨大ファイアウォールの突破の演出の間だけ、プレイヤーに渡すコマンドを作る（入力は見ない）
 * 前（+Z）への命令を出す（DashState がこの向きから少し上へ突撃する）。弾き返された後は、止まらせる（SetRunning(false)）
 * PlayerController と差し替えて使う（差し替えるのは FirewallBreach）
 */
class BreachController : public IController
{
public:
	/** 前へ走るコマンドを作る。走らないときは、何もしないコマンドにする */
	void MakeCommand(CharacterCommand& command) override;
	/** コマンドを作る本人を設定する（狙いの始点に胸の位置を使うだけ） */
	void SetOwner(const BattleCharacter* owner) { m_owner = owner; }
	/** 前へ走らせるか（弾き返されたら false にして、壁へ走り直さないようにする） */
	void SetRunning(const bool isRunning) { m_isRunning = isRunning; }

private:
	const BattleCharacter* m_owner = nullptr;	///< コマンドを作る本人（借りているだけ）
	bool m_isRunning = true;					///< 前へ走らせるか
};
