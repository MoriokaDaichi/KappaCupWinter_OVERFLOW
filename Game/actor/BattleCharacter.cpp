#include "stdafx.h"
#include "actor/BattleCharacter.h"

#include "controller/IController.h"
#include "collision/RayCast.h"
#include "weapon/BulletSystem.h"
#include "sound/GameSound.h"
#include "effect/EffectManager.h"
#include "gimmick/Anchor.h"
#include "actor/characterState/IdleState.h"
#include "actor/characterState/RunState.h"
#include "actor/characterState/AirState.h"
#include "actor/characterState/WallRunState.h"
#include "actor/characterState/SwingState.h"
#include "actor/characterState/StunState.h"
#include "actor/characterState/FlyState.h"
#include "actor/characterState/DashState.h"
#include "debug/LoadTimer.h"
#include <algorithm>

BattleCharacter::BattleCharacter() : m_stateMachine(this)
{
}

BattleCharacter::~BattleCharacter()
{
	Anchor* anchor = m_bodyAnchor.Get();
	if (anchor != nullptr)
	{
		DeleteGO(anchor);
	}
}

bool BattleCharacter::Start()
{
	const char* modelPath = m_param->model.c_str();
	const CharacterParam::Body& body = m_param->body;

	switch (m_startStep)
	{
	case EnStartStep::Animation:
		m_hp = m_param->health.maxHp;
		m_startStep = EnStartStep::Body;
		// アニメーションは ModelRender の Init に渡すので、体より先に読む
		if (m_param->hasAnimation)
		{
			LoadTimer t("Chara::Animation");
			m_animation = std::make_unique<CharacterAnimation>();
			m_animation->Load(m_param->animation);
			return false;	// 重いので、続きは次のフレーム
		}
		// アニメーションがないキャラは、このまま次の段へ（フレームを使わない）
		[[fallthrough]];
	case EnStartStep::Body:
		// 体力があるキャラは倒されて消え、湧き直すこともある。レイトレの世界は作るたび・消すたびに重いので入れない
		if (m_param->hasHealth)
		{
			m_modelRender.SetRaytracingWorld(false);
		}

		if (m_animation)
		{
			LoadTimer t("Chara::InitCharacter");
			// アニメーションがあるキャラ: vector ごと渡す
			InitCharacter(modelPath, m_animation->GetClips(), body.radius, body.height, m_startPosition);
			m_animation->SetModel(m_modelRender);
			m_aimPose = std::make_unique<AimPose>();
			m_aimPose->Init(m_modelRender, m_param->animation.aimPose);
		}
		else
		{
			LoadTimer t("Chara::InitCharacter");
			// アニメーションがないキャラ（今の敵）
			InitCharacter(modelPath, body.radius, body.height, m_startPosition);
		}

		m_modelRender.SetScale(Vector3(body.modelScale, body.modelScale, body.modelScale));

		if (m_param->hasHands)
		{
			LoadTimer t("Chara::Hands");
			m_handBones = std::make_unique<HandBones>();
			m_handBones->Init(m_modelRender, m_param->hands);
		}

		{
			LoadTimer t("Chara::State");
			// 最初の状態に切り替えるとアニメーションも切り替わるので、アニメーションの準備の後に呼ぶ
			InitState();

			InitAbilities();
		}
		m_startStep = EnStartStep::Weapon;
		return false;
	case EnStartStep::Weapon:
		// 銃の見た目は、銃を持っていて、握る手の骨がわかるキャラだけ
		if (HasGun() && m_handBones)
		{
			LoadTimer t("Chara::Gun");
			m_gunModel = std::make_unique<GunModel>();
			m_gunModel->Init();
		}

		if (m_param->hasTurret)
		{
			LoadTimer t("Chara::Turret");
			m_turretModel = std::make_unique<TurretModel>();
			m_turretModel->Init(m_param->turret, body.modelScale, GetPosition());
			if (m_param->hasOutline)
			{
				m_turretModel->InitOutline(m_param->outline);
			}
		}

		// 輪郭がないキャラ（プレイヤー）は、ここで準備が終わる
		if (!m_param->hasOutline)
		{
			return true;
		}
		m_startStep = EnStartStep::Outline;
		return false;	// 輪郭は次のフレーム（砲台と輪郭が同じフレームに重ならないように）
	case EnStartStep::Outline:
		{
			LoadTimer t("Chara::Outline");
			m_outline = std::make_unique<CharacterOutline>();
			m_outline->Init(modelPath, m_param->outline);
		}
		break;
	}
	return true;
}

bool BattleCharacter::TakeDamage(const float damage, BattleCharacter* by)
{
	if (IsDead())
	{
		return false;
	}

	//体力を持たないキャラ（プレイヤー）は、速度が盾なので基礎速度が減る
	if (!m_param->hasHealth)
	{
		m_speed.AddBase(-damage);
		nsSound::Play(EnSound::Damage);
		return false;
	}

	if (by != nullptr)
	{
		by->m_hitCount++;
	}

	m_hp -= damage;
	if (m_hp > 0.0f)
	{
		// 当たった敵だけ一瞬止めて震わせる（倒れたときは消えるので止めない）
		const EffectParam& effect = nsGameParam::Get().effect;
		StartHitStop(effect.hitStopTime, effect.hitShake);
		return false;
	}

	Defeat(by);
	return true;
}

void BattleCharacter::Defeat(BattleCharacter* by)
{
	m_hp = 0.0f;

	nsEffect::Play(EnEffect::Defeat, GetChestPosition(), nsGameParam::Get().effect.defeatScale);
	nsSound::Play(EnSound::Defeat);

	if (by != nullptr)
	{
		by->GetSpeedSystem().AddBase(m_param->health.killBoost);
		by->m_defeatCount++;
	}

	// 隠す・消すのは最後（消した後は自分のメンバに触らない）
	if (m_isReuseOnDefeat)
	{
		Hide();
	}
	else
	{
		DeleteGO(this);
	}
}

void BattleCharacter::Respawn(const Vector3& position)
{
	m_hp = m_param->health.maxHp;
	m_speed.Reset();
	Warp(position);
	Activate();

	Anchor* anchor = m_bodyAnchor.Get();
	if (anchor != nullptr)
	{
		// 前に離されたことを覚えていても、湧き直した直後に倒れないように捨てる
		anchor->TakeReleasedBy();
		anchor->SetPosition(GetChestPosition());
		anchor->Activate();
	}
}

void BattleCharacter::Hide()
{
	Deactivate();
	m_charaCon.GetRigidBody()->GetBody()->getWorldTransform().setOrigin(btVector3(0.0f, HIDDEN_HEIGHT, 0.0f));

	// アンカーも隠す（ぶら下がっているキャラは、隠れたのを見てワイヤーが切れる。SwingState の AnchorLost）
	Anchor* anchor = m_bodyAnchor.Get();
	if (anchor != nullptr)
	{
		anchor->SetLocked(false);
		anchor->Deactivate();
	}
}

void BattleCharacter::UpdateBodyAnchor()
{
	Anchor* anchor = m_bodyAnchor.Get();
	if (anchor == nullptr)
	{
		return;
	}

	// 離されたら倒れる（グラップルで刺して倒す）。離したキャラに撃破ブーストを渡す
	BattleCharacter* releasedBy = anchor->TakeReleasedBy();
	if (releasedBy != nullptr && !IsDead())
	{
		Defeat(releasedBy);
		return;
	}

	anchor->SetPosition(GetChestPosition());
}

bool BattleCharacter::IsHitBySegment(const Vector3& start, const Vector3& end, const float extraRadius, Vector3& hitPoint) const
{
	// カプセルの軸は、足元から半径の分だけ上がった所から、筒の長さの分だけ上まで
	const CharacterParam::Body& body = m_param->body;
	Vector3 bottom = GetPosition();
	bottom.y += body.hitRadius;
	Vector3 top = bottom;
	top.y += body.hitHeight;

	return nsCollision::SegmentHitsCapsule(start, end, bottom, top, body.hitRadius + extraRadius, hitPoint);
}

void BattleCharacter::Stun(const Vector3& knockback)
{
	if (!HasState(EnCharacterState::Stun))
	{
		return;
	}

	// 先に状態を変える（スイング中なら、スイングの State の Exit が今の速さを見るので、はじく速さを入れる前に抜ける）
	ChangeState(EnCharacterState::Stun);
	SetMoveSpeed(knockback);
}

void BattleCharacter::Warp(const Vector3& position)
{
	// ワープ先では落ちて着地させる。Air を持たない（飛ぶ）キャラは Idle にする
	const EnCharacterState next = HasState(EnCharacterState::Air) ? EnCharacterState::Air : EnCharacterState::Idle;

	// 状態より先に速さを消す（スイング中だと、状態を変えたときにスイングの State の Exit が今の速さを上乗せに残してしまうため）
	SetMoveSpeed(Vector3::Zero);
	ChangeState(next);
	m_charaCon.SetPosition(position);
	m_warpCount++;
}

bool BattleCharacter::IsJumpTrigger() const
{
	return m_command.jumpTrigger;
}

bool BattleCharacter::IsMoveInput() const
{
	return m_command.moveDir.LengthSq() > MOVE_INPUT_THRESHOLD;
}

Vector3 BattleCharacter::GetMoveDirection() const
{
	return m_command.moveDir;
}

bool BattleCharacter::IsGrappleTrigger() const
{
	return m_command.grappleTrigger;
}

bool BattleCharacter::IsGrappleRelease() const
{
	return m_command.grappleRelease;
}

bool BattleCharacter::IsShootPress() const
{
	return m_command.shootPress;
}

bool BattleCharacter::IsAimPress() const
{
	return m_command.aimPress;
}

void BattleCharacter::StartCooldown(const EnCooldown id, const float seconds)
{
	m_cooldownTimers[static_cast<int>(id)] = seconds;
}

bool BattleCharacter::IsCooldownOver(const EnCooldown id) const
{
	return m_cooldownTimers[static_cast<int>(id)] <= 0.0f;
}

void BattleCharacter::Move()
{
	const Vector3 moveDir = GetMoveDirection();

	//速度に入れる
	ApproachHorizontal(moveDir * GetSpeedSystem().GetTargetSpeed(), m_param->move.groundAccel);

	//スティックを倒しているときだけ向きを変える（離したときは今の向きを保つ）
	FaceDirection(moveDir);
}

void BattleCharacter::AirMove()
{
	if (!IsMoveInput())
	{
		return;
	}

	const Vector3 moveDir = GetMoveDirection();
	const Vector3 target = moveDir * GetSpeedSystem().GetTargetSpeed();

	float t = m_param->move.airControl * g_gameTime->GetFrameDeltaTime();
	if (t > 1.0f)
	{
		t = 1.0f;
	}

	//今の速さを目標の速さに t の割合だけ近づける
	m_moveSpeed.x += (target.x - m_moveSpeed.x) * t;
	m_moveSpeed.z += (target.z - m_moveSpeed.z) * t;

	FaceDirection(moveDir);
}

void BattleCharacter::Decelerate()
{
	ApproachHorizontal(Vector3::Zero, m_param->move.groundDecel);
}

void BattleCharacter::Jump()
{
	// = で入れるので、落ちている途中に跳んでも同じ高さだけ上がる
	SetVerticalSpeed(m_param->jump.speed);
	m_jumpCount += 1;
	// 跳ぶのはプレイヤーだけ（敵の AIController はジャンプのコマンドを出さない）
	nsSound::Play(EnSound::Jump);
	// 2段目のジャンプでも、踏み切りのアニメーションから流し直す
	if (m_animation)
	{
		m_animation->OnJump();
	}
}

void BattleCharacter::ResetJumpCount()
{
	m_jumpCount = 0;
}

void BattleCharacter::AddJumpCount()
{
	m_jumpCount += 1;
}

void BattleCharacter::ConsumeGroundJump()
{
	if (m_jumpCount == 0)
	{
		m_jumpCount = 1;
	}
}

bool BattleCharacter::CanStartWallRun() const
{
	Vector3 horizontal = GetMoveSpeed();
	horizontal.y = 0.0f;
	const float minSpeed = m_param->wallRun.minSpeed;

	return IsMoveInput() && horizontal.LengthSq() >= minSpeed * minSpeed && IsCooldownOver(EnCooldown::WallRun);
}

Vector3 BattleCharacter::GetChestPosition() const
{
	Vector3 position = GetPosition();
	position.y += m_param->body.chestHeight;

	return position;
}

Vector3 BattleCharacter::GetMuzzlePosition() const
{
	return m_turretModel ? m_turretModel->GetMuzzlePosition() : GetChestPosition();
}

void BattleCharacter::ChangeState(const EnCharacterState id)
{
	m_stateMachine.ChangeState(id);
	if (m_animation)
	{
		m_animation->OnStateChanged(id, GetMoveSpeed().y);
	}
}

void BattleCharacter::InitState()
{
	for (const std::string& name : m_param->states)
	{
		EnCharacterState id = EnCharacterState::Num;
		const bool found = ToCharacterState(name, id);

		K2_ASSERT(found, "知らない State の名前です");

		AddStateById(id);
	}

	m_transitionTable.Init(m_param->transitions);

	ChangeState(EnCharacterState::Idle);
}

void BattleCharacter::UpdateState()
{
	// 1. どの State からでも行ける行（例: グラップルを押したら Swing）。
	//    ここで切り替えても、このフレームはそのまま新しい State の行を調べて、動かす（スイングは押したフレームからワイヤーを飛ばすため）
	m_transitionTable.ApplyFromAny(*this);

	// 2. 今の State の行。切り替えたら、このフレームは動かさない（新しい State は次のフレームから動く）
	if (m_transitionTable.ApplyFromCurrent(*this, GetCurrentState(), *m_stateMachine.GetCurrentStateObject()))
	{
		return;
	}

	// 3. どの行も成り立たなかったので、今の State の動きをする
	m_stateMachine.Update();
}

void BattleCharacter::UpdateAction()
{
	UpdateCommand();
	if (HasGrapple())
	{
		GetGrapple().UpdateLock(GetPosition(), GetChestPosition(), GetCommand().aimOrigin, GetCommand().aimDirection);
	}

	UpdateState();
	// State が決めた傾きとアニメーションを、State を動かした直後に合わせる
	UpdateModelTilt();
	if (m_animation)
	{
		m_animation->Update(GetCurrentState(), GetMoveSpeed().y);
	}
	UpdateSpeedBonus();
	// 銃口は体の向きから決めるので、先に体を向けてから撃つ
	FaceAimDirection();
	UpdateAimPose();
	if (HasGun())
	{
		GetGun().Update(IsShootPress(), GetSpeedSystem().GetLevel(), GetChestPosition(), m_rotation, GetCommand().aimOrigin);
	}
	if (HasEnemyGun())
	{
		m_enemyGun->Update(IsShootPress(), GetMuzzlePosition(), GetCommand().aimDirection);
	}
}

void BattleCharacter::UpdateCommand()
{
	if (m_controller != nullptr)
	{
		m_controller->MakeCommand(m_command);
	}

	// しびれている間は、ボタンもスティックも効かない（狙いの向きはカメラなので残す）
	if (GetCurrentState() == EnCharacterState::Stun)
	{
		const Vector3 aimOrigin = m_command.aimOrigin;
		const Vector3 aimDirection = m_command.aimDirection;
		m_command = CharacterCommand();
		m_command.aimOrigin = aimOrigin;
		m_command.aimDirection = aimDirection;
	}

	UpdateCooldown();
}

void BattleCharacter::UpdateCooldown()
{
	for (float& timer : m_cooldownTimers)
	{
		timer -= g_gameTime->GetFrameDeltaTime();
		if (timer < 0.0f)
		{
			timer = 0.0f;
		}
	}
}

void BattleCharacter::UpdateModelTilt()
{
	// 入るとき・抜けるときに急に傾かないように、少しずつ近づける
	const float rate = min(m_param->body.tiltLerpRate * g_gameTime->GetFrameDeltaTime(), 1.0f);
	m_modelTilt.Slerp(rate, m_modelTilt, m_modelTiltTarget);
	// 目標は State が毎フレーム出し直す。出さなかったフレームはまっすぐに戻す
	m_modelTiltTarget = Quaternion::Identity;
}

void BattleCharacter::OnBodyUpdated()
{
	// アニメーションが進んだ直後に、上半身を構えに書き換える（手の骨を見る銃・ワイヤーより先に）。
	// 上や下を狙うときは、銃が照準の方を向くように上半身を傾ける
	if (m_aimPose)
	{
		Vector3 bodyForward = Vector3::Front;
		GetRotation().Apply(bodyForward);
		m_aimPose->Apply(bodyForward, GetCommand().aimDirection);
	}

	// ワイヤーの手元は両手の間。手の骨がわからないキャラは胸から出す
	if (HasGrapple())
	{
		Vector3 hand = GetChestPosition();
		if (m_handBones)
		{
			m_handBones->GetRopeHandPosition(hand);
		}
		GetGrapple().SetHandPosition(hand);
	}

	// 銃の見た目を右手に持たせる
	if (m_gunModel)
	{
		Matrix handMatrix;
		Vector3 gripPosition;
		if (m_handBones->GetGrip(handMatrix, gripPosition))
		{
			m_gunModel->Update(handMatrix, gripPosition);

			// 次のフレームに撃つ弾を、手の銃の銃口から出す。撃つのは体を動かす前で、体の向きも変わるので、
			// ワールドの位置ではなく「胸から見た、体の向きの中の位置」で渡す
			Vector3 offset = m_gunModel->GetMuzzlePosition() - GetChestPosition();
			// 長さ 1 のクォータニオンの逆回転は、x・y・z の符号を反転したもの（共役）
			const Quaternion inverseRotation(-m_rotation.x, -m_rotation.y, -m_rotation.z, m_rotation.w);
			inverseRotation.Apply(offset);
			GetGun().SetMuzzleOffset(offset);
		}
	}

	if (m_turretModel)
	{
		m_turretModel->Update(GetPosition(), GetCommand().aimDirection);
	}

	// 予告線は砲身の向きが決まった後に動かす（線が砲口から出るように）
	if (HasEnemyGun())
	{
		m_enemyGun->UpdateWarningLine(IsAimPress(), GetMuzzlePosition(), GetCommand().aimDirection, GetCommand().aimDistance);
	}

	if (m_outline)
	{
		m_outline->Update(m_modelPosition, m_modelRotation, m_param->body.modelScale);
	}

	// 体が動いた後に、アンカーを胸へ合わせる（倒れることがあるので最後に呼ぶ）
	UpdateBodyAnchor();
}

void BattleCharacter::Render(RenderContext& rc)
{
	Character::Render(rc);
	if (m_outline)
	{
		m_outline->Draw(rc);
	}
	if (m_gunModel)
	{
		m_gunModel->Draw(rc);
	}
	if (m_turretModel)
	{
		m_turretModel->Draw(rc);
	}
	if (HasEnemyGun())
	{
		m_enemyGun->Draw(rc);
	}
}

bool BattleCharacter::IsAiming() const
{
	// 押した最初のフレームは、まだ Gun の構えのタイマーが入っていないので、ボタンも見る
	return IsShootPress() || (HasGun() && GetGun().IsAiming()) || IsAimPress();
}

void BattleCharacter::FaceAimDirection()
{
	if (!IsAiming() || GetCurrentState() == EnCharacterState::WallRun)
	{
		return;
	}

	FaceDirection(GetCommand().aimDirection);
}

void BattleCharacter::UpdateAimPose()
{
	if (!m_aimPose)
	{
		return;
	}

	// スイングは両手でワイヤーを持ち、しびれと突撃は体全体の動きを見せたいので、構えない
	const EnCharacterState state = GetCurrentState();
	const bool isHandFree = state == EnCharacterState::Idle || state == EnCharacterState::Run
		|| state == EnCharacterState::Air || state == EnCharacterState::WallRun;
	m_aimPose->Update(IsAiming() && isHandFree);
}

void BattleCharacter::UpdateSpeedBonus()
{
	switch (GetCurrentState())
	{
	case EnCharacterState::WallRun:
		GetSpeedSystem().AddBonusPerSecond(m_speedParam.wallRunGain);
		break;
	case EnCharacterState::Run:
		GetSpeedSystem().AddBonusPerSecond(-m_speedParam.groundDecay);
		break;
	case EnCharacterState::Idle:
		GetSpeedSystem().AddBonusPerSecond(-m_speedParam.idleDecay);
		break;
	default:
		break;
	}

	GetSpeedSystem().UpdateSurge();

	// ダッシュ板などが付けた「このフレームは減らさない」の印を消す（次のフレームはまた付け直してもらう）
	GetSpeedSystem().EndFrame();
}

bool BattleCharacter::HasAbility(const char* name) const
{
	const std::vector<std::string>& abilities = m_param->abilities;
	return std::find(abilities.begin(), abilities.end(), name) != abilities.end();
}

void BattleCharacter::AddStateById(const EnCharacterState id)
{
	switch (id)
	{
	case EnCharacterState::Idle:
		m_stateMachine.AddState<IdleState>(id);
		break;
	case EnCharacterState::Run:
		m_stateMachine.AddState<RunState>(id);
		break;
	case EnCharacterState::Air:
		m_stateMachine.AddState<AirState>(id);
		break;
	case EnCharacterState::WallRun:
		m_stateMachine.AddState<WallRunState>(id);
		break;
	case EnCharacterState::Swing:
		m_stateMachine.AddState<SwingState>(id);
		break;
	case EnCharacterState::Stun:
		m_stateMachine.AddState<StunState>(id);
		break;
	case EnCharacterState::Fly:
		m_stateMachine.AddState<FlyState>(id);
		break;
	case EnCharacterState::Dash:
		m_stateMachine.AddState<DashState>(id);
		break;
	case EnCharacterState::Num:		// State ではない（個数）ので作らない
		break;
	}
}

void BattleCharacter::InitAbilities()
{
	m_speed.Reset();
	if (HasAbility("Grapple"))
	{
		m_grapple = std::make_unique<Grapple>(m_param->lock);
		m_grapple->Init();
	}
	if (HasAbility("Gun"))
	{
		m_gun = std::make_unique<Gun>();
		m_gun->Init(FindGO<BulletSystem>("bulletSystem"), this);
	}
	if (HasAbility("EnemyGun"))
	{
		m_enemyGun = std::make_unique<EnemyGun>();
		m_enemyGun->Init(FindGO<BulletSystem>("enemyBulletSystem"));
	}
	if (HasAbility("Anchor"))
	{
		// 名前を "anchor" にすると、プレイヤーの AnchorLocker がステージのアンカーと同じように探してロックする
		Anchor* anchor = NewGO<Anchor>(0, "anchor");
		anchor->SetPosition(GetChestPosition());
		// 目印のモデルは出さない（敵の体と輪郭線が目印になる）
		anchor->SetModelVisible(false);
		m_bodyAnchor.Reset(anchor);
	}
}
