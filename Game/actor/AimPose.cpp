#include "stdafx.h"
#include "actor/AimPose.h"

namespace
{
	/** 骨の行列を、位置・回転・拡大に分ける（エンジンの Animation::UpdateGlobalPose と同じやり方） */
	void Decompose(const Matrix& matrix, Vector3& outTranslation, Quaternion& outRotation, Vector3& outScale)
	{
		Matrix m = matrix;
		outTranslation.Set(m.m[3][0], m.m[3][1], m.m[3][2]);
		m.m[3][0] = 0.0f;
		m.m[3][1] = 0.0f;
		m.m[3][2] = 0.0f;

		// 各行の長さが、その軸の拡大。割って取り除くと、回転だけが残る
		outScale.x = Vector3(m.m[0][0], m.m[0][1], m.m[0][2]).Length();
		outScale.y = Vector3(m.m[1][0], m.m[1][1], m.m[1][2]).Length();
		outScale.z = Vector3(m.m[2][0], m.m[2][1], m.m[2][2]).Length();
		for (int column = 0; column < 3; column++)
		{
			m.m[0][column] /= outScale.x;
			m.m[1][column] /= outScale.y;
			m.m[2][column] /= outScale.z;
		}
		outRotation.SetRotation(m);
	}

	/** 位置・回転・拡大から、骨の行列を作る（拡大 → 回転 → 位置の順にかける） */
	Matrix Compose(const Vector3& translation, const Quaternion& rotation, const Vector3& scale)
	{
		Matrix scaleMatrix;
		scaleMatrix.MakeScaling(scale);
		Matrix rotationMatrix;
		rotationMatrix.MakeRotationFromQuaternion(rotation);
		Matrix translationMatrix;
		translationMatrix.MakeTranslation(translation);
		return scaleMatrix * rotationMatrix * translationMatrix;
	}

	/** 2 つの骨の行列を、rate の割合でなめらかにつなぐ（0 で a、1 で b） */
	Matrix BlendMatrix(const Matrix& a, const Matrix& b, const float rate)
	{
		Vector3 translationA, translationB, scaleA, scaleB;
		Quaternion rotationA, rotationB;
		Decompose(a, translationA, rotationA, scaleA);
		Decompose(b, translationB, rotationB, scaleB);

		Vector3 translation;
		translation.Lerp(rate, translationA, translationB);
		Quaternion rotation;
		rotation.Slerp(rate, rotationA, rotationB);
		Vector3 scale;
		scale.Lerp(rate, scaleA, scaleB);
		return Compose(translation, rotation, scale);
	}
}

void AimPose::Init(ModelRender& model, const CharacterParam::Animation::AimPose& param)
{
	m_param = &param;
	m_model = &model;
	m_bones.clear();
	m_weight = 0.0f;

	// エンジンは骨の名前を wchar_t で受け取る。骨の名前は英数字だけなので、1 文字ずつ広げればよい
	const std::wstring rootName(param.rootBone.begin(), param.rootBone.end());
	const int rootId = model.FindBoneID(rootName.c_str());
	K2_ASSERT(rootId != INVALID_BONE_ID, "aimPose.rootBone の骨が見つかりません");
	Bone* root = model.GetBone(rootId);
	const int rootParentId = root->GetParentBoneNo();
	m_rootParent = (rootParentId != INVALID_BONE_ID) ? model.GetBone(rootParentId) : nullptr;
	CollectBones(root, NO_PARENT);

	// tka の中の、骨ごとのキーフレーム（親の骨から見た行列）から、使う時刻の姿勢を取り出す。
	// 姿勢を取り出したら、クリップはもう使わない
	AnimationClip clip;
	clip.Load(param.file.c_str());
	const std::vector<AnimationClip::keyFramePtrList>& keyFrames = clip.GetKeyFramePtrListArray();
	for (UpperBone& upper : m_bones)
	{
		const AnimationClip::keyFramePtrList& list = keyFrames[upper.bone->GetNo()];
		K2_ASSERT(!list.empty(), "構えの tka に、上半身の骨のキーフレームがありません");

		// time より前で、いちばん遅いキーフレームを使う（キーフレームは時刻の順に並んでいる）
		const KeyFrame* picked = list.front();
		for (const KeyFrame* keyFrame : list)
		{
			if (keyFrame->time > param.time)
			{
				break;
			}
			picked = keyFrame;
		}
		upper.aimLocal = picked->transform;
	}

	// 上下に狙ったときに傾ける骨。書き換える骨（rootBone とその先）の中から探す
	for (const CharacterParam::Animation::AimPose::PitchBone& pitchBone : param.pitchBones)
	{
		const std::wstring name(pitchBone.bone.begin(), pitchBone.bone.end());
		const int boneId = model.FindBoneID(name.c_str());
		K2_ASSERT(boneId != INVALID_BONE_ID, "aimPose.pitchBones の骨が見つかりません");

		bool isFound = false;
		for (UpperBone& upper : m_bones)
		{
			if (upper.bone->GetNo() == boneId)
			{
				upper.pitchRate = pitchBone.rate;
				isFound = true;
				break;
			}
		}
		K2_ASSERT(isFound, "aimPose.pitchBones の骨は、rootBone かその先の骨にしてください");
	}
}

void AimPose::CollectBones(Bone* bone, const int parentIndex)
{
	UpperBone upper;
	upper.bone = bone;
	upper.parentIndex = parentIndex;
	m_bones.push_back(upper);

	// 子は自分の後ろに並べる（Apply で、親を先に計算するため）
	const int myIndex = static_cast<int>(m_bones.size()) - 1;
	for (Bone* child : bone->GetChildren())
	{
		CollectBones(child, myIndex);
	}
}

void AimPose::Update(const bool isAiming)
{
	// 構えに入るときは素早く、戻るときはゆっくり（撃つのが続くとき、構えがばたつかないように）
	const float dt = g_gameTime->GetFrameDeltaTime();
	if (isAiming)
	{
		m_weight = (m_param->blendInTime > 0.0f) ? min(m_weight + dt / m_param->blendInTime, 1.0f) : 1.0f;
	}
	else
	{
		m_weight = (m_param->blendOutTime > 0.0f) ? max(m_weight - dt / m_param->blendOutTime, 0.0f) : 0.0f;
	}
}

bool AimPose::CalcPitch(const Vector3& bodyForward, const Vector3& aimDirection, Vector3& outAxis, float& outAngle) const
{
	// 体の右の軸（前向きと上の外積）で回すと、前向きが上へ起きる
	Vector3 flatForward(bodyForward.x, 0.0f, bodyForward.z);
	if (flatForward.Length() < MIN_HORIZONTAL_LENGTH)
	{
		return false;
	}
	flatForward.Normalize();
	outAxis.Cross(flatForward, Vector3::Up);
	outAxis.Normalize();

	Vector3 aim = aimDirection;
	aim.Normalize();
	const float maxPitch = Math::DegToRad(m_param->maxPitch);
	outAngle = max(-maxPitch, min(asinf(max(-1.0f, min(aim.y, 1.0f))), maxPitch));
	return true;
}

Matrix AimPose::ToRootSpace(const Matrix& worldRotation) const
{
	// 骨のワールド行列 ＝ ルートの骨から見た行列 × モデルのワールド行列（Skeleton::Update）。
	// なので、ルートから見た空間での回転 ＝ ワールド行列 × ワールドでの回転 × ワールド行列の逆（位置は除く）
	Matrix world = m_model->GetWorldMatrix(0);
	world.m[3][0] = 0.0f;
	world.m[3][1] = 0.0f;
	world.m[3][2] = 0.0f;
	Matrix worldInverse;
	worldInverse.Inverse(world);
	return world * worldRotation * worldInverse;
}

void AimPose::Apply(const Vector3& bodyForward, const Vector3& aimDirection)
{
	if (m_weight <= 0.0f || m_bones.empty())
	{
		return;
	}

	Vector3 pitchAxis;
	float pitchAngle = 0.0f;
	const bool hasPitch = CalcPitch(bodyForward, aimDirection, pitchAxis, pitchAngle);

	// エンジンがアニメーションを進めた後の骨のローカル行列は、親から見た行列ではなく「ルートの骨から見た行列」になっている
	// （AnimationPlayController::CalcBoneMatrixInRootBoneSpace）。構えの tka の行列は「親から見た行列」なので、そのままでは混ぜられない。
	// そこで、骨ごとに「親から見た行列」で混ぜてから、親の（書き換えた後の）行列をかけて、ルートの骨から見た行列に戻す
	for (UpperBone& upper : m_bones)
	{
		upper.original = upper.bone->GetLocalMatrix();
	}

	for (UpperBone& upper : m_bones)
	{
		// 親の行列: 書き換える前（今のアニメーション）と、書き換えた後（構えを混ぜた後）
		// 根元の骨の親（腰）は書き換えないので、どちらも今のアニメーションの行列
		Matrix parentOriginal = Matrix::Identity;
		Matrix parentBlended = Matrix::Identity;
		if (upper.parentIndex == NO_PARENT)
		{
			if (m_rootParent != nullptr)
			{
				parentOriginal = m_rootParent->GetLocalMatrix();
			}
			parentBlended = parentOriginal;
		}
		else
		{
			parentOriginal = m_bones[upper.parentIndex].original;
			parentBlended = m_bones[upper.parentIndex].blended;
		}

		// 今のアニメーションでの「親から見た行列」＝ ルートから見た行列 × 親のルートから見た行列の逆
		Matrix parentInverse;
		parentInverse.Inverse(parentOriginal);
		const Matrix runLocal = upper.original * parentInverse;

		const Matrix blendedLocal = BlendMatrix(runLocal, upper.aimLocal, m_weight);
		upper.blended = blendedLocal * parentBlended;

		// 上下に狙う角度のうち受け持つ分だけ、この骨を自分の位置を中心に回す。
		// 子の骨は、この後で親（この骨）の行列をかけるので、一緒に傾く
		if (hasPitch && upper.pitchRate > 0.0f)
		{
			Matrix worldRotation;
			worldRotation.MakeRotationAxis(pitchAxis, pitchAngle * upper.pitchRate * m_weight);
			const Vector3 pivot(upper.blended.m[3][0], upper.blended.m[3][1], upper.blended.m[3][2]);
			Matrix toPivot;
			toPivot.MakeTranslation(pivot * -1.0f);
			Matrix fromPivot;
			fromPivot.MakeTranslation(pivot);
			upper.blended = upper.blended * toPivot * ToRootSpace(worldRotation) * fromPivot;
		}

		upper.bone->SetLocalMatrix(upper.blended);
	}
}
