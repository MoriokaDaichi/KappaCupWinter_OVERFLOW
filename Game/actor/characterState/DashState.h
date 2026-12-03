#pragma once
#include "actor/characterState/BattleCharacterState.h"

class BattleCharacter;

/**
 * 突撃（巨大ファイアウォールの突破の演出。企画書の表紙の「肩から突っ込む瞬間」）
 * 命令の向き（BreachController の前）から少し上へ、まっすぐ一定の速さで飛ぶ。重力はかけない
 * 体は進む向きに寝かせる（体の上を進む向きへ向ける）。アニメーションは腕を上げたスイングを使い、腕が前へ伸びて見える
 * FirewallBreach が ChangeState で入れる。切り替え表に行はないので、弾き返されて Stun になるまで続く
 */
class DashState : public BattleCharacterState
{
public:
	explicit DashState(BattleCharacter* owner) : BattleCharacterState(owner) {}

	/** 速さを決める（入った瞬間の目指す速さ。遅すぎるときは player.json の dash.minSpeed） */
	void Enter() override;
	/** 向きを決めて、一定の速さで飛ばし、体を寝かせる */
	void Update() override;

private:

	float m_speed = 0.0f;							///< 飛ぶ速さ（入った瞬間に決めて、変えない）
	Vector3 m_direction = Vector3::Front;			///< 飛ぶ向き（長さ 1）。命令の向きがないフレームは前の向きのまま
};
