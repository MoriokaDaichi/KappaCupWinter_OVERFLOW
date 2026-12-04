#pragma once
#include <array>

/**
 * タイトルの、端末を持つ主人公の腕と手（骨入り。title_arms_anim.tkm・.tks）と、そのアニメーション（持っているだけ・親指のスワイプ）
 * エンジンの ModelRender は「自分のシェーダーで forward 描画」と「骨のアニメーション」を一緒に使えないので、
 * StageRenderer と同じく Model を直接持ち、Skeleton と Animation も自分で持って動かす（シェーダーは titleArms.fx の VSMainSkin）
 * 作り方は D:\my\05_Assets\02_OVERFLOW\title の pose_title_anim.py（Blender）→ anim\max\job_title_anim.ms（3ds Max）
 * TitleScene が値で持ち、毎フレーム Update と Draw を呼ぶ
 */
class TitleArms : public IRenderer
{
public:
	/** アニメーションの種類（CLIP_FILES と同じ並び） */
	enum class Clip : int
	{
		Hold,		///< 端末を持っているだけ（くり返す）
		Swipe,		///< 画面の右の手の親指を画面に当て、下から上へ滑らせて戻す（ロゴの画面 → メニュー）
		SwipeBack,	///< 親指を上へ運び、上から下へ滑らせて戻す（メニュー → ロゴの画面）
		Num
	};

	/** モデル・骨・アニメーションを読む。rotation はモデルを起こす回転（Z が上のモデルを Y が上へ） */
	void Init(const Quaternion& rotation);
	/** clip を最初から流す（今の姿勢から少しの時間で混ぜてつなぐ） */
	void Play(const Clip clip);
	/** アニメーションを dt 秒進め、骨の行列を作り直す。タイトルの時間（本当の経過時間）で進めたいので、dt は呼ぶ側が渡す */
	void Update(const float dt);
	/** 描く予約をする（毎フレーム呼ぶ） */
	void Draw();
	/** 今のアニメーションを流し終えたか（くり返すものは終わらない） */
	bool IsPlaying() const { return m_animation.IsPlaying(); }
	/** 動かす親指（画面の右の手）の先の、ゲームの座標での位置。Update の後に呼ぶ */
	Vector3 GetThumbTipPosition() const;

private:
	/** forward 描画のときに呼ばれる */
	void OnForwardRender(RenderContext& rc) override { m_model.Draw(rc); }

private:
	static constexpr int CLIP_NUM = static_cast<int>(Clip::Num);	///< アニメーションの数
	static constexpr float INTERPOLATE_TIME = 0.08f;				///< 次のアニメーションへ混ぜてつなぐ秒数（短くして、押した瞬間に動き出して見えるように）
	static constexpr int INVALID_BONE_ID = -1;						///< 骨が見つからないことを表す番号

	Model m_model;									///< 腕と手（骨で頂点を動かす）
	Skeleton m_skeleton;							///< 骨
	Animation m_animation;							///< 骨の動き
	std::array<AnimationClip, CLIP_NUM> m_clips;	///< アニメーションのデータ
	Quaternion m_rotation;							///< モデルを起こす回転
	int m_thumbTipBoneId = INVALID_BONE_ID;			///< 動かす親指の先の骨の番号
};
