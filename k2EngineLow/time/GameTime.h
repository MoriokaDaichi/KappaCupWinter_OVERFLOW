
#pragma once

#include "Stopwatch.h"
#include <queue>

namespace nsK2EngineLow {

	class K2EngineLow;

	/// <summary>
	/// ゲームの時間を管理するクラス。
	/// シングルトンパターンで設計されています。
	/// </summary>
	class GameTime  {
		
	public:
		GameTime()
		{
		}
		~GameTime()
		{
		}
		/// <summary>
		/// 1フレームの経過時間を固定化させます。
		/// </summary>
		/// <remark>
		/// どんな時にこれを使うのか？
		/// 例えば、完全同期型のオンラインマルチプレイなど。
		/// 完全同期型のオンラインゲームでは、各クライアント間でゲームの進行速度を一致させる必要があります。
		/// ですので、可変フレームレートでなく、固定フレームレートでゲームを作ります。
		/// そのような場合にゲーム時間を固定化させてください。
		/// </remark>
		/// <param name="fixedFrameDeltaTime"></param>
		void EnableFixedFrameDeltaTime(float fixedFrameDeltaTime)
		{
			m_fixedFrameDeltaTime = fixedFrameDeltaTime;
			m_isFixedFrameDeltaTime = true;
		}
		/// <summary>
		/// 1フレームの経過時間の固定化を解除します。
		/// </summary>
		void DisableFixedFrameDeltaTime()
		{
			m_isFixedFrameDeltaTime = false;
		}
		
		/// <summary>
		/// 1フレームの経過時間を取得(単位・秒)
		/// </summary>
		/// <returns></returns>
		const float GetFrameDeltaTime() const
		{
			if (m_isFixedFrameDeltaTime) {
				// 1フレームの経過時間が固定化されている。
				return m_fixedFrameDeltaTime;
			}
			
			return m_frameDeltaTime;
			// return 1.0f / 60.0f;
		}

		/// <summary>
		/// 固定化も平均も 1/30 秒の上限もかけていない、前のフレームの本当の経過時間を取得（単位・秒）。
		/// 上限は MAX_REAL_FRAME_DELTA_TIME（ウィンドウを動かしたときなどに飛ばないため）。
		/// 読み込みで重いフレームがあっても、演出が遅れないように使う
		/// </summary>
		const float GetRealFrameDeltaTime() const
		{
			// ウィンドウをつかんで動かしたときなどに、何秒も飛ばないように上限だけかける
			return min(m_realFrameDeltaTime, MAX_REAL_FRAME_DELTA_TIME);
		}

		/// <summary>
		/// 1フレームの経過時間をキューにプッシュする
		/// </summary>
		/// <param name="deltaTime">経過時間</param>
		void PushFrameDeltaTime(float deltaTime)
		{
			m_realFrameDeltaTime = deltaTime;
			m_frameDeltaTimeQue.push_back(deltaTime);
			if (m_frameDeltaTimeQue.size() > 30.0f) {
				float totalTime = 0.0f;
				for (auto time : m_frameDeltaTimeQue) {
					totalTime += time;
				}
				//平均値をとる。
				m_frameDeltaTime = min(1.0f / 30.0f, totalTime / m_frameDeltaTimeQue.size());
				m_frameDeltaTimeQue.pop_front();
			}
		}
		/// <summary>
		/// 計測開始
		/// </summary>
		/// <remark>
		/// 本関数はエンジン内でのみ使用します。
		/// ユーザーは使用しないでください。
		/// </remark>
		void BeginMeasurement()
		{
			//計測開始。
			m_sw.Start();
		}
		/// <summary>
		/// 計測終了
		/// </summary>
		/// <remark>
		/// 本関数はエンジン内でのみ使用します。
		/// ユーザーは使用しないでください。
		/// </remark>
		void EndMeasurement()
		{
			m_sw.Stop();
			PushFrameDeltaTime(static_cast<float>(m_sw.GetElapsed()));
		}
	private:
		static constexpr float MAX_REAL_FRAME_DELTA_TIME = 0.25f;	// 本当の経過時間の上限（秒）

		friend class K2EngineLow;
		Stopwatch m_sw;
		std::list<float> m_frameDeltaTimeQue;
		float		m_frameDeltaTime = 1.0f / 60.0f;	// 1フレームの経過時間。
		float		m_realFrameDeltaTime = 1.0f / 60.0f;	// 平均も上限もかけていない、前のフレームの本当の経過時間。
		bool		m_isFixedFrameDeltaTime = false;		// 1フレームの経過時間を固定化する。
		float		m_fixedFrameDeltaTime = 1.0f / 60.0f;	// 固定経過時間。
	};
}