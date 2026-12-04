#include "stdafx.h"
#include "settings/GameSettings.h"

#include <fstream>

#define JSON_DIAGNOSTICS 1
#include "thirdParty/nlohmann/json.hpp"

// JSON → 構造体の対応。_WITH_DEFAULT なので、書いていないキーは初期値のまま（調整値と違って止めない）
// 古い版の settings.json に、後から足した項目がなくても読めるようにするため
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(GameSettings, bgmVolume, seVolume, cameraSpeedX, cameraSpeedY, isInvertY, effectStrength, deadZone)

namespace
{
	/**
	 * 保存するファイル。exe を動かすフォルダ（Game/）に置く。遊ぶ人ごとの値なので Git には入れない（.gitignore）
	 * Assets/param の調整値と同じ場所にしないのは、開発者の値をゲームが上書きしないようにするため
	 */
	const char* const SETTINGS_FILE = "settings.json";

	GameSettings s_settings;		///< 今の値
	bool s_isLoaded = false;		///< 読んだか（2 回目の Load で読み直さないため）

	/** value を lo〜hi に収める（C++14 なので std::clamp は使えない） */
	int Clamp(const int value, const int lo, const int hi)
	{
		return max(lo, min(value, hi));
	}

	/** 範囲の外の値を範囲に収める（ファイルを手で書き換えられたときと、Set で渡されたとき） */
	GameSettings Limit(const GameSettings& in)
	{
		GameSettings out = in;
		out.bgmVolume = Clamp(in.bgmVolume, 0, nsSettings::VOLUME_MAX);
		out.seVolume = Clamp(in.seVolume, 0, nsSettings::VOLUME_MAX);
		out.cameraSpeedX = Clamp(in.cameraSpeedX, nsSettings::CAMERA_SPEED_MIN, nsSettings::CAMERA_SPEED_MAX);
		out.cameraSpeedY = Clamp(in.cameraSpeedY, nsSettings::CAMERA_SPEED_MIN, nsSettings::CAMERA_SPEED_MAX);
		out.isInvertY = Clamp(in.isInvertY, 0, 1);
		out.effectStrength = Clamp(in.effectStrength, 0, nsSettings::EFFECT_MAX);
		out.deadZone = Clamp(in.deadZone, nsSettings::DEAD_ZONE_MIN, nsSettings::DEAD_ZONE_MAX);
		return out;
	}
}

namespace nsSettings
{
	void Load()
	{
		if (s_isLoaded)
		{
			return;
		}
		s_isLoaded = true;

		std::ifstream file(SETTINGS_FILE);
		// 初めて起動したときはファイルがない。初期値のまま
		if (!file)
		{
			return;
		}

		try
		{
			GameSettings loaded;
			nlohmann::json::parse(file).get_to(loaded);
			s_settings = Limit(loaded);
		}
		// 壊れていたら初期値で遊べるようにする（遊ぶ人の手元のファイルなので、起動できなくなるほうが困る）
		catch (const nlohmann::json::exception&)
		{
			s_settings = GameSettings();
		}
	}

	void Save()
	{
		std::ofstream file(SETTINGS_FILE);
		if (!file)
		{
			return;
		}
		const nlohmann::json json = s_settings;
		// 2 は字下げの幅（手で開いたときに読みやすいように）
		file << json.dump(2);
	}

	const GameSettings& Get()
	{
		return s_settings;
	}

	void Set(const GameSettings& settings)
	{
		s_settings = Limit(settings);
	}

	float GetBgmRate()
	{
		return static_cast<float>(s_settings.bgmVolume) / VOLUME_MAX;
	}

	float GetSeRate()
	{
		return static_cast<float>(s_settings.seVolume) / VOLUME_MAX;
	}

	float GetCameraSpeedRateX()
	{
		return static_cast<float>(s_settings.cameraSpeedX) / CAMERA_SPEED_UNIT;
	}

	float GetCameraSpeedRateY()
	{
		const float sign = (s_settings.isInvertY != 0) ? -1.0f : 1.0f;
		return sign * static_cast<float>(s_settings.cameraSpeedY) / CAMERA_SPEED_UNIT;
	}

	float GetEffectRate()
	{
		return static_cast<float>(s_settings.effectStrength) / EFFECT_MAX;
	}

	float GetDeadZone()
	{
		// % を 0〜1 にする
		return s_settings.deadZone / 100.0f;
	}
}
