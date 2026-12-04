#include "stdafx.h"
#include "scene/TitleArms.h"

namespace
{
	const char* const MODEL_FILE = "Assets/modelData/player/title_arms_anim.tkm";
	const char* const SKELETON_FILE = "Assets/modelData/player/title_arms_anim.tks";

	/** TitleArms::Clip と同じ並びのファイル（流し方は CLIP_LOOPS） */
	const char* const CLIP_FILES[] = {
		"Assets/animData/player/title_hold.tka",
		"Assets/animData/player/title_swipe.tka",
		"Assets/animData/player/title_swipe_back.tka",
	};
	/** くり返すか（持っているだけはくり返し、スワイプは 1 回で止める。止めると最後の形（持っている形）のまま） */
	const bool CLIP_LOOPS[] = { true, false, false };

	/**
	 * 動かす親指の先の骨（Blender の pose_title_anim.py の SWIPE_SIDE と合わせる）
	 * エンジンではモデルが左右反転して映るので、画面の右に映るのは「Left」の手
	 */
	const wchar_t* const THUMB_TIP_BONE = L"mixamorig:LeftHandThumb4";
}

void TitleArms::Init(const Quaternion& rotation)
{
	static_assert(ARRAYSIZE(CLIP_FILES) == CLIP_NUM, "CLIP_FILES の数を Clip と合わせてください");
	static_assert(ARRAYSIZE(CLIP_LOOPS) == CLIP_NUM, "CLIP_LOOPS の数を Clip と合わせてください");

	m_rotation = rotation;
	m_skeleton.Init(SKELETON_FILE);
	for (int i = 0; i < CLIP_NUM; i++)
	{
		m_clips[i].Load(CLIP_FILES[i]);
		m_clips[i].SetLoopFlag(CLIP_LOOPS[i]);
	}
	m_animation.Init(m_skeleton, m_clips.data(), CLIP_NUM);

	// 腕と手は、ゲームの主人公と同じテクスチャに、上からの光とふちのシアンの光を足して描く（titleArms.fx）
	// 骨のある頂点は VSMainSkin（ボーン行列で動かす）、ない頂点は VSMain で描く
	ModelInitData data;
	data.m_tkmFilePath = MODEL_FILE;
	data.m_fxFilePath = "Assets/shader/titleArms.fx";
	data.m_vsSkinEntryPointFunc = "VSMainSkin";
	data.m_skeleton = &m_skeleton;
	data.m_colorBufferFormat[0] = DXGI_FORMAT_R16G16B16A16_FLOAT;
	// Z が上のモデルだが「Y が上」として読み、起こす回転は自分で掛ける（TitleScene の端末・背景と同じ扱い）
	data.m_modelUpAxis = enModelUpAxisY;
	m_model.Init(data);

	m_thumbTipBoneId = m_skeleton.FindBoneID(THUMB_TIP_BONE);
	K2_ASSERT(m_thumbTipBoneId != INVALID_BONE_ID, "親指の先の骨が見つかりません");

	Play(Clip::Hold);
	Update(0.0f);
}

void TitleArms::Play(const Clip clip)
{
	m_animation.Play(static_cast<int>(clip), INTERPOLATE_TIME);
}

void TitleArms::Update(const float dt)
{
	m_model.UpdateWorldMatrix(Vector3::Zero, m_rotation, Vector3::One);
	// アニメーションで骨の形（親から見た行列）を決めてから、ワールド行列を掛けて骨の行列を作る
	m_animation.Progress(dt);
	m_skeleton.Update(m_model.GetWorldMatrix());
}

void TitleArms::Draw()
{
	g_renderingEngine->AddRenderObject(this);
}

Vector3 TitleArms::GetThumbTipPosition() const
{
	if (m_thumbTipBoneId == INVALID_BONE_ID)
	{
		return Vector3::Zero;
	}
	// 骨のワールド行列の 4 行目が位置（Skeleton::Update でワールド行列まで掛けてある）
	const Matrix& m = m_skeleton.GetBone(m_thumbTipBoneId)->GetWorldMatrix();
	return Vector3(m.m[3][0], m.m[3][1], m.m[3][2]);
}
