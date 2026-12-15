/*!
*@brief	パッド。
*/
#include "k2EngineLowPreCompile.h"
#include "GamePadVibration.h"


namespace nsK2EngineLow {
	void GamePadVibration::Init(int padNo, float durationSec, float normalizedPower)
	{
		m_padNo = padNo;
		GamePad::SetRumble(padNo, normalizedPower, durationSec);
		m_durationSec = durationSec;
	}
	bool GamePadVibration::Start()
	{
		return true;
	}
	void GamePadVibration::Update()
	{
		m_timerSec += g_gameTime->GetFrameDeltaTime();
		if (m_timerSec > m_durationSec) {
			// 終わり。
			GamePad::SetRumble(m_padNo, 0.0f, 0.0f);
			DeleteGO(this);
		}
	}
}
