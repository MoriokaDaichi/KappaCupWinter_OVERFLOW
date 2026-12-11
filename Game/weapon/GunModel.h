#pragma once

/** 手に持つ銃の見た目。毎フレーム、手の骨に合わせて置く（弾を撃つ処理は Gun）。BattleCharacter が持つ（銃と手の骨の両方があるときだけ） */
class GunModel
{
public:
	/** モデルを読み込む */
	void Init();
	/** 手の骨の行列（向き）と、握る位置（手のひら）に合わせる。骨が動いた後に呼ぶ */
	void Update(const Matrix& handBone, const Vector3& gripPosition);
	/** 描く */
	void Draw(RenderContext& rc);
	/** 銃口の位置（最後に Update したときの、ワールドの位置） */
	Vector3 GetMuzzlePosition() const;

private:
	ModelRender m_model;	///< 銃のモデル（原点はグリップの中央、銃口は体と同じ前向き）
	Vector3 m_position = Vector3::Zero;				///< 最後に置いた位置（グリップ）
	Quaternion m_rotation = Quaternion::Identity;	///< 最後に置いた向き
};
