#pragma once
#include "speed/SpeedSystem.h"
#include "param/GameParam.h"

/**
 * 速さの炎（メーターの炎と軌跡の炎）の強さを決める。両方で同じ値を使うために、ここにまとめる
 * effect.json の speedFlame.startLevel から出始め、fullLevel で 1。OVERDRIVE 中はいつも 1
 */
namespace nsSpeedFlame
{
	static constexpr float HIDE_STRENGTH = 0.01f;		///< 炎の強さがこれより小さいと描かない

	/** 今の速さから、炎の強さの目標（0〜1）を返す */
	inline float CalcTarget(const SpeedSystem& speed)
	{
		if (speed.IsOverdrive())
		{
			return 1.0f;
		}
		const EffectParam::SpeedFlame& param = nsGameParam::Get().effect.speedFlame;
		const float level = static_cast<float>(speed.GetLevel()) + speed.GetLevelRate();
		const float rate = (level - param.startLevel) / (param.fullLevel - param.startLevel);
		return min(max(rate, 0.0f), 1.0f);
	}

	/** 今の強さ current を、目標へ少し近づけた値を返す（毎フレーム呼ぶ） */
	inline float Follow(const float current, const SpeedSystem& speed, const float dt)
	{
		const float lerpRate = min(nsGameParam::Get().effect.speedFlame.followRate * dt, 1.0f);
		return current + (CalcTarget(speed) - current) * lerpRate;
	}
}
