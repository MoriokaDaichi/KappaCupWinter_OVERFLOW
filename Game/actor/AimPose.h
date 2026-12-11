#pragma once
#include "param/GameParam.h"
#include <vector>

/**
 * 撃っている間、上半身だけを構えの姿勢（shoot.tka の 1 つの時刻）に変える係
 * k2Engine は 1 つのアニメーションを全身に流す作りで、上半身だけを重ねる仕組みがない。
 * そこで、エンジンがアニメーションを進めた後に、上半身の骨の行列を書き換える。
 * 腰から下は今のアニメーション（走る・落ちるなど）のままなので、足が止まって滑らない
 * JSON の animation に aimPose を書いたキャラだけが持つ（BattleCharacter が作る）
 */
class AimPose
{
public:
	/** 構えの姿勢を読み、上半身の骨を探しておく（InitCharacter の後に呼ぶ） */
	void Init(ModelRender& model, const CharacterParam::Animation::AimPose& param);
	/** 毎フレーム。構えるなら、構えの重みを 1 へ、構えないなら 0 へ近づける */
	void Update(const bool isAiming);
	/**
	 * 上半身の骨を構えに書き換える。ModelRender::Update でアニメーションを進めた後に呼ぶ
	 * @param bodyForward 体の前向き（ワールド。水平でなくてもよい）
	 * @param aimDirection 狙いの向き（ワールド）。上下の角度だけ、上半身を傾けて銃を向ける
	 */
	void Apply(const Vector3& bodyForward, const Vector3& aimDirection);

private:
	/** 根元の骨とその先の骨を、親が先になる順に m_bones へ入れる */
	void CollectBones(Bone* bone, const int parentIndex);
	/**
	 * 上下に狙う角度だけ上半身を傾けるための、回す軸（ワールド）と角度（ラジアン。上へ向けるときが正）を出す
	 * @return 傾けないときは false
	 */
	bool CalcPitch(const Vector3& bodyForward, const Vector3& aimDirection, Vector3& outAxis, float& outAngle) const;
	/** ワールドでの回転を、ルートの骨から見た空間での回転に直す（モデルのワールド行列の拡大・回転・反転を打ち消す） */
	Matrix ToRootSpace(const Matrix& worldRotation) const;

private:
	/** 書き換える骨 1 本分 */
	struct UpperBone
	{
		Bone* bone = nullptr;				///< 骨（モデルが持っているものを借りている）
		int parentIndex = NO_PARENT;		///< 親の骨が m_bones の何番目か（根元の骨は NO_PARENT。親は書き換えない骨）
		float pitchRate = 0.0f;				///< 上下に狙う角度のうち、この骨が受け持つ割合（傾けない骨は 0）
		Matrix aimLocal;					///< 構えの姿勢での、親の骨から見た行列
		Matrix original;					///< 今のフレームの、書き換える前の行列（ルートの骨から見た行列）
		Matrix blended;						///< 書き換えた後の行列（ルートの骨から見た行列。子の骨の計算に使う）
	};

	static constexpr int NO_PARENT = -1;	///< 親の骨が書き換えない骨（腰）であることを表す番号
	static constexpr int INVALID_BONE_ID = -1;	///< 骨が見つからないときの番号（エンジンの FindBoneID がこの値を返す）

	static constexpr float MIN_HORIZONTAL_LENGTH = 0.001f;	///< 体の前向きの水平の長さがこれより短い（真上・真下を向いている）ときは傾けない

	const CharacterParam::Animation::AimPose* m_param = nullptr;	///< 調整用の値（キャラの JSON の animation.aimPose）
	const ModelRender* m_model = nullptr;	///< 骨を書き換えるモデル（ワールド行列を見る。BattleCharacter のものを借りている）
	std::vector<UpperBone> m_bones;			///< 書き換える骨（親が先に並ぶ）
	Bone* m_rootParent = nullptr;			///< 根元の骨の親（腰。書き換えない。根元の骨がルートなら nullptr）
	float m_weight = 0.0f;					///< 構えの重み（0 で今のアニメーションのまま、1 で構えそのもの）
};
