#include "stdafx.h"
#include "weapon/GunModel.h"

namespace
{
	/**
	 * 手の骨の向きから、銃の向きへ直す回転。
	 * shoot.tka（両手で構える姿勢）のとき、銃口が体の前を向くように、手の骨の行列から求めた値（2026-10-23）。
	 * 主人公のモデルや射撃のアニメーションを変えたら測り直す
	 */
	const Quaternion HAND_TO_GUN(-0.3890f, -0.4223f, -0.5231f, 0.6299f);

	/**
	 * グリップ（モデルの原点）から見た銃口の位置。gun.tkm の頂点から測った（2026-12-07）。
	 * いちばん前の頂点（前へ 19.0）の、高さの平均（上へ 7.7）。銃のモデルを変えたら測り直す
	 */
	constexpr float MUZZLE_UP = 7.7f;
	constexpr float MUZZLE_FORWARD = 19.0f;
}

void GunModel::Init()
{
	m_model.Init("Assets/modelData/player/gun.tkm");
}

void GunModel::Update(const Matrix& handBone, const Vector3& gripPosition)
{
	// 骨の行列から向きだけを取り出し、手の中での銃の向き（HAND_TO_GUN）を先にかける
	Quaternion handRotation;
	handRotation.SetRotation(handBone);
	Quaternion rotation = HAND_TO_GUN;
	rotation.Multiply(handRotation);

	m_rotation = rotation;
	m_position = gripPosition;
	m_model.SetRotation(m_rotation);
	m_model.SetPosition(m_position);
	m_model.Update();
}

Vector3 GunModel::GetMuzzlePosition() const
{
	Vector3 offset(0.0f, MUZZLE_UP, MUZZLE_FORWARD);
	m_rotation.Apply(offset);
	return m_position + offset;
}

void GunModel::Draw(RenderContext& rc)
{
	m_model.Draw(rc);
}
