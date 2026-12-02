#include "stdafx.h"
#include "scene/ResultScene.h"

#include "input/InputManager.h"
#include "param/GameParam.h"
#include "scene/Fade.h"
#include "scene/TitleScene.h"
#include "sound/GameSound.h"

namespace
{
	// Vector4 は constexpr にできないので、クラスの定数ではなくここに置く
	const Vector4 GRID_COLOR(1.0f, 0.17f, 0.84f, 1.0f);		///< 背景の格子のマゼンタ（タイトルと見分ける）
	const Vector4 HEADER_COLOR(1.0f, 0.17f, 0.84f, 1.0f);	///< 「RESULT」のマゼンタ
	const Vector4 SUB_COLOR(0.0f, 0.9f, 1.0f, 1.0f);		///< 「FIREWALL BREACHED」のシアン
	const Vector4 FAIL_SUB_COLOR(1.0f, 0.17f, 0.84f, 1.0f);	///< 失敗の文字のマゼンタ
	const Vector4 LABEL_COLOR(0.0f, 0.9f, 1.0f, 1.0f);		///< 見出しのシアン（HUD と同じ）
	const Vector4 VALUE_COLOR(1.0f, 1.0f, 1.0f, 1.0f);		///< 値の白
	const Vector4 GOLD_COLOR(1.0f, 0.83f, 0.0f, 1.0f);		///< ランクの枠と「RANK」の金（#ffd400）
	const Vector4 PRESS_COLOR(1.0f, 1.0f, 1.0f, 1.0f);		///< 「PRESS [A] TITLE」の白

	/** ランクの文字の色（S は金、A はシアン、B は白、C と F（失敗）は灰色） */
	Vector4 RankColor(const char rank)
	{
		switch (rank)
		{
		case 'S':	return Vector4(1.0f, 0.9f, 0.3f, 1.0f);
		case 'A':	return Vector4(0.0f, 0.9f, 1.0f, 1.0f);
		case 'B':	return Vector4(1.0f, 1.0f, 1.0f, 1.0f);
		default:	return Vector4(0.6f, 0.65f, 0.7f, 1.0f);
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
	const float appearTime = FIRST_ROW_TIME + ROW_INTERVAL * row;
	const float rate = max(0.0f, min((m_time - appearTime) / COUNT_TIME, 1.0f));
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
		const float appearTime = FIRST_ROW_TIME + ROW_INTERVAL * row;
		if (m_time >= appearTime + COUNT_TIME)
		{
			countedRows++;
		}
		else if (m_time >= appearTime)
		{
			isCounting = true;
		}
	}

	// 数えている行がある間は、COUNT_TICK_INTERVAL ごとに「カチ」と鳴らす（数字が回っているのが耳でも分かるように）
	m_countTickTimer -= g_gameTime->GetFrameDeltaTime();
	if (isCounting && m_countTickTimer <= 0.0f)
	{
		m_countTickTimer = COUNT_TICK_INTERVAL;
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
		m_fade->StartFadeIn(FADE_TIME);
	}

	m_rank = CalcRank();

	m_back.Init("Assets/shader/sceneBack.fx", UI_SPACE_WIDTH, UI_SPACE_HEIGHT);
	m_rankBox.Init("Assets/shader/resultRank.fx", RANK_BOX_WIDTH, RANK_BOX_HEIGHT);

	// HudText は 1 つに 32 文字まで
	InitText(m_header, "RESULT", HEADER_HEIGHT, HudText::Align::Left, HEADER_COLOR);
	if (m_isCleared)
	{
		InitText(m_sub, "FIREWALL BREACHED", SUB_HEIGHT, HudText::Align::Left, SUB_COLOR);
	}
	else
	{
		InitText(m_sub, "ACCESS DENIED // BREACH FAILED", SUB_HEIGHT, HudText::Align::Left, FAIL_SUB_COLOR);
	}
	InitText(m_timeLabel, "TIME", LABEL_HEIGHT, HudText::Align::Left, LABEL_COLOR);
	InitText(m_levelLabel, "AVG SPEED LV", LABEL_HEIGHT, HudText::Align::Left, LABEL_COLOR);
	InitText(m_defeatLabel, "DEFEATS", LABEL_HEIGHT, HudText::Align::Left, LABEL_COLOR);
	InitText(m_rankLabel, "RANK", RANK_LABEL_HEIGHT, HudText::Align::Center, GOLD_COLOR);
	InitText(m_press, "PRESS [A] TITLE", PRESS_HEIGHT, HudText::Align::Center, PRESS_COLOR);
	InitText(m_graphLabel, "SPEED LV", LABEL_HEIGHT, HudText::Align::Left, LABEL_COLOR);

	// 値は最終の値で作る（HudText の文字数がその長さになる。数え上げの途中の文字は UpdateCountUp で入れ直す）
	InitText(m_timeValue, MakeTimeText(m_clearTime).c_str(), VALUE_HEIGHT, HudText::Align::Right, VALUE_COLOR);
	InitText(m_levelValue, MakeLevelText(m_averageLevel).c_str(), VALUE_HEIGHT, HudText::Align::Right, VALUE_COLOR);
	InitText(m_defeatValue, MakeDefeatText(m_defeatCount).c_str(), VALUE_HEIGHT, HudText::Align::Right, VALUE_COLOR);

	m_graph.Init(VALUE_RIGHT_X - GRAPH_LEFT_X, GRAPH_HEIGHT);

	const char rankText[2] = { m_rank, '\0' };
	InitText(m_rankLetter, rankText, RANK_LETTER_HEIGHT, HudText::Align::Center, RankColor(m_rank));

	return true;
}

void ResultScene::Update()
{
	InputManager& input = InputManager::GetInstance();
	input.Update();
	m_time += g_gameTime->GetFrameDeltaTime();

	const bool isDecide = input.IsTrigger(EnInputAction::Jump) || input.IsTrigger(EnInputAction::Pause);
	// 演出の途中で押したら、ランクを押すところまで飛ばす（何度も遊ぶ人を待たせないため。数え終わりの音は鳴らさない）
	if (isDecide && m_time < RANK_TIME)
	{
		m_time = RANK_TIME;
		m_countedRows = ROW_COUNT;
	}
	UpdateCountUp();

	// ランクを押した瞬間に音を鳴らす（押したことが耳でも分かるように）
	if (!m_isStamped && m_time >= RANK_TIME + STAMP_TIME)
	{
		m_isStamped = true;
		nsSound::Play(EnSound::ResultRank);
	}

	const bool canInput = m_time >= INPUT_TIME;
	if (!m_isLeaving && canInput && isDecide)
	{
		m_isLeaving = true;
		if (m_fade != nullptr)
		{
			m_fade->StartFadeOut(FADE_TIME);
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
	label.SetPosition(Vector2(LEFT_X, y + LABEL_HEIGHT));
	value.SetPosition(Vector2(VALUE_RIGHT_X, y - LABEL_HEIGHT * 0.5f));
	label.Draw();
	value.Draw();
}

void ResultScene::Render(RenderContext& rc)
{
	m_back.Update(Vector2::Zero, GRID_COLOR, GRID_SPEED);
	m_back.Draw();

	m_header.SetPosition(Vector2(LEFT_X, HEADER_Y));
	m_header.Draw();
	m_sub.SetPosition(Vector2(LEFT_X, SUB_Y));
	m_sub.Draw();

	DrawRow(m_timeLabel, m_timeValue, ROW_TOP_Y, FIRST_ROW_TIME);
	DrawRow(m_levelLabel, m_levelValue, ROW_TOP_Y - ROW_SPACING, FIRST_ROW_TIME + ROW_INTERVAL);
	DrawRow(m_defeatLabel, m_defeatValue, ROW_TOP_Y - ROW_SPACING * 2.0f, FIRST_ROW_TIME + ROW_INTERVAL * 2.0f);

	// 速度グラフ: 左から右へ線を伸ばす（終わりに近いほどゆっくり）
	if (m_time >= GRAPH_TIME)
	{
		const float drawRate = min((m_time - GRAPH_TIME) / GRAPH_DRAW_TIME, 1.0f);
		const float rest = 1.0f - drawRate;
		m_graphLabel.SetPosition(Vector2(LEFT_X, GRAPH_LABEL_Y));
		m_graphLabel.Draw();
		m_graph.Update(Vector2((GRAPH_LEFT_X + VALUE_RIGHT_X) * 0.5f, GRAPH_Y), 1.0f - rest * rest);
		m_graph.Draw();
	}

	// ランク: 大きいところから縮んで押され、押した瞬間に枠が白く光る
	if (m_time >= RANK_TIME)
	{
		const float stampRate = min((m_time - RANK_TIME) / STAMP_TIME, 1.0f);
		const float scale = STAMP_SCALE + (1.0f - STAMP_SCALE) * stampRate;
		const float flash = (stampRate >= 1.0f) ? max(0.0f, 1.0f - (m_time - RANK_TIME - STAMP_TIME) / FLASH_TIME) : 0.0f;

		m_rankBox.Update(Vector2(RANK_X, RANK_Y), Vector4(GOLD_COLOR.x, GOLD_COLOR.y, GOLD_COLOR.z, stampRate), flash, 0.0f, RANK_BOX_HEIGHT / RANK_BOX_WIDTH);
		m_rankBox.Draw();
		m_rankLabel.SetPosition(Vector2(RANK_X, RANK_Y + RANK_LABEL_Y));
		m_rankLabel.Draw();
		m_rankLetter.SetPosition(Vector2(RANK_X, RANK_Y + RANK_LETTER_Y * scale), scale);
		m_rankLetter.Draw();
	}

	if (m_time >= INPUT_TIME)
	{
		const float blink = m_isLeaving ? 1.0f : 0.55f + 0.45f * sinf(m_time * BLINK_SPEED);
		m_press.SetColor(Vector4(PRESS_COLOR.x, PRESS_COLOR.y, PRESS_COLOR.z, blink));
		m_press.SetPosition(Vector2(0.0f, PRESS_Y));
		m_press.Draw();
	}
}
