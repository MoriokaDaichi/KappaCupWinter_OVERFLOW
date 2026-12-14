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

// 色や向きを、JSON の配列（[ x, y, z ] や [ r, g, b, a ]）からエンジンの Vector3・Vector4 へ読む
// エンジンの型なので NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE が使えず、nlohmann/json の決まった形（adl_serializer）で書く
namespace nlohmann
{
	template <>
	struct adl_serializer<Vector3>
	{
		static void from_json(const json& j, Vector3& v)
		{
			if (!j.is_array() || j.size() != 3)
			{
				throw std::runtime_error("Vector3 needs [ x, y, z ]");
			}
			v.Set(j.at(0).get<float>(), j.at(1).get<float>(), j.at(2).get<float>());
		}
		static void to_json(json& j, const Vector3& v)
		{
			j = json::array({ v.x, v.y, v.z });
		}
	};

	template <>
	struct adl_serializer<Vector4>
	{
		static void from_json(const json& j, Vector4& v)
		{
			if (!j.is_array() || j.size() != 4)
			{
				throw std::runtime_error("Vector4 needs [ r, g, b, a ]");
			}
			v.Set(j.at(0).get<float>(), j.at(1).get<float>(), j.at(2).get<float>(), j.at(3).get<float>());
		}
		static void to_json(json& j, const Vector4& v)
		{
			j = json::array({ v.x, v.y, v.z, v.w });
		}
	};
}

// JSON → 構造体の対応。at() で読むので、キーがなければ例外になる（既定値で黙って動かない）
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Body, radius, height, chestHeight, tiltLerpRate, modelScale, hitRadius, hitHeight)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Move, groundAccel, groundDecel, airControl)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Jump, speed, maxCount)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::WallRun, checkLength, normalYLimit, speed, minSpeed, gravityScale,
	stickSpeed, maxTime, jumpSpeedUp, jumpSpeedOut, reattachTime, tiltAngle)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Lock, maxDistance, maxAngle, angleWeight, distanceWeight, keepBonus)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Swing, wireShootSpeed, startLift, pullRate, reelSpeed, minRopeLength,
	reelEase, pumpAccel, faceMinSpeed, maxSpeed, releaseBoost, releaseLift, releaseMinSpeed, hookSoundLead,
	limitStartAngle, limitMaxAngle, limitRate, releaseMaxUpSpeed, releaseForwardRate)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Animation::Clip, anim, file, loop)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Animation::AimPose::PitchBone, bone, rate)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Animation::AimPose, file, time, rootBone, blendInTime, blendOutTime, pitchBones, maxPitch)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Animation, clips, aimPose, fastFallSpeed, landMinSpeed, interpolateTime)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Hands, left, right, rightMiddle)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Health, maxHp, killBoost)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Turret, model, height, pivotHeight, muzzleHeight, muzzleForward, maxPitch)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Shooter, detectRange, aimTime, cooldownTime, leadRate)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Fly, speed, accel)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Stun, time)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Dash, upAngle, minSpeed)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Ai, stopDistance, patrolArriveDistance)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CharacterParam::Outline, color, width)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(CameraParam, distance, targetHeight, rotateSpeedX, rotateSpeedY, pitchMin, pitchMax,
	viewAngleNormal, viewAngleMax, viewAngleLerpRate, maxSpeedForFov, collisionRadius, nearClip, farClip, shoulderOffset,
	levelUpViewAngleKick, levelUpKickTime, pivotFollowRate, swingPivotFollowRate, pivotMaxLag, speedPullBack,
	wallRunRollAngle, wallRunRollRate, shoulderSwapTime, defeatViewAngleKick, defeatKickTime,
	levelDownViewAngleKick, levelDownKickTime, breachSideDistance, breachHeight, breachTargetHeight, breachAhead,
	breachLookAhead, breachStopDistance, breachViewAngle, shoulderWallMargin)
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
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(GimmickParam::DashPad, boost, pushSpeed)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(GimmickParam::ElectricFence, damage, postInterval)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(GimmickParam::LaserWall, damage, onTime, offTime, warningTime, warningBlink, warningBrightness, postOffBrightness, humRange)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(GimmickParam::Knockback, backSpeed, upSpeed)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(GimmickParam::GiantFirewall, touchDistance, triggerDistance, bounceBackSpeed, bounceUpSpeed, breakEffectScale, textFloorY, flashTime, breakFlashColor, rejectFlashColor)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(GimmickParam::Breach, goalToResultTime, failToResultTime, textHeight, textY, goalColor, failColor)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(GameFlowParam, fadeTime, fallHeight, signalLostTime)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(SoundParam::Mix, swingMinVolumeRate, swingMinPitch, swingMaxPitch, bgmLv3Level, bgmFullLevel, bgmLayerFadeTime)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(EffectParam::SpeedAura, depthOffset, overdriveFollowRate, directionFollowRate)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(HudParam::Hud, screenMargin, labelHeight, valueHeight, valueOffsetY, crosshairSize, bracketSize, grappleTextOffsetX, grappleTabWidth, grappleTabHeight, grappleTabPadding, grappleTextHeight, signalLostHeight, signalLostJitter, signalLostShakeSteps, signalLostGhost, historyInterval, labelColor, valueColor, crosshairColor, grappleColor, signalLostColor, signalLostGhostColor)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(HudParam::SpeedMeter, pulseTime, pulseNeedleKick, levelDownDim, glitchTime, glitchSwapTime, glitchStep, glitchJitter, glitchGhost, levelUpPop, shockTime, flameOverdriveRate, shockSize, meterSize, screenMargin, levelXRate, levelYRate, levelHeight, labelHeight, labelGap, labelYRate, speedHeight, levelColor, labelColor, overdriveColor, defeatPulseColor, levelUpColor, levelDownColor)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(HudParam::TutorialHud, panelWidth, panelHeight, panelPositionY, textHeight, textLeftPadding, labelHeight, tabWidth, tabHeight, tabLeft, tabGap, labelLeftPadding, panelInTime, charInterval, fadeTime, fadeRise, textColor, accentColor)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(HudParam::PauseMenu, headerHeight, headerY, itemHeight, itemTopY, itemSpacing, cursorWidth, cursorHeight, guideHeight, guideY, dimColor, headerColor, selectedColor, unselectedColor, cursorColor, guideColor)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(HudParam::HitMarker, hitTime, defeatTime, hitSize, defeatSize, hitColor, defeatColor)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(HudParam::DefeatFlash, flashTime, flashAlpha, flashColor)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(HudParam::DefeatBurst, shellSize, shellAlpha, appearTime, appearStartScale, breakTime, sparkSize, sparkFlyTime, sparkDelayStep, sparkSpread, sparkEndScale, burstAngleStep, behindCameraY, shellColor, sparkColorA, sparkColorB)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(HudParam::LevelUpFlash, flashTime, flashAlpha, downTime, flashColor, downColor)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(HudParam::LockOn, ringSize, fillingColor, lockedColor, lockBoxColor, ringThickness)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(HudParam::SpeedLines, slowFrameTime, fastFrameTime, startScale, lineAlpha, secondLayerStart, vignetteAlpha, overdriveFollowRate, lineColor, odLineColor, vignetteColor, odVignetteColor)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(TextParam, glowStrength, glowAlpha)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(ResultParam::Screen, fadeTime, rowInterval, firstRowTime, countTime, countTickInterval, graphTime, graphDrawTime, rankTime, stampTime, stampScale, flashTime, inputTime, headerHeight, subHeight, leftX, valueRightX, headerY, subY, labelHeight, valueHeight, rowTopY, rowSpacing, graphLabelY, graphLeftX, graphY, graphHeight, rankX, rankY, rankBoxWidth, rankBoxHeight, rankLabelHeight, rankLabelY, rankLetterHeight, rankLetterY, pressHeight, pressY, blinkSpeed, gridSpeed, gridColor, headerColor, subColor, failSubColor, labelColor, valueColor, goldColor, pressColor, rankSColor, rankAColor, rankBColor, rankOtherColor)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(ResultParam::Graph, axisTextHeight, levelLabelGap, timeLabelGap, axisTextColor)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(TitleParam::Menu, swipeTime, swipeSwitchRate, swipeBackTime, swipeBackSwitchRate, swipeTouchHeight, swipeTrailSize, swipeTrailInterval, swipeTrailLifeTime, swipeSlide, menuItemHeight, menuItemTopY, menuItemSpacing, menuCursorWidth, menuCursorHeight, menuGuideHeight, menuGuideY, settingsZoomTime, settingsPanelHeight, settingsShowRate, menuSelectedColor, menuUnselectedColor, menuCursorColor, menuGuideColor)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(TitleParam::Opening, pullTime, skipPullTime, flashFadeTime)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(TitleParam, fadeInTime, tapTime, zoomTime, zoomEndDistance, zoomEndViewAngle, zoomWidenStartRate, flashTime, diveTime, leaveTime, codeHeight, codeLeft, codeTopY, codeBottomY, codeSpacing, codeLineDelay, codeTypeSpeed, codeRefreshTime, logoWidth, logoHeight, logoY, logoGlitchScale, logoShake, glitchInterval, glitchTime, glitchWidth, glitchHeight, pressHeight, pressY, cursorBlinkTime, floatDigitHeight, diveDigitHeight, diveHeroSize, diveHeroStartScale, diveHeroEndScale, diveHeroSwaySpeed, diveHeroSwayAngle, cameraViewAngle, cameraNear, cameraFar, exposureScale, lightBrightness, touchSize, codeColor, alertColor, pressColor, menu, opening)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(SettingsMenuParam, headerHeight, headerY, labelHeight, labelX, valueHeight, valueX, itemTopY, itemSpacing, cursorX, cursorWidth, cursorHeight, guideHeight, guideY, dimColor, headerColor, selectedColor, unselectedColor, valueColor, cursorColor, guideColor)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(GimmickParam, dashPad, electricFence, laserWall, knockback, giantFirewall, breach)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(HudParam, hud, speedMeter, tutorialHud, pauseMenu, hitMarker, defeatFlash, defeatBurst, levelUpFlash, lockOn, speedLines)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(EffectParam::SpeedFlame, startLevel, fullLevel, followRate)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(StageLightParam, exposureScale, lightBrightness, lightDirection)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(EffectParam, hitScale, defeatScale, bulletScale, hitStopTime, hitShake, speedAura, speedFlame)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(SoundParam, mix, bgm, run, jump, shoot, hit, defeat, explosion, damage, firewallBreak, grappleShoot, grappleHook, swing, dashPad, fenceShock, laserHit,
	bgmLv1, bgmLv3, titleBgm, resultBgm, levelUp, levelDown, overdriveStart, overdriveLoop, signalLost, titleDive,
	uiCursor, uiDecide, uiCancel, pauseOpen, resultCount, resultRank, lockOn, enemyCharge, laserHum, goal, opening)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(StageParam::Block, position, size)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(StageParam::WallPad, position, size, side)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(StageParam::Prop, model, position, scale, yaw)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(StageParam::Section, name, blocks, panels, anchors, towers, hazards, props, checkpoint, dashPads, wallPads, fences, lasers)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(StageParam, playerStart, giantFirewall, sections)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(DebugParam::WarpPoint, name, position)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(DebugParam, warpPoints)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(ResultParam, timeBest, timeWorst, timeWeight, rankS, rankA, rankB, screen, graph)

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
 * ai も書いたキャラだけが持つ（spawn.json に出す敵には要る。CheckSpawn で確かめる）
 * stun・dash は、states に Stun・Dash を書いたキャラだけ必ず読む
 * 知らないキー（つづりの間違い）があれば止める（書かなくてもいいキーを打ち間違えると、黙って無視されてしまうため）
 */
void from_json(const nlohmann::json& j, CharacterParam& param)
{
	static const std::array<const char*, 20> KNOWN_KEYS = {
		"model", "abilities", "states", "transitions", "body", "move", "jump",
		"wallRun", "lock", "swing", "animation", "hands", "health", "turret", "shooter", "fly", "outline",
		"stun", "dash", "ai"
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

	param.hasAi = j.contains("ai");
	if (param.hasAi)
	{
		j.at("ai").get_to(param.ai);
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

	if (Contains(param.states, "Stun"))
	{
		j.at("stun").get_to(param.stun);
	}

	if (Contains(param.states, "Dash"))
	{
		j.at("dash").get_to(param.dash);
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
			if (!enemy->hasAi)
			{
				throw std::runtime_error("Assets/param/spawn.json\nchara \"" + point.chara + "\" needs ai");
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
		// sound.json・title.json・text.json・settings_menu.json はここでは読まない。タイトルが Start で先に読む（LoadForTitle）。ここは裏のスレッドで動くので、
		// 同じ値をタイトルが使っている間に書き換えないようにするため
		ReadFile("Assets/param/gimmick.json", out.gimmick);
		ReadFile("Assets/param/game.json", out.game);
		ReadFile("Assets/param/hud.json", out.hud);
		ReadFile("Assets/param/stage_light.json", out.stageLight);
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

	/** タイトルで使う JSON を、out に読む（ほかの JSON とは別に、メインのスレッドで読む） */
	void ReadForTitle(GameParam& out)
	{
		ReadFile("Assets/param/sound.json", out.sound);
		ReadFile("Assets/param/title.json", out.title);
		ReadFile("Assets/param/text.json", out.text);
		ReadFile("Assets/param/settings_menu.json", out.settingsMenu);

		// 視野角を広げる進みは (rate - start) / (1 - start) で出すので、1 以上だと 0 やマイナスで割る
		const float widenStart = out.title.zoomWidenStartRate;
		if (widenStart < 0.0f || widenStart >= 1.0f)
		{
			throw std::runtime_error("Assets/param/title.json\nzoomWidenStartRate must be 0 <= x < 1");
		}
		// 設定の文字を出す進みも (rate - start) / (1 - start) で出すので、同じく 1 以上だと 0 やマイナスで割る
		const float showStart = out.title.menu.settingsShowRate;
		if (showStart < 0.0f || showStart >= 1.0f)
		{
			throw std::runtime_error("Assets/param/title.json\nsettingsShowRate must be 0 <= x < 1");
		}
		// オープニングの引く秒数と、白から戻る秒数は、割り算の分母に使うので 0 より大きくする
		const TitleParam::Opening& opening = out.title.opening;
		if (opening.pullTime <= 0.0f || opening.skipPullTime <= 0.0f || opening.flashFadeTime <= 0.0f)
		{
			throw std::runtime_error("Assets/param/title.json\nopening: pullTime, skipPullTime, flashFadeTime must be > 0");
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

	void LoadForTitle()
	{
		try
		{
			ReadForTitle(s_param);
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
			ReadForTitle(param);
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
