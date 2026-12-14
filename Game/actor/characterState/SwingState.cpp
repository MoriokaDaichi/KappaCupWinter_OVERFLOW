#include "stdafx.h"
#include "actor/characterState/SwingState.h"

#include "actor/BattleCharacter.h"
#include "gimmick/Anchor.h"
#include "grapple/GrappleWire.h"
#include "sound/GameSound.h"

SwingState::SwingState(BattleCharacter* owner)
	: BattleCharacterState(owner)
	, m_param(owner->GetParam().swing)
	, m_bodyParam(owner->GetParam().body)
{
}

void SwingState::Enter()
{
	m_owner->GetGrapple().GetWire().SetVisible(true);

	m_swingAnchor.Reset(m_owner->GetLockedAnchor());

	//まだつかまない。ワイヤーの先を手元から飛ばし、届いたら HookAnchor でつかむ
	m_wireTipLength = 0.0f;
	m_isHooked = false;
	m_isHookSoundPlayed = false;
	m_owner->ResetJumpCount();
	nsSound::Play(EnSound::GrappleShoot);
}

void SwingState::Update()
{
	// 切り替え（離した・跳んだ・つかんだ後の着地）は切り替え表が先に見る
	Move();
}

void SwingState::Exit()
{
	m_swingAnchor.Clear();

	// 離したときの速さを上乗せに残す（空中で減速しないように）
	if (m_isHooked)
	{
		Vector3 horizontal = m_owner->GetMoveSpeed();
		horizontal.y = 0.0f;
		m_owner->GetSpeedSystem().RaiseBonusTo(horizontal.Length() - m_owner->GetSpeedSystem().GetBaseSpeed());
	}

	m_isHooked = false;
	m_owner->GetGrapple().GetWire().SetVisible(false);
}

bool SwingState::IsConditionMet(const EnCondition when) const
{
	// ワイヤーが飛んでいる途中は地上にいてもいいので、着地の行は Hooked と組み合わせて「つかんでから」だけ見る
	if (when == EnCondition::Hooked)
	{
		return m_isHooked;
	}
	if (when == EnCondition::AnchorLost)
	{
		return GetActiveAnchor() == nullptr;
	}
	return false;
}

void SwingState::DoAction(const EnTransitionAction action)
{
	// ReleaseBoost は「離した」行（ボタンを離した・跳んだ）にだけ書くので、ここで離したことをアンカーにも伝える
	if (action == EnTransitionAction::ReleaseBoost)
	{
		ReleaseBoost();
		NotifyAnchorReleased();
	}
}

Anchor* SwingState::GetActiveAnchor() const
{
	// 敵のアンカーは、敵が倒れると消える（DeleteGO）か、隠れる（湧き直す敵。Deactivate）
	Anchor* anchor = m_swingAnchor.Get();
	if (anchor == nullptr || !anchor->IsActive())
	{
		return nullptr;
	}
	return anchor;
}

void SwingState::NotifyAnchorReleased()
{
	// ワイヤーが届く前に離したときは、刺さっていないので伝えない
	Anchor* anchor = GetActiveAnchor();
	if (anchor == nullptr || !m_isHooked)
	{
		return;
	}
	anchor->NotifyReleased(*m_owner);
}

void SwingState::Move()
{
	const Anchor* anchor = GetActiveAnchor();

	// 消えたら何もしない。Air へ移すのは切り替え表（AnchorLost）
	if (anchor == nullptr)
	{
		return;
	}

	const Vector3 anchorPosition = anchor->GetPosition();

	// ワイヤーの先を渡す。つかんだ後はどこまでも届く長さにして、手からアンカーまで全部描く
	const float tipLength = m_isHooked ? WIRE_HOOKED_LENGTH : m_wireTipLength;
	m_owner->GetGrapple().GetWire().SetTarget(anchorPosition, tipLength);

	if (!m_isHooked)
	{
		ShootWire(anchorPosition);
		return;
	}

	m_owner->ApplyGravity();

	const Vector3 toPlayer = m_owner->GetChestPosition() - anchorPosition;
	const float distance = toPlayer.Length();

	if (distance < SWING_MIN_DISTANCE)
	{
		return;
	}

	Vector3 toPlayerDir = toPlayer;
	toPlayerDir.Normalize();

	SwingPump(toPlayerDir);

	// ロープの外へ逃げる速さを消す（これで円を描く）
	const float outSpeed = m_owner->GetMoveSpeed().Dot(toPlayerDir);
	if (distance >= m_ropeLength && outSpeed > 0.0f)
	{
		m_owner->AddMoveSpeed(toPlayerDir * -outSpeed);
	}

	// 巻き上げ: 最短の長さに近いほどゆっくり引き寄せる（着いた勢いで飛び出さないように）
	float reelSpeed = 0.0f;
	if (m_ropeLength > m_param.minRopeLength)
	{
		reelSpeed = min(m_param.reelSpeed, (distance - m_param.minRopeLength) * m_param.reelEase);

		// 近づいた分だけロープも縮める（伸びることはない）
		m_ropeLength = max(min(m_ropeLength, distance), m_param.minRopeLength);
	}

	// ロープが伸びた分を戻すのに必要な、内向きの速さ
	const float pullSpeed = max(distance - m_ropeLength, 0.0f) * m_param.pullRate;

	// 内向きの速さが足りないときだけ足す（毎フレーム足し続けると、ばねのように跳ね飛ばされる）
	// 横の速さ（振り子の勢い）はそのまま残すので、引き寄せられながら振れる
	const float needSpeed = max(reelSpeed, pullSpeed);
	const float inSpeed = -m_owner->GetMoveSpeed().Dot(toPlayerDir);
	if (inSpeed < needSpeed)
	{
		m_owner->AddMoveSpeed(toPlayerDir * -(needSpeed - inSpeed));
	}

	LimitSwingAngle(toPlayerDir);
	ClampSwingSpeed();

	Vector3 horizontal = m_owner->GetMoveSpeed();
	horizontal.y = 0.0f;

	if (horizontal.LengthSq() > m_param.faceMinSpeed * m_param.faceMinSpeed)
	{
		m_owner->FaceDirection(horizontal);
	}

	UpdateTilt(anchorPosition);
}

void SwingState::ShootWire(const Vector3& anchorPosition)
{
	const Vector3 origin = m_owner->GetChestPosition();
	const Vector3 toAnchor = anchorPosition - origin;
	const float distance = toAnchor.Length();

	m_wireTipLength += m_param.wireShootSpeed * g_gameTime->GetFrameDeltaTime();

	// 刺さる音は、届く少し前に鳴らす（近いアンカーなら撃った直後に鳴る）
	if (!m_isHookSoundPlayed && distance - m_wireTipLength <= m_param.wireShootSpeed * m_param.hookSoundLead)
	{
		nsSound::Play(EnSound::GrappleHook);
		m_isHookSoundPlayed = true;
	}

	//届いた
	if (m_wireTipLength >= distance)
	{
		HookAnchor(distance);
		return;
	}

	// ワイヤーの見た目は、骨が動いた後の OnBodyUpdated で手から描く
	//まだつかんでいないので、いつもどおり動く（床の上では重力をかけない）
	if (m_owner->IsOnGround())
	{
		m_owner->Move();
	}
	else
	{
		m_owner->AirMove();
		m_owner->ApplyGravity();
	}
}

void SwingState::HookAnchor(const float ropeLength)
{
	m_isHooked = true;
	m_ropeLength = ropeLength;

	//地上でつかんだら少し浮かせる（すぐ「着地した」と判定されないように）
	if (m_owner->IsOnGround())
	{
		m_owner->SetVerticalSpeed(m_param.startLift);
	}
}

void SwingState::SwingPump(const Vector3& ropeDir)
{
	if (!m_owner->IsMoveInput())
	{
		return;
	}

	// 上りでこいでも LimitSwingAngle に削られるので、下りのときだけ効かせる（下りでこぐと伸びる）
	if (m_owner->GetMoveSpeed().y > 0.0f)
	{
		return;
	}

	Vector3 input = m_owner->GetMoveDirection();
	input -= ropeDir * input.Dot(ropeDir);

	if (input.LengthSq() < PUMP_MIN_INPUT)
	{
		return;
	}

	input.Normalize();
	m_owner->AddMoveSpeed(input * m_param.pumpAccel * g_gameTime->GetFrameDeltaTime());
}

void SwingState::LimitSwingAngle(const Vector3& ropeDir)
{
	Vector3 moveSpeed = m_owner->GetMoveSpeed();

	// 下りは本物の振り子のまま。上っているときだけ抑える
	if (moveSpeed.y <= 0.0f)
	{
		return;
	}

	// 真下からのロープの角度を cos で比べる（ropeDir はアンカーからプレイヤーへの向きなので、真下なら y が -1）
	const float cosAngle = -ropeDir.y;
	if (cosAngle > cosf(Math::DegToRad(m_param.limitStartAngle)))
	{
		return;
	}

	// 上限の角度まで上がりきるのにちょうどの速さ（v² = 2gh。h は今の高さから上限の角度の高さまで）
	// 上限を越えたら h は 0 なので、ちょうどの速さも 0（強く止める）
	const float cosMax = cosf(Math::DegToRad(m_param.limitMaxAngle));
	const float riseHeight = max((cosAngle - cosMax) * m_ropeLength, 0.0f);
	const float allowedSpeed = sqrtf(2.0f * nsGameParam::Get().gravity.gravity * riseHeight);

	// ロープの向きの速さ（巻き上げ）は残し、ロープと直角な速さ（振れる勢い）だけを抑える
	const float radialSpeed = moveSpeed.Dot(ropeDir);
	Vector3 tangent = moveSpeed - ropeDir * radialSpeed;
	const float tangentSpeed = tangent.Length();
	if (tangentSpeed <= allowedSpeed)
	{
		return;
	}

	// 一気に削るとガクッと遅くなるので、1秒あたり limitRate の割合で近づける
	const float rate = min(m_param.limitRate * g_gameTime->GetFrameDeltaTime(), 1.0f);
	const float newSpeed = tangentSpeed + (allowedSpeed - tangentSpeed) * rate;
	tangent *= newSpeed / tangentSpeed;
	m_owner->SetMoveSpeed(tangent + ropeDir * radialSpeed);
}

void SwingState::ClampSwingSpeed()
{
	Vector3 moveSpeed = m_owner->GetMoveSpeed();

	if (moveSpeed.LengthSq() > m_param.maxSpeed * m_param.maxSpeed)
	{
		moveSpeed.Normalize();
		moveSpeed *= m_param.maxSpeed;
	}

	m_owner->SetMoveSpeed(moveSpeed);
}

void SwingState::ReleaseBoost()
{
	if (!m_isHooked)
	{
		return;
	}

	if (m_owner->GetMoveSpeed().LengthSq() < m_param.releaseMinSpeed * m_param.releaseMinSpeed)
	{
		return;
	}

	Vector3 speed = m_owner->GetMoveSpeed();

	// 横の前の向き（真上へ飛んでいて横の速さがないときは、前へは足さない）
	Vector3 forward = speed;
	forward.y = 0.0f;
	const bool hasForward = forward.LengthSq() > MIN_HORIZONTAL_SPEED_SQ;
	if (hasForward)
	{
		forward.Normalize();
	}

	// 上向きが強すぎる分は、一部を前へ回して残りは捨てる（いつ離しても前へ進むように。遅く離すほど得にはしない）
	if (speed.y > m_param.releaseMaxUpSpeed)
	{
		const float excess = speed.y - m_param.releaseMaxUpSpeed;
		speed.y = m_param.releaseMaxUpSpeed;
		if (hasForward)
		{
			speed += forward * (excess * m_param.releaseForwardRate);
		}
	}

	// ブーストは水平の前へだけ足す（上へは releaseLift だけ）
	if (hasForward)
	{
		speed += forward * m_param.releaseBoost;
	}
	speed.y += m_param.releaseLift;

	m_owner->SetMoveSpeed(speed);
}

void SwingState::UpdateTilt(const Vector3& anchorPosition)
{
	// 体の上をアンカーに向ける（ロープにぶら下がって見えるように）。胸を中心に回す
	Quaternion target;
	target.SetRotation(Vector3::Up, anchorPosition - m_owner->GetChestPosition());

	m_owner->SetModelTiltTarget(target, m_bodyParam.chestHeight);
}
