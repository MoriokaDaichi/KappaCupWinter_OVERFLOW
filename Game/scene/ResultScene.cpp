#include "stdafx.h"
#include "scene/ResultScene.h"

#include "input/InputManager.h"
#include "param/GameParam.h"
#include "scene/Fade.h"
#include "scene/TitleScene.h"
#include "sound/GameSound.h"

namespace
{
	/** ランクの文字の色（色は result.json の screen の rankSColor など） */
	const Vector4& RankColor(const char rank, const ResultParam::Screen& param)
	{
		switch (rank)
		{
		case 'S':	return param.rankSColor;
		case 'A':	return param.rankAColor;
		case 'B':	return param.rankBColor;
		default:	return param.rankOtherColor;
		}
	}

	constexpr float SECONDS_PER_MINUTE = 60.0f;		///< 1 分の秒数
	constexpr int TEXT_BUFFER_SIZE = 32;			///< 数字を文字にするときの入れ物の大きさ（HudText の 1 行の上限と同じ）

	/** タイム（秒）を「00:00.00」の文字にする */
	std::string MakeTimeText(const float time)
	{
		const int minutes = static_cast<int>(time / SECONDS_PER_MINUTE);
		const float seconds = time - minutes * SECONDS_PER_MINUTE;
		char text[TEXT_BUFFER_SIZE];
		sprintf_s(text, "%02d:%05.2f", minutes, seconds);
		return text;
	}

	/** 速度 Lv を「LV 0.0」の文字にする */
	std::string MakeLevelText(const float level)
	{
		char text[TEXT_BUFFER_SIZE];
		sprintf_s(text, "LV %.1f", level);
		return text;
	}

	/** 倒した数を文字にする */
	std::string MakeDefeatText(const int defeatCount)
	{
		char text[TEXT_BUFFER_SIZE];
		sprintf_s(text, "%d", defeatCount);
		return text;
	}

	/** text の長さで HudText を作って、文字と色を入れる */
	void InitText(HudText& hudText, const char* text, const float height, const HudText::Align align, const Vector4& color)
	{
		hudText.Init(static_cast<int>(strlen(text)), height, align);
		hudText.SetText(text);
		hudText.SetColor(color);
	}
}

void ResultScene::SetResult(const float clearTime, const float averageLevel, const int defeatCount, const std::vector<float>& levelHistory, const bool isCleared)
{
	m_clearTime = clearTime;
	m_averageLevel = averageLevel;
	m_defeatCount = defeatCount;
	m_isCleared = isCleared;
	m_graph.SetHistory(levelHistory, clearTime);
}

char ResultScene::CalcRank() const
{
	// 突破できなかったら、タイムや速さにかかわらず F
	if (!m_isCleared)
	{
		return 'F';
	}

	const ResultParam& param = nsGameParam::Get().result;

	// タイムの点: timeBest 以下で 1、timeWorst 以上で 0、その間はまっすぐ
	const float timeRange = max(param.timeWorst - param.timeBest, 0.001f);
	const float timePoint = max(0.0f, min((param.timeWorst - m_clearTime) / timeRange, 1.0f));
	// 速度 Lv の点: Lv1 で 0、Lv5 で 1
	const float levelPoint = max(0.0f, min((m_averageLevel - MIN_LEVEL) / (MAX_LEVEL - MIN_LEVEL), 1.0f));
	const float score = timePoint * param.timeWeight + levelPoint * (1.0f - param.timeWeight);

	if (score >= param.rankS) { return 'S'; }
	if (score >= param.rankA) { return 'A'; }
	if (score >= param.rankB) { return 'B'; }
	return 'C';
}

float ResultScene::CalcCountRate(const int row) const
{
	const float appearTime = m_screenParam.firstRowTime + m_screenParam.rowInterval * row;
	const float rate = max(0.0f, min((m_time - appearTime) / m_screenParam.countTime, 1.0f));
	// 終わりに近いほどゆっくりにする（ease-out。1 - (1 - rate)^3）。最後に数字が落ち着いて見える
	const float rest = 1.0f - rate;
	return 1.0f - rest * rest * rest;
}

void ResultScene::UpdateCountUp()
{
	// 行の数え上げの最終の値の文字数は、Start で作った HudText の長さ（途中の値はそれより長くならない）
	m_timeValue.SetText(MakeTimeText(m_clearTime * CalcCountRate(0)).c_str());
	m_levelValue.SetText(MakeLevelText(MIN_LEVEL + (m_averageLevel - MIN_LEVEL) * CalcCountRate(1)).c_str());
	// 0.5 を足して四捨五入する（最後に必ず倒した数ちょうどになるように）
	m_defeatValue.SetText(MakeDefeatText(static_cast<int>(m_defeatCount * CalcCountRate(2) + 0.5f)).c_str());

	// 数え終わった行があれば、音を鳴らす（同じフレームに何行終わっても 1 回）
	int countedRows = 0;
	bool isCounting = false;
	for (int row = 0; row < ROW_COUNT; row++)
	{
		const float appearTime = m_screenParam.firstRowTime + m_screenParam.rowInterval * row;
		if (m_time >= appearTime + m_screenParam.countTime)
		{
			countedRows++;
		}
		else if (m_time >= appearTime)
		{
			isCounting = true;
		}
	}

	// 数えている行がある間は、result.json の screen.countTickInterval ごとに「カチ」と鳴らす（数字が回っているのが耳でも分かるように）
	m_countTickTimer -= g_gameTime->GetFrameDeltaTime();
	if (isCounting && m_countTickTimer <= 0.0f)
	{
		m_countTickTimer = m_screenParam.countTickInterval;
		nsSound::Play(EnSound::ResultCount);
	}
	if (countedRows > m_countedRows)
	{
		m_countedRows = countedRows;
		nsSound::Play(EnSound::Hit);
	}
}

bool ResultScene::Start()
{
	m_fade = FindGO<Fade>(Fade::NAME);
	if (m_fade != nullptr)
	{
		m_fade->StartFadeIn(m_screenParam.fadeTime);
	}

	m_rank = CalcRank();

	m_back.Init("Assets/shader/sceneBack.fx", UI_SPACE_WIDTH, UI_SPACE_HEIGHT);
	m_rankBox.Init("Assets/shader/resultRank.fx", m_screenParam.rankBoxWidth, m_screenParam.rankBoxHeight);

	// HudText は 1 つに 32 文字まで
	InitText(m_header, "RESULT", m_screenParam.headerHeight, HudText::Align::Left, m_screenParam.headerColor);
	if (m_isCleared)
	{
		InitText(m_sub, "FIREWALL BREACHED", m_screenParam.subHeight, HudText::Align::Left, m_screenParam.subColor);
	}
	else
	{
		InitText(m_sub, "ACCESS DENIED // BREACH FAILED", m_screenParam.subHeight, HudText::Align::Left, m_screenParam.failSubColor);
	}
	InitText(m_timeLabel, "TIME", m_screenParam.labelHeight, HudText::Align::Left, m_screenParam.labelColor);
	InitText(m_levelLabel, "AVG SPEED LV", m_screenParam.labelHeight, HudText::Align::Left, m_screenParam.labelColor);
	InitText(m_defeatLabel, "DEFEATS", m_screenParam.labelHeight, HudText::Align::Left, m_screenParam.labelColor);
	InitText(m_rankLabel, "RANK", m_screenParam.rankLabelHeight, HudText::Align::Center, m_screenParam.goldColor);
	InitText(m_press, "PRESS [A] TITLE", m_screenParam.pressHeight, HudText::Align::Center, m_screenParam.pressColor);
	InitText(m_graphLabel, "SPEED LV", m_screenParam.labelHeight, HudText::Align::Left, m_screenParam.labelColor);

	// 値は最終の値で作る（HudText の文字数がその長さになる。数え上げの途中の文字は UpdateCountUp で入れ直す）
	InitText(m_timeValue, MakeTimeText(m_clearTime).c_str(), m_screenParam.valueHeight, HudText::Align::Right, m_screenParam.valueColor);
	InitText(m_levelValue, MakeLevelText(m_averageLevel).c_str(), m_screenParam.valueHeight, HudText::Align::Right, m_screenParam.valueColor);
	InitText(m_defeatValue, MakeDefeatText(m_defeatCount).c_str(), m_screenParam.valueHeight, HudText::Align::Right, m_screenParam.valueColor);

	m_graph.Init(m_screenParam.valueRightX - m_screenParam.graphLeftX, m_screenParam.graphHeight);

	const char rankText[2] = { m_rank, '\0' };
	InitText(m_rankLetter, rankText, m_screenParam.rankLetterHeight, HudText::Align::Center, RankColor(m_rank, m_screenParam));

	return true;
}

void ResultScene::Update()
{
	InputManager& input = InputManager::GetInstance();
	input.Update();
	m_time += g_gameTime->GetFrameDeltaTime();

	const bool isDecide = input.IsTrigger(EnInputAction::Jump) || input.IsTrigger(EnInputAction::Pause);
	// 演出の途中で押したら、ランクを押すところまで飛ばす（何度も遊ぶ人を待たせないため。数え終わりの音は鳴らさない）
	if (isDecide && m_time < m_screenParam.rankTime)
	{
		m_time = m_screenParam.rankTime;
		m_countedRows = ROW_COUNT;
	}
	UpdateCountUp();

	// ランクを押した瞬間に音を鳴らす（押したことが耳でも分かるように）
	if (!m_isStamped && m_time >= m_screenParam.rankTime + m_screenParam.stampTime)
	{
		m_isStamped = true;
		nsSound::Play(EnSound::ResultRank);
	}

	const bool canInput = m_time >= m_screenParam.inputTime;
	if (!m_isLeaving && canInput && isDecide)
	{
		m_isLeaving = true;
		if (m_fade != nullptr)
		{
			m_fade->StartFadeOut(m_screenParam.fadeTime);
		}
	}

	// BGM は、黒くなってタイトルへ移るまで鳴らす
	const bool isLeft = m_isLeaving && (m_fade == nullptr || m_fade->IsBlack());
	nsSound::SetLoop(EnSound::ResultBgm, !isLeft);

	if (isLeft)
	{
		NewGO<TitleScene>(0, "title");
		DeleteGO(this);
	}
}

void ResultScene::DrawRow(HudText& label, HudText& value, const float y, const float appearTime)
{
	if (m_time < appearTime)
	{
		return;
	}
	label.SetPosition(Vector2(m_screenParam.leftX, y + m_screenParam.labelHeight));
	value.SetPosition(Vector2(m_screenParam.valueRightX, y - m_screenParam.labelHeight * 0.5f));
	label.Draw();
	value.Draw();
}

void ResultScene::Render(RenderContext& rc)
{
	m_back.Update(Vector2::Zero, m_screenParam.gridColor, m_screenParam.gridSpeed);
	m_back.Draw();

	m_header.SetPosition(Vector2(m_screenParam.leftX, m_screenParam.headerY));
	m_header.Draw();
	m_sub.SetPosition(Vector2(m_screenParam.leftX, m_screenParam.subY));
	m_sub.Draw();

	DrawRow(m_timeLabel, m_timeValue, m_screenParam.rowTopY, m_screenParam.firstRowTime);
	DrawRow(m_levelLabel, m_levelValue, m_screenParam.rowTopY - m_screenParam.rowSpacing, m_screenParam.firstRowTime + m_screenParam.rowInterval);
	DrawRow(m_defeatLabel, m_defeatValue, m_screenParam.rowTopY - m_screenParam.rowSpacing * 2.0f, m_screenParam.firstRowTime + m_screenParam.rowInterval * 2.0f);

	// 速度グラフ: 左から右へ線を伸ばす（終わりに近いほどゆっくり）
	if (m_time >= m_screenParam.graphTime)
	{
		const float drawRate = min((m_time - m_screenParam.graphTime) / m_screenParam.graphDrawTime, 1.0f);
		const float rest = 1.0f - drawRate;
		m_graphLabel.SetPosition(Vector2(m_screenParam.leftX, m_screenParam.graphLabelY));
		m_graphLabel.Draw();
		m_graph.Update(Vector2((m_screenParam.graphLeftX + m_screenParam.valueRightX) * 0.5f, m_screenParam.graphY), 1.0f - rest * rest);
		m_graph.Draw();
	}

	// ランク: 大きいところから縮んで押され、押した瞬間に枠が白く光る
	if (m_time >= m_screenParam.rankTime)
	{
		const float stampRate = min((m_time - m_screenParam.rankTime) / m_screenParam.stampTime, 1.0f);
		const float scale = m_screenParam.stampScale + (1.0f - m_screenParam.stampScale) * stampRate;
		const float flash = (stampRate >= 1.0f) ? max(0.0f, 1.0f - (m_time - m_screenParam.rankTime - m_screenParam.stampTime) / m_screenParam.flashTime) : 0.0f;

		m_rankBox.Update(Vector2(m_screenParam.rankX, m_screenParam.rankY), Vector4(m_screenParam.goldColor.x, m_screenParam.goldColor.y, m_screenParam.goldColor.z, stampRate), flash, 0.0f, m_screenParam.rankBoxHeight / m_screenParam.rankBoxWidth);
		m_rankBox.Draw();
		m_rankLabel.SetPosition(Vector2(m_screenParam.rankX, m_screenParam.rankY + m_screenParam.rankLabelY));
		m_rankLabel.Draw();
		m_rankLetter.SetPosition(Vector2(m_screenParam.rankX, m_screenParam.rankY + m_screenParam.rankLetterY * scale), scale);
		m_rankLetter.Draw();
	}

	if (m_time >= m_screenParam.inputTime)
	{
		const float blink = m_isLeaving ? 1.0f : 0.55f + 0.45f * sinf(m_time * m_screenParam.blinkSpeed);
		m_press.SetColor(Vector4(m_screenParam.pressColor.x, m_screenParam.pressColor.y, m_screenParam.pressColor.z, blink));
		m_press.SetPosition(Vector2(0.0f, m_screenParam.pressY));
		m_press.Draw();
	}
}
