#include "stdafx.h"
#include "scene/ResultSpeedGraph.h"

namespace
{
	const Vector4 AXIS_TEXT_COLOR(0.0f, 0.9f, 1.0f, 0.7f);	///< 目盛りの文字の色（見出しのシアンを少し薄く）
	constexpr int TEXT_BUFFER_SIZE = 16;					///< 目盛りの文字を作るときの入れ物の大きさ
}

void ResultSpeedGraph::Init(const float width, const float height)
{
	m_width = width;
	m_height = height;
	m_graphData.aspect = width / max(height, 1.0f);

	SpriteInitData initData;
	// Sprite はテクスチャがないと作れないので、仮の照準の画像を渡しておく（シェーダーでは使わない。HudShape と同じ）
	initData.m_ddsFilePath[0] = "Assets/sprite/debug/debug_crosshair.DDS";
	initData.m_fxFilePath = "Assets/shader/resultGraph.fx";
	initData.m_width = static_cast<UINT>(width);
	initData.m_height = static_cast<UINT>(height);
	initData.m_expandConstantBuffer = &m_graphData;
	initData.m_expandConstantBufferSize = sizeof(m_graphData);
	initData.m_alphaBlendMode = AlphaBlendMode_Trans;
	m_sprite.Init(initData);

	char text[TEXT_BUFFER_SIZE];
	for (int i = 0; i < LEVEL_LABEL_COUNT; i++)
	{
		sprintf_s(text, "LV%d", i + 1);
		m_levelLabels[i].Init(static_cast<int>(strlen(text)), AXIS_TEXT_HEIGHT, HudText::Align::Right);
		m_levelLabels[i].SetText(text);
		m_levelLabels[i].SetColor(AXIS_TEXT_COLOR);
	}
	for (int i = 0; i < TIME_LABEL_COUNT; i++)
	{
		// 0:00 から、クリアのタイムまでを等しく分ける（秒は切り捨て）
		const float time = m_totalTime * i / (TIME_LABEL_COUNT - 1);
		const int minutes = static_cast<int>(time / SECONDS_PER_MINUTE);
		const int seconds = static_cast<int>(time - minutes * SECONDS_PER_MINUTE);
		sprintf_s(text, "%d:%02d", minutes, seconds);
		m_timeLabels[i].Init(static_cast<int>(strlen(text)), AXIS_TEXT_HEIGHT, HudText::Align::Center);
		m_timeLabels[i].SetText(text);
		m_timeLabels[i].SetColor(AXIS_TEXT_COLOR);
	}
}

void ResultSpeedGraph::SetHistory(const std::vector<float>& levelHistory, const float totalTime)
{
	m_totalTime = totalTime;

	const int historyCount = static_cast<int>(levelHistory.size());
	const int sampleCount = min(historyCount, SAMPLE_COUNT);
	m_graphData.sampleCount = static_cast<float>(sampleCount);

	for (int i = 0; i < sampleCount; i++)
	{
		// i 番目の点は、記録の [begin, end) の平均（記録が SAMPLE_COUNT 以下なら 1 つずつそのまま）
		const int begin = i * historyCount / sampleCount;
		const int end = max((i + 1) * historyCount / sampleCount, begin + 1);
		float sum = 0.0f;
		for (int j = begin; j < end; j++)
		{
			sum += levelHistory[j];
		}
		const float level = sum / static_cast<float>(end - begin);
		m_graphData.values[i] = max(0.0f, min((level - MIN_LEVEL) / (MAX_LEVEL - MIN_LEVEL), 1.0f));
	}
}

void ResultSpeedGraph::Update(const Vector2& screenPos, const float revealRate)
{
	m_graphData.revealRate = revealRate;
	m_graphData.time += g_gameTime->GetFrameDeltaTime();
	m_sprite.Update(Vector3(screenPos.x, screenPos.y, 0.0f), Quaternion::Identity, Vector3::One);

	// 目盛りの文字を、シェーダーが引く線の位置にそろえる（板の端から PAD_RATE × 高さ だけ内側がグラフ）
	const float pad = PAD_RATE * m_height;
	const float boardLeft = screenPos.x - m_width * 0.5f;
	const float boardBottom = screenPos.y - m_height * 0.5f;
	const float plotLeft = boardLeft + pad;
	const float plotBottom = boardBottom + pad;
	const float plotWidth = m_width - pad * 2.0f;
	const float plotHeight = m_height - pad * 2.0f;

	for (int i = 0; i < LEVEL_LABEL_COUNT; i++)
	{
		// LV(i+1) は下から (i+1 - MIN_LEVEL) / (MAX_LEVEL - MIN_LEVEL) の高さ（シェーダーの点線と同じ）
		const float rate = (i + 1 - MIN_LEVEL) / (MAX_LEVEL - MIN_LEVEL);
		m_levelLabels[i].SetPosition(Vector2(boardLeft - LEVEL_LABEL_GAP, plotBottom + plotHeight * rate));
	}
	for (int i = 0; i < TIME_LABEL_COUNT; i++)
	{
		const float rate = static_cast<float>(i) / (TIME_LABEL_COUNT - 1);
		m_timeLabels[i].SetPosition(Vector2(plotLeft + plotWidth * rate, boardBottom - TIME_LABEL_GAP));
	}
}

void ResultSpeedGraph::Draw()
{
	g_renderingEngine->AddRenderObject(this);

	for (HudText& label : m_levelLabels)
	{
		label.Draw();
	}
	// 時間の目盛りは、線がそこまで伸びたら出す
	for (int i = 0; i < TIME_LABEL_COUNT; i++)
	{
		if (m_graphData.revealRate >= static_cast<float>(i) / (TIME_LABEL_COUNT - 1))
		{
			m_timeLabels[i].Draw();
		}
	}
}
