#include "stdafx.h"
#include "param/GameParam.h"

#include "actor/characterState/CharacterStateId.h"
#include "actor/characterState/StateTransition.h"
#include "actor/CharacterAnimation.h"
#include <fstream>
#include <string>
#include <algorithm>

// キーが足りないときのエラーに「どのグループの」キーかも出す（例: (/swing) key 'maxSpeed' not found）
#define JSON_DIAGNOSTICS 1
#include "thirdParty/nlohmann/json.hpp"

// JSON → 構造体の対応。at() で読むので、キーがなければ例外になる（既定値で黙って動かない）
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Body, radius, height, chestHeight, tiltLerpRate, modelScale, hitRadius, hitHeight)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Move, groundAccel, groundDecel, airControl)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Jump, speed, maxCount)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::WallRun, checkLength, normalYLimit, speed, minSpeed, gravityScale,
	stickSpeed, maxTime, jumpSpeedUp, jumpSpeedOut, reattachTime, tiltAngle)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Lock, maxDistance, maxAngle, angleWeight, distanceWeight, keepBonus)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Swing, wireShootSpeed, startLift, pullRate, reelSpeed, minRopeLength,
	reelEase, pumpAccel, faceMinSpeed, maxSpeed, releaseBoost, releaseLift, releaseMinSpeed)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Animation::Clip, anim, file, loop)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Animation, clips, fastFallSpeed, landMinSpeed)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Hands, left, right, rightMiddle)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Health, maxHp, killBoost)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Turret, model, height, pivotHeight, muzzleHeight, muzzleForward, maxPitch)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Shooter, detectRange, aimTime, cooldownTime, leadRate)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Fly, speed, accel)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Outline, color, width)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CameraParam, distance, targetHeight, rotateSpeedX, rotateSpeedY, pitchMin, pitchMax,
	viewAngleNormal, viewAngleMax, viewAngleLerpRate, maxSpeedForFov, collisionRadius, nearClip, farClip, shoulderOffset,
	levelUpViewAngleKick, levelUpKickTime, pivotFollowRate, swingPivotFollowRate, pivotMaxLag, speedPullBack,
	wallRunRollAngle, wallRunRollRate, shoulderSwapTime, defeatViewAngleKick, defeatKickTime,
	levelDownViewAngleKick, levelDownKickTime, breachSideDistance, breachHeight, breachTargetHeight, breachAhead,
	breachLookAhead, breachStopDistance, breachViewAngle)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(GravityParam, gravity, fallMultiplier, maxFallSpeed)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(AnchorParam, normalScale, lockedScale)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(GrappleWireParam, thicknessScale)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(GunParam::Level, shootInterval, damage, bulletSpeed, bulletScale, pierce, explosionRadius, lockCount,
	lockBoxWidth, lockBoxHeight)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(GunParam, range, bulletLifeTime, aimHoldTime, muzzleRight, muzzleForward, levels,
	lockDistance, lockTime, homingSpeed, homingTurnRate, lockShootInterval, splitDelay)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(EnemyBulletParam, speed, lifeTime, scale, damage)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(WarningLineParam, thickness, startThickness, growTime, brightness, pastTargetLength)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(TutorialParam::Message, z, text)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(TutorialParam, showTime, messages)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(SpeedParam, baseMin, baseMax, bonusMax, groundDecay, idleDecay, wallRunGain, levelUpSpeeds, maxSpeed, surgeSpeed, surgeDecay)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(EffectParam, hitScale, defeatScale, bulletScale, hitStopTime, hitShake)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(SoundParam, bgm, run, jump, shoot, hit, defeat, explosion, damage, firewallBreak, grappleShoot, grappleHook, swing, dashPad, fenceShock, laserHit,
	bgmLv1, bgmLv3, titleBgm, resultBgm, levelUp, levelDown, overdriveStart, overdriveLoop, signalLost, titleDive,
	uiCursor, uiDecide, uiCancel, pauseOpen, resultCount, resultRank, lockOn, enemyCharge, laserHum, goal)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(StageParam::Block, position, size)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(StageParam::WallPad, position, size, side)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(StageParam::Prop, model, position, scale, yaw)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(StageParam::Section, name, blocks, panels, anchors, towers, hazards, props, checkpoint, dashPads, wallPads, fences, lasers)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(StageParam, playerStart, giantFirewall, sections)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(DebugParam::WarpPoint, name, position)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(DebugParam, warpPoints)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(ResultParam, timeBest, timeWorst, timeWeight, rankS, rankA, rankB)

namespace
{
	/** 一覧に name があるかを調べる */
	bool Contains(const std::vector<std::string>& list, const char* name)
	{
		return std::find(list.begin(), list.end(), name) != list.end();
	}
}

/** 切り替え表の 1 行を読む。"do" は C++ の予約語なのでマクロが使えず、手で書く（書かなければ、やることなし） */
void from_json(const nlohmann::json& j, CharacterParam::Transition& transition)
{
	j.at("from").get_to(transition.from);
	j.at("when").get_to(transition.when);
	j.at("to").get_to(transition.to);

	transition.actions.clear();
	if (j.contains("do"))
	{
		j.at("do").get_to(transition.actions);
	}
}

/**
 * キャラの JSON を読む
 * wallRun・lock・swing は、使うキャラ（states・abilities に書いたもの）だけ必ず読む
 * animation・hands は見た目なので、書いたキャラだけが持つ（書かなければ、アニメーションなし・手の骨なし）
 * health も書いたキャラだけが持つ（書かなければ、弾が当たらない）
 * turret も書いたキャラだけが持つ（書かなければ、砲身なし）
 * shooter も書いたキャラだけが持つ（書かなければ、撃たない）
 * outline も書いたキャラだけが持つ（書かなければ、輪郭線なし）
 * 知らないキー（つづりの間違い）があれば止める（書かなくてもいいキーを打ち間違えると、黙って無視されてしまうため）
 */
void from_json(const nlohmann::json& j, CharacterParam& param)
{
	static const std::array<const char*, 17> KNOWN_KEYS = {
		"model", "abilities", "states", "transitions", "body", "move", "jump",
		"wallRun", "lock", "swing", "animation", "hands", "health", "turret", "shooter", "fly", "outline"
	};
	for (auto it = j.begin(); it != j.end(); ++it)
	{
		if (std::find(KNOWN_KEYS.begin(), KNOWN_KEYS.end(), it.key()) == KNOWN_KEYS.end())
		{
			throw std::runtime_error("unknown key: " + it.key());
		}
	}

	j.at("model").get_to(param.model);
	j.at("abilities").get_to(param.abilities);
	j.at("states").get_to(param.states);
	j.at("transitions").get_to(param.transitions);
	j.at("body").get_to(param.body);
	j.at("move").get_to(param.move);
	j.at("jump").get_to(param.jump);

	param.hasAnimation = j.contains("animation");
	if (param.hasAnimation)
	{
		j.at("animation").get_to(param.animation);
	}

	param.hasHands = j.contains("hands");
	if (param.hasHands)
	{
		j.at("hands").get_to(param.hands);
	}

	param.hasHealth = j.contains("health");
	if (param.hasHealth)
	{
		j.at("health").get_to(param.health);
	}

	param.hasTurret = j.contains("turret");
	if (param.hasTurret)
	{
		j.at("turret").get_to(param.turret);
	}

	param.hasShooter = j.contains("shooter");
	if (param.hasShooter)
	{
		j.at("shooter").get_to(param.shooter);
	}

	param.hasOutline = j.contains("outline");
	if (param.hasOutline)
	{
		j.at("outline").get_to(param.outline);
	}

	if (Contains(param.states, "WallRun"))
	{
		j.at("wallRun").get_to(param.wallRun);
	}

	if (Contains(param.abilities, "Grapple"))
	{
		j.at("lock").get_to(param.lock);
	}

	if (Contains(param.states, "Swing"))
	{
		j.at("swing").get_to(param.swing);
	}

	if (Contains(param.states, "Fly"))
	{
		j.at("fly").get_to(param.fly);
	}
}

/** 敵を出す場所 1 つを読む。patrolTo は書いた場所だけが持つので、マクロ（全部のキーが要る）が使えず、手で書く */
void from_json(const nlohmann::json& j, SpawnParam::Point& point)
{
	j.at("chara").get_to(point.chara);
	j.at("position").get_to(point.position);
	j.at("respawnTime").get_to(point.respawnTime);
	j.at("respawnRadius").get_to(point.respawnRadius);

	point.hasPatrol = j.contains("patrolTo");
	if (point.hasPatrol)
	{
		j.at("patrolTo").get_to(point.patrolTo);
	}
}

/** spawn.json を読む。Point を読む関数のすぐ後ろに並べて、読み方を 1 か所で見られるようにする */
void from_json(const nlohmann::json& j, SpawnParam& param)
{
	j.at("points").get_to(param.points);
}

namespace
{
	GameParam s_param;		///< 読んだ値。Get で返す
	int s_reloadCount = 0;	///< 読み直しに成功した回数。GetReloadCount で返す

	const char* const SOUND_PATH = "Assets/param/sound.json";	///< 音量のファイル（ほかの JSON とは別に読む）

	/** 能力の名前が知っているものかを調べる。知らない名前なら、ファイル名つきで例外を投げる */
	void CheckAbilities(const char* path, const CharacterParam& param)
	{
		static const std::array<const char*, 4> KNOWN_ABILITIES = { "Grapple", "Gun", "EnemyGun", "Anchor" };

		for (const std::string& name : param.abilities)
		{
			if (std::find(KNOWN_ABILITIES.begin(), KNOWN_ABILITIES.end(), name) == KNOWN_ABILITIES.end())
			{
				throw std::runtime_error(std::string(path) + "\nunknown ability: " + name);
			}
		}
	}

	/**
	 * ステートの一覧が正しいか調べる
	 * （知らない名前・Idle がない・Swing なのに Grapple がない）
	 * だめならファイル名付きで例外を投げる
	 */
	void CheckStates(const char* path, const CharacterParam& param)
	{
		// 知らない名前がないか
		for (const std::string& name : param.states)
		{
			EnCharacterState id = EnCharacterState::Num;
			if (!ToCharacterState(name, id))
			{
				throw std::runtime_error(std::string(path) + "\nunknown state: " + name);
			}
		}

		// "Idle" があるか
		if (!Contains(param.states, "Idle"))
		{
			throw std::runtime_error(std::string(path) + "\nstates needs \"Idle\"");
		}

		// "Swing" があるなら "Grapple" もあるか
		if (Contains(param.states, "Swing") && !Contains(param.abilities, "Grapple"))
		{
			throw std::runtime_error(std::string(path) + "\n\"Swing\" needs ability \"Grapple\"");
		}
	}

	/**
	 * 切り替え表が正しいか調べる。だめならファイル名と何行目かを付けて例外を投げる
	 * ・from は states にある State か "Any"、to は states にある State
	 * ・when は 1 つ以上で、知っている条件。その State でしか判定できない条件（Hooked など）は、その State の行だけ
	 * ・WallFound・WallLost は壁走りの値を使うので、states に WallRun が要る
	 * ・do は知っている動作。その State でしかできない動作（WallJump など）は、その State の行だけ
	 */
	void CheckTransitions(const char* path, const CharacterParam& param)
	{
		for (int row = 0; row < static_cast<int>(param.transitions.size()); row++)
		{
			const CharacterParam::Transition& transition = param.transitions[row];
			const std::string where = std::string(path) + "\ntransitions[" + std::to_string(row) + "]: ";

			const bool isFromAny = transition.from == ANY_STATE_NAME;
			EnCharacterState from = EnCharacterState::Num;
			if (!isFromAny && !ToCharacterState(transition.from, from))
			{
				throw std::runtime_error(where + "unknown from: " + transition.from);
			}
			if (!isFromAny && !Contains(param.states, transition.from.c_str()))
			{
				throw std::runtime_error(where + "from \"" + transition.from + "\" is not in states");
			}

			EnCharacterState to = EnCharacterState::Num;
			if (!ToCharacterState(transition.to, to))
			{
				throw std::runtime_error(where + "unknown to: " + transition.to);
			}
			if (!Contains(param.states, transition.to.c_str()))
			{
				throw std::runtime_error(where + "to \"" + transition.to + "\" is not in states");
			}

			if (transition.when.empty())
			{
				throw std::runtime_error(where + "when is empty");
			}
			for (const std::string& name : transition.when)
			{
				EnCondition condition = EnCondition::Num;
				if (!ToCondition(name, condition))
				{
					throw std::runtime_error(where + "unknown condition: " + name);
				}

				const EnCharacterState onlyFrom = CONDITION_ONLY_FROM[static_cast<int>(condition)];
				if (onlyFrom != EnCharacterState::Num && (isFromAny || from != onlyFrom))
				{
					throw std::runtime_error(where + "condition \"" + name + "\" can be used only from " + STATE_NAMES[static_cast<int>(onlyFrom)]);
				}

				const bool usesWallRun = condition == EnCondition::WallFound || condition == EnCondition::WallLost;
				if (usesWallRun && !Contains(param.states, "WallRun"))
				{
					throw std::runtime_error(where + "condition \"" + name + "\" needs state \"WallRun\"");
				}
			}

			for (const std::string& name : transition.actions)
			{
				EnTransitionAction action = EnTransitionAction::Num;
				if (!ToTransitionAction(name, action))
				{
					throw std::runtime_error(where + "unknown action: " + name);
				}

				const EnCharacterState onlyFrom = ACTION_ONLY_FROM[static_cast<int>(action)];
				if (onlyFrom != EnCharacterState::Num && (isFromAny || from != onlyFrom))
				{
					throw std::runtime_error(where + "action \"" + name + "\" can be used only from " + STATE_NAMES[static_cast<int>(onlyFrom)]);
				}
			}
		}
	}

	/** アニメーションの一覧が正しいか調べる（知らない名前・同じ名前が 2 回・足りない名前）。だめならファイル名付きで例外を投げる */
	void CheckAnimation(const char* path, const CharacterParam& param)
	{
		if (!param.hasAnimation)
		{
			return;
		}

		std::array<bool, static_cast<int>(EnCharacterAnim::Num)> isWritten = {};
		for (const CharacterParam::Animation::Clip& clip : param.animation.clips)
		{
			EnCharacterAnim anim = EnCharacterAnim::Num;
			if (!ToCharacterAnim(clip.anim, anim))
			{
				throw std::runtime_error(std::string(path) + "\nunknown anim: " + clip.anim);
			}

			bool& written = isWritten[static_cast<int>(anim)];
			if (written)
			{
				throw std::runtime_error(std::string(path) + "\nanim \"" + clip.anim + "\" is written twice");
			}
			written = true;
		}

		for (int i = 0; i < static_cast<int>(EnCharacterAnim::Num); i++)
		{
			if (!isWritten[i])
			{
				throw std::runtime_error(std::string(path) + "\nanimation needs anim \"" + ANIM_NAMES[i] + "\"");
			}
		}
	}

	/** キャラ 1 人分の中身を調べる（能力 → State → 切り替え表 → アニメーションの順。後のものほど前のものを使う） */
	void CheckCharacter(const char* path, const CharacterParam& param)
	{
		CheckAbilities(path, param);
		CheckStates(path, param);
		CheckTransitions(path, param);
		CheckAnimation(path, param);
	}

	/** chara の名前から、param の中の敵の設定を返す。知らない名前なら nullptr */
	const CharacterParam* FindEnemyIn(const GameParam& param, const std::string& name)
	{
		if (name == "Aegis")
		{
			return &param.enemyAegis;
		}
		if (name == "Firewall")
		{
			return &param.enemyFirewall;
		}
		if (name == "Crawler")
		{
			return &param.enemyCrawler;
		}
		return nullptr;
	}

	/** 敵を出す場所が正しいか調べる（知らない敵・体力がない敵）。だめなら例外を投げる */
	void CheckSpawn(const GameParam& param)
	{
		for (const SpawnParam::Point& point : param.spawn.points)
		{
			const CharacterParam* enemy = FindEnemyIn(param, point.chara);
			if (enemy == nullptr)
			{
				throw std::runtime_error("Assets/param/spawn.json\nunknown chara: " + point.chara);
			}
			if (!enemy->hasHealth)
			{
				throw std::runtime_error("Assets/param/spawn.json\nchara \"" + point.chara + "\" needs health");
			}
		}
	}

	/** ステージの値が正しいか調べる（箱の数が多すぎる・大きさが 0 以下）。だめなら例外を投げる */
	void CheckStage(const StageParam& stage)
	{
		int blockCount = 0;
		int towerCount = 0;
		int hazardCount = 0;
		std::array<int, StageParam::PROP_TYPE_COUNT> propCounts = {};
		for (const StageParam::Section& section : stage.sections)
		{
			blockCount += static_cast<int>(section.panels.size());
			towerCount += static_cast<int>(section.towers.size());
			hazardCount += static_cast<int>(section.hazards.size());

			for (const StageParam::Prop& prop : section.props)
			{
				const int type = StageParam::FindPropType(prop.model);
				if (type == StageParam::INVALID_PROP_TYPE)
				{
					throw std::runtime_error("Assets/param/stage.json\nunknown prop model: " + prop.model);
				}
				propCounts[type]++;
				if (propCounts[type] > StageParam::MAX_PROP)
				{
					throw std::runtime_error("Assets/param/stage.json\ntoo many props: " + prop.model);
				}
			}

			for (const StageParam::Block& block : section.blocks)
			{
				if (block.size[0] <= 0.0f || block.size[1] <= 0.0f || block.size[2] <= 0.0f)
				{
					throw std::runtime_error("Assets/param/stage.json\nsize must be positive: " + section.name);
				}
				blockCount++;
			}

			// side を書き間違えると、板が判定の箱の中に浮いて描かれる
			for (const StageParam::WallPad& pad : section.wallPads)
			{
				if (pad.side != 1 && pad.side != -1)
				{
					throw std::runtime_error("Assets/param/stage.json\nwallPads side must be 1 or -1: " + section.name);
				}
			}
		}

		if (blockCount > StageParam::MAX_BLOCK)
		{
			throw std::runtime_error("Assets/param/stage.json\ntoo many blocks");
		}

		if (towerCount > StageParam::MAX_TOWER || hazardCount > StageParam::MAX_HAZARD)
		{
			throw std::runtime_error("Assets/param/stage.json\ntoo many towers or hazards");
		}
	}

	/** 案内の文字が長すぎないか（長い分は表示されない）と、z の小さい順に並んでいるか（表示する側が前から順に見るため）を確かめる */
	void CheckTutorial(const TutorialParam& tutorial)
	{
		float prevZ = -FLT_MAX;
		for (const TutorialParam::Message& message : tutorial.messages)
		{
			// UTF-8 のバイトの数ではなく、文字の数（UTF-16 の数）で数える
			const int length = MultiByteToWideChar(CP_UTF8, 0, message.text.c_str(), static_cast<int>(message.text.size()), nullptr, 0);
			if (length > TutorialParam::MAX_TEXT_LENGTH)
			{
				throw std::runtime_error("Assets/param/tutorial.json\ntext is too long: " + message.text);
			}
			if (message.z < prevZ)
			{
				throw std::runtime_error("Assets/param/tutorial.json\nmessages must be sorted by z: " + message.text);
			}
			prevZ = message.z;
		}
	}

	/** path の JSON を読んで out に入れる。失敗したら、ファイル名を付けた例外を投げる */
	template <class T>
	void ReadFile(const char* path, T& out)
	{
		std::ifstream file(path);
		if (!file)
		{
			throw std::runtime_error(std::string(path) + "\nfile not found");
		}

		try
		{
			nlohmann::json::parse(file).get_to(out);
		}
		catch (const nlohmann::json::exception& e)
		{
			throw std::runtime_error(std::string(path) + "\n" + e.what());
		}
		// from_json の中で投げた、知らないキーのエラー
		catch (const std::runtime_error& e)
		{
			throw std::runtime_error(std::string(path) + "\n" + e.what());
		}
	}

	/** すべてのファイルを out に読む */
	void ReadAll(GameParam& out)
	{
		ReadFile("Assets/param/chara/player.json", out.player);
		ReadFile("Assets/param/chara/enemy_aegis.json", out.enemyAegis);
		ReadFile("Assets/param/chara/enemy_firewall.json", out.enemyFirewall);
		ReadFile("Assets/param/chara/enemy_crawler.json", out.enemyCrawler);
		ReadFile("Assets/param/spawn.json", out.spawn);
		ReadFile("Assets/param/stage.json", out.stage);
		ReadFile("Assets/param/effect.json", out.effect);
		// sound.json はここでは読まない。タイトルが Start で先に読む（LoadSound）。ここは裏のスレッドで動くので、
		// 同じ値をタイトルが音を鳴らしながら読んでいる間に書き換えないようにするため
		ReadFile("Assets/param/camera.json", out.camera);
		ReadFile("Assets/param/gravity.json", out.gravity);
		ReadFile("Assets/param/anchor.json", out.anchor);
		ReadFile("Assets/param/grappleWire.json", out.grappleWire);
		ReadFile("Assets/param/gun.json", out.gun);
		ReadFile("Assets/param/enemy_bullet.json", out.enemyBullet);
		ReadFile("Assets/param/warning_line.json", out.warningLine);
		ReadFile("Assets/param/tutorial.json", out.tutorial);
		ReadFile("Assets/param/speed.json", out.speed);
		ReadFile("Assets/param/debug.json", out.debug);
		ReadFile("Assets/param/result.json", out.result);

		CheckCharacter("Assets/param/chara/player.json", out.player);
		CheckCharacter("Assets/param/chara/enemy_aegis.json", out.enemyAegis);
		CheckCharacter("Assets/param/chara/enemy_firewall.json", out.enemyFirewall);
		CheckCharacter("Assets/param/chara/enemy_crawler.json", out.enemyCrawler);
		CheckSpawn(out);
		CheckStage(out.stage);
		CheckTutorial(out.tutorial);

		const size_t speedLevelCount = out.speed.levelUpSpeeds.size() + 1;
		const size_t gunLevelCount = out.gun.levels.size();
		// 銃の Lv ごとの値は、速度の Lv の数だけ必要（足りないと配列の外を読む）
		if (speedLevelCount != gunLevelCount)
		{
			throw std::runtime_error("gun.json: levels count is wrong");
		}
	}
}

namespace nsGameParam
{
	void Load()
	{
		try
		{
			ReadAll(s_param);
		}
		catch (const std::runtime_error& e)
		{
			MessageBoxA(nullptr, e.what(), "GameParam: load failed", MB_OK | MB_ICONERROR);
			exit(EXIT_FAILURE);
		}
	}

	void LoadSound()
	{
		try
		{
			ReadFile(SOUND_PATH, s_param.sound);
		}
		catch (const std::runtime_error& e)
		{
			MessageBoxA(nullptr, e.what(), "GameParam: load failed", MB_OK | MB_ICONERROR);
			exit(EXIT_FAILURE);
		}
	}

	void Reload()
	{
		// 一度別の入れ物に読み、全部そろったときだけ入れ替える（途中で失敗しても前の値が壊れない）
		GameParam param;
		try
		{
			ReadAll(param);
			ReadFile(SOUND_PATH, param.sound);
		}
		catch (const std::runtime_error& e)
		{
			MessageBoxA(nullptr, e.what(), "GameParam: reload failed (keep old values)", MB_OK | MB_ICONWARNING);
			return;
		}
		s_param = param;
		s_reloadCount++;
	}

	const GameParam& Get()
	{
		return s_param;
	}

	int GetReloadCount()
	{
		return s_reloadCount;
	}

	const CharacterParam* FindEnemy(const std::string& name)
	{
		return FindEnemyIn(s_param, name);
	}
}
