#include "stdafx.h"
#include "sound/GameSound.h"

#include "param/GameParam.h"
#include "settings/GameSettings.h"
#include <array>

namespace
{
	constexpr int SOUND_NUM = static_cast<int>(EnSound::Num);		///< 音の種類の数

	/** EnSound と同じ順番に並べたファイル名 */
	const char* const SOUND_FILES[] =
	{
		"Assets/sound/bgm.wav",
		"Assets/sound/run.wav",
		"Assets/sound/jump.wav",
		"Assets/sound/shoot.wav",
		"Assets/sound/hit.wav",
		"Assets/sound/defeat.wav",
		"Assets/sound/explosion.wav",
		"Assets/sound/damage.wav",
		"Assets/sound/firewall_break.wav",
		"Assets/sound/grapple_shoot.wav",
		"Assets/sound/grapple_hook.wav",
		"Assets/sound/swing.wav",
		"Assets/sound/dash_pad.wav",
		"Assets/sound/fence_shock.wav",
		"Assets/sound/laser_hit.wav",
		"Assets/sound/bgm_lv1.wav",
		"Assets/sound/bgm_lv3.wav",
		"Assets/sound/title_bgm.wav",
		"Assets/sound/result_bgm.wav",
		"Assets/sound/level_up.wav",
		"Assets/sound/level_down.wav",
		"Assets/sound/overdrive_start.wav",
		"Assets/sound/overdrive_loop.wav",
		"Assets/sound/signal_lost.wav",
		"Assets/sound/title_dive.wav",
		"Assets/sound/ui_cursor.wav",
		"Assets/sound/ui_decide.wav",
		"Assets/sound/ui_cancel.wav",
		"Assets/sound/pause_open.wav",
		"Assets/sound/result_count.wav",
		"Assets/sound/result_rank.wav",
		"Assets/sound/lock_on.wav",
		"Assets/sound/enemy_charge.wav",
		"Assets/sound/laser_hum.wav",
		"Assets/sound/goal.wav",
		"Assets/sound/opening.wav"
	};
	static_assert(ARRAYSIZE(SOUND_FILES) == SOUND_NUM, "SOUND_FILES の数が EnSound と合っていません");

	/** EnSound と同じ順番に並べた、sound.json の音量 */
	float SoundParam::* const SOUND_VOLUMES[] =
	{
		&SoundParam::bgm,
		&SoundParam::run,
		&SoundParam::jump,
		&SoundParam::shoot,
		&SoundParam::hit,
		&SoundParam::defeat,
		&SoundParam::explosion,
		&SoundParam::damage,
		&SoundParam::firewallBreak,
		&SoundParam::grappleShoot,
		&SoundParam::grappleHook,
		&SoundParam::swing,
		&SoundParam::dashPad,
		&SoundParam::fenceShock,
		&SoundParam::laserHit,
		&SoundParam::bgmLv1,
		&SoundParam::bgmLv3,
		&SoundParam::titleBgm,
		&SoundParam::resultBgm,
		&SoundParam::levelUp,
		&SoundParam::levelDown,
		&SoundParam::overdriveStart,
		&SoundParam::overdriveLoop,
		&SoundParam::signalLost,
		&SoundParam::titleDive,
		&SoundParam::uiCursor,
		&SoundParam::uiDecide,
		&SoundParam::uiCancel,
		&SoundParam::pauseOpen,
		&SoundParam::resultCount,
		&SoundParam::resultRank,
		&SoundParam::lockOn,
		&SoundParam::enemyCharge,
		&SoundParam::laserHum,
		&SoundParam::goal,
		&SoundParam::opening
	};
	static_assert(ARRAYSIZE(SOUND_VOLUMES) == SOUND_NUM, "SOUND_VOLUMES の数が EnSound と合っていません");

	/** BGM か（音量の設定で BGM と効果音を分けるため）。ここにないものは効果音 */
	const EnSound BGM_SOUNDS[] = { EnSound::Bgm, EnSound::BgmLv1, EnSound::BgmLv3, EnSound::TitleBgm, EnSound::ResultBgm };

	std::array<bool, SOUND_NUM> s_isLoaded = {};		///< 読めたか（読めなかった音は鳴らさない。エンジンは読めなかった音を鳴らそうとすると止まるため）
	std::array<SoundSource*, SOUND_NUM> s_loops = {};	///< 鳴らしているくり返す音（自分で消えないので持っておく）
	std::array<float, SOUND_NUM> s_loopRates = {};		///< くり返す音に最後に渡された音量の割合（設定を変えたときに掛け直すため）

	/** 設定の音量（BGM か効果音か）の割合 */
	float GetSettingRate(const EnSound id)
	{
		for (const EnSound bgm : BGM_SOUNDS)
		{
			if (bgm == id)
			{
				return nsSettings::GetBgmRate();
			}
		}
		return nsSettings::GetSeRate();
	}

	/** sound.json の音量 × 設定の音量 × volumeRate */
	float CalcVolume(const EnSound id, const float volumeRate)
	{
		const int number = static_cast<int>(id);
		return nsGameParam::Get().sound.*SOUND_VOLUMES[number] * GetSettingRate(id) * volumeRate;
	}

	/** 音を 1 つ作って鳴らす。読めなかった音なら nullptr */
	SoundSource* Start(const EnSound id, const bool isLoop)
	{
		const int number = static_cast<int>(id);
		if (!s_isLoaded[number])
		{
			return nullptr;
		}

		SoundSource* source = NewGO<SoundSource>(0);
		source->Init(number);
		source->SetVolume(CalcVolume(id, 1.0f));
		source->Play(isLoop);
		return source;
	}
}

namespace nsSound
{
	void Load()
	{
		for (int i = 0; i < SOUND_NUM; i++)
		{
			g_soundEngine->ResistWaveFileBank(i, SOUND_FILES[i]);
			s_isLoaded[i] = g_soundEngine->GetWaveFileBank().FindWaveFile(i) != nullptr;
		}
	}

	void Play(const EnSound id)
	{
		Start(id, false);
	}

	void SetLoop(const EnSound id, const bool isPlaying, const float volumeRate, const float pitchRate)
	{
		const int number = static_cast<int>(id);
		SoundSource*& source = s_loops[number];
		if (isPlaying && source == nullptr)
		{
			source = Start(id, true);
		}

		if (isPlaying && source != nullptr)
		{
			s_loopRates[number] = volumeRate;
			source->SetVolume(CalcVolume(id, volumeRate));
			source->SetFrequencyRatio(pitchRate);
		}
		else if (!isPlaying && source != nullptr)
		{
			source->Stop();
			DeleteGO(source);
			source = nullptr;
		}
	}

	void RefreshVolumes()
	{
		for (int i = 0; i < SOUND_NUM; i++)
		{
			if (s_loops[i] != nullptr)
			{
				s_loops[i]->SetVolume(CalcVolume(static_cast<EnSound>(i), s_loopRates[i]));
			}
		}
	}

	void StopAllLoops()
	{
		for (int i = 0; i < SOUND_NUM; i++)
		{
			SetLoop(static_cast<EnSound>(i), false);
		}
	}
}
