#pragma once
#include "speed/SpeedSystem.h"

/**
 * 速さの炎（メーターの炎と軌跡の炎）の強さを決める。両方で同じ値を使うために、ここにまとめる
 * Lv3 の手前から出始め、Lv5 で振り切ったときに 1。OVERDRIVE 中はいつも 1
 */
namespace nsSpeedFlame
{
	static constexpr float START_LEVEL = 2.5f;		///< 炎が出始める「Lv ＋ 針の割合」（Lv2 の針が半分のところ）
	static constexpr float FULL_LEVEL = 6.0f;		///< 炎がいちばん強くなる「Lv ＋ 針の割合」（Lv5 を振り切ったところ）
	static constexpr float FOLLOW_RATE = 4.0f;		///< 炎の強さが目標へ近づく速さ（1 秒あたりに差を縮める割合。急に出たり消えたりしないように）
	static constexpr float HIDE_STRENGTH = 0.01f;		///< 炎の強さがこれより小さいと描かない

	/** 今の速さから、炎の強さの目標（0〜1）を返す */
	inline float CalcTarget(const SpeedSystem& speed)
	{
		if (speed.IsOverdrive())
		{
			return 1.0f;
		}
		const float level = static_cast<float>(speed.GetLevel()) + speed.GetLevelRate();
		const float rate = (level - START_LEVEL) / (FULL_LEVEL - START_LEVEL);
		return min(max(rate, 0.0f), 1.0f);
	}

	/** 今の強さ current を、目標へ少し近づけた値を返す（毎フレーム呼ぶ） */
	inline float Follow(const float current, const SpeedSystem& speed, const float dt)
	{
		const float lerpRate = min(FOLLOW_RATE * dt, 1.0f);
		return current + (CalcTarget(speed) - current) * lerpRate;
	}
}
