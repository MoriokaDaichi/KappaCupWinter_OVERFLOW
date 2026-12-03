#include "stdafx.h"
#include "scene/TitleScene.h"

#include "Game.h"
#include "input/InputManager.h"
#include "camera/ScreenPosition.h"
#include "scene/Fade.h"
#include "scene/SceneExposure.h"
#include "param/GameParam.h"
#include "sound/GameSound.h"
#include <cfloat>
#include <cstdlib>

namespace
{
	/** 画面の中のコード（企画書の絵と同じ並び。HudText は 1 行 32 文字まで）。0〜3 が上、4〜7 が下 */
	const char* CODE_LINES[] = {
		"0X7FFE 4A3B C91D 00FF E2A1 7C0D",
		"> CONNECT --NODE 192.168.0.13 OK",
		"> SCAN FIREWALL.LAYER[0..5]",
		"[####------] 41% BUF=0X00A4",
		"> INJECT KINETIC_SUIT.DLL",
		"WRITE 0XFFFF BYTES -> BUF[256]",
		"!! BUFFER OVERFLOW DETECTED !!",
		"4F 9C 11 FE 00 7B 2D 88 C4 1E",
	};
	constexpr int HEX_TOP_LINE = 0;			///< 数字が変わり続ける行（上）
	constexpr int PROGRESS_LINE = 3;		///< 進み具合の棒の行
	constexpr int ALERT_LINE = 6;			///< マゼンタにする行
	constexpr int HEX_BOTTOM_LINE = 7;		///< 数字が変わり続ける行（下）

	/** 押すのを待つ文字。カーソル（_）付きと、点滅で消えている間の 2 つ（文字を変えるときは両方そろえる） */
	const char* PRESS_TEXT_CURSOR = "> PRESS ANY BUTTON_";
	const char* PRESS_TEXT = "> PRESS ANY BUTTON";

	/** 端末のまわりに浮かぶ数字（企画書の絵の 0・1・F・7）と、その位置 */
	const char* FLOAT_DIGITS[] = { "0", "F", "7", "0", "1", "1" };
	const Vector2 FLOAT_DIGIT_POSITIONS[] = {
		Vector2(-560.0f, 420.0f), Vector2(-780.0f, 330.0f), Vector2(420.0f, 470.0f),
		Vector2(640.0f, 440.0f), Vector2(560.0f, 390.0f), Vector2(820.0f, -120.0f),
	};

	/** 0〜9 と A〜F から 1 文字 */
	char RandomHex()
	{
		const char* HEX = "0123456789ABCDEF";
		return HEX[std::rand() % 16];
	}
}

namespace
{
	/**
	 * Blender（D:\my\05_Assets\02_OVERFLOW\title の pose_title.py）で決めた、端末の位置と向き（目を原点にした 3ds Max の座標。cm）
	 * ゲームの座標へは ToEngine で直す（モデルの上は Z。エンジンが読むと Y が上、-Y が前の +Z になる）
	 */
	const Vector3 TABLET_CENTER(0.0f, -34.0f, -20.0f);		///< 端末の中心
	const Vector3 TABLET_RIGHT(-1.0f, 0.0f, 0.0f);			///< 見ている人の右
	const Vector3 TABLET_UP(0.0f, -0.507f, 0.862f);			///< 画面の上
	const Vector3 TABLET_NORMAL(0.0f, 0.862f, 0.507f);		///< 画面の向き（目の方）
	constexpr float SCREEN_HALF_WIDTH = 11.5f;				///< 画面の大きさの半分
	constexpr float SCREEN_HALF_HEIGHT = 6.8f;
	constexpr float SCREEN_FRONT = 0.7f;					///< 画面の、端末の中心からの前への出っぱり（厚さの半分）
	constexpr float THUMB_FROM_EDGE = 12.7f;				///< 親指の先の、端末の中心からの横のずれ
	constexpr float THUMB_DOWN = 2.0f;						///< 親指の先の、中心からの下へのずれ
	constexpr float THUMB_FRONT = 1.8f;						///< 親指の先の、前への出っぱり
	constexpr float Z_UP_ROTATION = -90.0f;					///< Z が上のモデルを Y が上に起こす回転（X 軸のまわり、度）。エンジンの enModelUpAxisZ と同じ

	/** 3ds Max の座標（Z が上、-Y が前）を、ゲームの座標（Y が上、+Z が前）に直す */
	Vector3 ToEngine(const Vector3& v)
	{
		return Vector3(v.x, v.z, -v.y);
	}
}

void TitleScene::InitModels()
{
	// カメラは主人公の目（原点）。端末の真ん中を見る
	g_camera3D->SetPosition(Vector3::Zero);
	g_camera3D->SetTarget(ToEngine(TABLET_CENTER));
	g_camera3D->SetUp(Vector3::Up);
	g_camera3D->SetViewAngle(Math::DegToRad(m_param.cameraViewAngle));
	g_camera3D->SetNear(m_param.cameraNear);
	g_camera3D->SetFar(m_param.cameraFar);
	g_camera3D->Update();

	nsSceneExposure::SetScale(m_param.exposureScale);
	Vector3 lightDirection(0.3f, -1.0f, 0.6f);
	lightDirection.Normalize();
	g_renderingEngine->SetDirectionLight(0, lightDirection, Vector3(m_param.lightBrightness, m_param.lightBrightness, m_param.lightBrightness));

	// 3 つとも、モデルは原点（目）から離れた所にある。エンジンに「Z が上」と渡すと、forward 描画のモデルは
	// 画面に入るかの判定（ビューカリング）にだけ Z を起こす回転が入らず、カメラの後ろにあるとみなされて描かれない
	// （判定は読み込んでいない別の Model の行列を使い、その Model の上方向の初期値が Y のため）。
	// そこで「Y が上」として読み、Z を起こす回転（X 軸のまわりに -90 度）は自分で SetRotation で掛ける
	Quaternion zUpToYUp;
	zUpToYUp.SetRotationDegX(Z_UP_ROTATION);

	// 腕と手は、ゲームの主人公と同じテクスチャ（player フォルダ）に、上からの光とふちのシアンの光を足して描く（titleArms.fx）
	ModelInitData armsData;
	armsData.m_tkmFilePath = "Assets/modelData/player/title_arms.tkm";
	armsData.m_fxFilePath = "Assets/shader/titleArms.fx";
	armsData.m_colorBufferFormat[0] = DXGI_FORMAT_R16G16B16A16_FLOAT;
	armsData.m_modelUpAxis = enModelUpAxisY;
	m_arms.InitForwardRendering(armsData);
	m_arms.SetShadowCasterFlag(false);
	m_arms.SetRotation(zUpToYUp);
	m_arms.Update();

	ModelInitData tabletData;
	tabletData.m_tkmFilePath = "Assets/modelData/title/title_tablet.tkm";
	tabletData.m_fxFilePath = "Assets/shader/titleTablet.fx";
	tabletData.m_colorBufferFormat[0] = DXGI_FORMAT_R16G16B16A16_FLOAT;
	tabletData.m_modelUpAxis = enModelUpAxisY;
	m_tablet.InitForwardRendering(tabletData);
	m_tablet.SetShadowCasterFlag(false);
	m_tablet.SetRotation(zUpToYUp);
	m_tablet.Update();

	ModelInitData backData;
	backData.m_tkmFilePath = "Assets/modelData/title/title_back.tkm";
	backData.m_fxFilePath = "Assets/shader/titleBack.fx";
	backData.m_expandConstantBuffer = &m_backConstant;
	backData.m_expandConstantBufferSize = sizeof(m_backConstant);
	backData.m_colorBufferFormat[0] = DXGI_FORMAT_R16G16B16A16_FLOAT;
	// 板の表と裏のどちらがカメラを向いていても描く
	backData.m_cullMode = D3D12_CULL_MODE_NONE;
	backData.m_modelUpAxis = enModelUpAxisY;
	m_back.InitForwardRendering(backData);
	m_back.SetShadowCasterFlag(false);
	m_back.SetRotation(zUpToYUp);
	m_back.Update();
}

void TitleScene::CalcPanelRect()
{
	// 画面の四隅を、画面の上の位置に直して、囲む四角を出す
	const Vector3 front = TABLET_CENTER + TABLET_NORMAL * SCREEN_FRONT;
	Vector2 minPos(FLT_MAX, FLT_MAX);
	Vector2 maxPos(-FLT_MAX, -FLT_MAX);
	for (const float sx : { -1.0f, 1.0f })
	{
		for (const float sy : { -1.0f, 1.0f })
		{
			const Vector3 corner = front + TABLET_RIGHT * (sx * SCREEN_HALF_WIDTH) + TABLET_UP * (sy * SCREEN_HALF_HEIGHT);
			Vector2 screenPos;
			nsScreen::CalcScreenPosition(ToEngine(corner), screenPos);
			minPos.x = min(minPos.x, screenPos.x); minPos.y = min(minPos.y, screenPos.y);
			maxPos.x = max(maxPos.x, screenPos.x); maxPos.y = max(maxPos.y, screenPos.y);
		}
	}
	m_panelCenter = Vector2((minPos.x + maxPos.x) * 0.5f, (minPos.y + maxPos.y) * 0.5f);
	m_panelSize = Vector2(maxPos.x - minPos.x, maxPos.y - minPos.y);

	// 親指の先は左右に 1 つずつある。画面の右に映るほうに輪を出す
	m_touchPosition = Vector2(-FLT_MAX, 0.0f);
	for (const float side : { -1.0f, 1.0f })
	{
		const Vector3 thumb = TABLET_CENTER + TABLET_RIGHT * (side * THUMB_FROM_EDGE) - TABLET_UP * THUMB_DOWN + TABLET_NORMAL * THUMB_FRONT;
		Vector2 screenPos;
		nsScreen::CalcScreenPosition(ToEngine(thumb), screenPos);
		if (screenPos.x > m_touchPosition.x)
		{
			m_touchPosition = screenPos;
		}
	}
}

void TitleScene::UpdateZoomCamera()
{
	const float rate = min(m_phaseTime / m_param.zoomTime, 1.0f);
	const float easedRate = rate * rate * rate;

	// Normalize で書き換えるので const にしない
	Vector3 toScreen = ToEngine(TABLET_CENTER);
	// 目から画面の表までの距離（端末の中心までの長さから、画面の出っぱりを引く）
	const float screenDistance = toScreen.Length() - SCREEN_FRONT;
	toScreen.Normalize();

	const float moveDistance = (screenDistance - m_param.zoomEndDistance) * easedRate;

	// Zoom の終わりのほう（zoomWidenStartRate から）だけ視野角を広げる。その間の進み（0〜1）
	const float widenRate = max(0.0f,(rate - m_param.zoomWidenStartRate) / (1.0f - m_param.zoomWidenStartRate));
	const float viewAngle = Math::Lerp(widenRate, m_param.cameraViewAngle, m_param.zoomEndViewAngle);

	g_camera3D->SetPosition(toScreen * moveDistance);
	g_camera3D->SetViewAngle(Math::DegToRad(viewAngle));
	g_camera3D->Update();
	// カメラが動いたので、画面が映る位置と大きさを出し直す（2D の中身をここに重ねるため）
	CalcPanelRect();
}

bool TitleScene::Start()
{
	static_assert(ARRAYSIZE(CODE_LINES) == CODE_LINE_NUM, "CODE_LINES の数を CODE_LINE_NUM と合わせてください");
	static_assert(ARRAYSIZE(FLOAT_DIGITS) == FLOAT_DIGIT_NUM, "FLOAT_DIGITS の数を FLOAT_DIGIT_NUM と合わせてください");

	// 音とタイトルの値（sound.json・title.json・text.json）は、この下ですぐ使うので最初に読む
	// 裏の読み込み（m_prefetcher）を始める前に、メインのスレッドで読む
	nsGameParam::LoadForTitle();
	nsSound::Load();

	m_fade = FindGO<Fade>(Fade::NAME);
	if (m_fade != nullptr)
	{
		m_fade->StartFadeIn(m_param.fadeInTime);
	}

	InitModels();
	CalcPanelRect();
	// 寄る前の高さを覚えておく（m_panel もこの大きさで作るので、これが倍率 1）
	m_panelBaseHeight = m_panelSize.y;
	m_panel.Init("Assets/shader/titlePanel.fx", m_panelSize.x, m_panelSize.y);
	m_touch.Init("Assets/shader/titleTouch.fx", m_param.touchSize, m_param.touchSize);
	m_glitch.Init("Assets/shader/titleGlitch.fx", m_param.glitchWidth, m_param.glitchHeight);
	m_dive.Init("Assets/shader/titleDive.fx", UI_SPACE_WIDTH, UI_SPACE_HEIGHT);
	m_dive.SetRealTime(true);

	for (int i = 0; i < CODE_LINE_NUM; i++)
	{
		m_codeText[i] = CODE_LINES[i];
		m_code[i].Init(HudText::MAX_LENGTH, m_param.codeHeight, HudText::Align::Left);
		m_code[i].SetText("");
	}

	m_logo.Init("Assets/sprite/title/logo_final.DDS", m_param.logoWidth, m_param.logoHeight);
	m_logoGlitch.Init("Assets/sprite/title/logo_glitch.DDS", m_param.logoWidth, m_param.logoHeight);
	m_diveHero.Init("Assets/sprite/title/dive_hero.DDS", m_param.diveHeroSize, m_param.diveHeroSize);

	// 長いほう（カーソル付き）の文字の数だけ枠を用意する
	m_press.Init(static_cast<int>(strlen(PRESS_TEXT_CURSOR)), m_param.pressHeight, HudText::Align::Center);
	m_press.SetColor(m_param.pressColor);

	for (int i = 0; i < FLOAT_DIGIT_NUM; i++)
	{
		m_floatDigits[i].Init(1, m_param.floatDigitHeight, HudText::Align::Center);
		m_floatDigits[i].SetText(FLOAT_DIGITS[i]);
	}
	for (int i = 0; i < DIVE_DIGIT_NUM; i++)
	{
		m_diveDigits[i].Init(1, m_param.diveDigitHeight, HudText::Align::Center);
		const char text[2] = { (i % 3 == 0) ? 'F' : static_cast<char>('0' + i % 2), '\0' };
		m_diveDigits[i].SetText(text);
	}

	// ゲームで使う JSON と重い tkm を、裏で読み始める
	// タイトルのモデル（InitModels）を作り終えてから始める（tkm を 2 つのスレッドで同時に読まないため）
	m_prefetcher.Start();

	return true;
}

void TitleScene::ChangePhase(const Phase phase)
{
	m_phase = phase;
	m_phaseTime = 0.0f;
}

void TitleScene::Update()
{
	InputManager& input = InputManager::GetInstance();
	input.Update();
	const float dt = g_gameTime->GetRealFrameDeltaTime();
	m_time += dt;
	m_phaseTime += dt;

	UpdateCode();

	switch (m_phase)
	{
	case Phase::Idle:
		// どのボタンでも始める（押した瞬間だけ。リザルトから押したまま戻ってきても、すぐには始まらない）
		if (input.IsTriggerAny())
		{
			nsSound::Play(EnSound::UiDecide);
			ChangePhase(Phase::Tap);
		}
		break;
	case Phase::Tap:
		if (m_phaseTime >= m_param.tapTime)
		{
			nsSound::Play(EnSound::TitleDive);
			ChangePhase(Phase::Zoom);
		}
		break;
	case Phase::Zoom:
		UpdateZoomCamera();
		if (m_phaseTime >= m_param.zoomTime)
		{
			ChangePhase(Phase::Flash);
		}
		break;
	case Phase::Flash:
		if (m_phaseTime >= m_param.flashTime)
		{
			ChangePhase(Phase::Dive);
		}
		break;
	case Phase::Dive:
		// 先読みが終わっていたら、ゲームを作り始める（ここから先は、トンネルの裏で 1 フレームに 1 段ずつ作られる）
		// 起動してすぐ押すと、まだ先読みが終わっていないので、毎フレーム見て、終わった次のフレームで作る
		if (m_game == nullptr && m_prefetcher.IsDone())
		{
			// 読んだ tkm をバンクに登録してから、ゲームを作る（ゲームはバンクから借りるだけになる）
			m_prefetcher.RegistToBank();
			m_game = NewGO<Game>(0, "game");
		}
		// 落ちる演出を最後まで見せて、かつ ゲームの準備ができたら、黒くし始める
		// 準備がまだなら Dive のまま（トンネルの輪は time で流れ続けるので、落ち続けて見える）
		if (m_phaseTime >= m_param.diveTime && m_game != nullptr && m_game->IsReady())
		{
			ChangePhase(Phase::Leave);
			if (m_fade != nullptr)
			{
				m_fade->StartFadeOut(m_param.leaveTime);
			}
		}
		break;
	case Phase::Leave:
		// 真っ黒になるまで待つ（ゲームに切り替わる瞬間を見せないため）
		if (m_fade != nullptr && !m_fade->IsBlack())
		{
			break;
		}
		// 遊び始める（読み込みの間止めていた時間を戻し、ゲームが黒から戻し始める）
		m_game->Begin();
		DeleteGO(this);
		break;
	}

	// BGM は、落ちていく間にだんだん小さくし、黒くし始めたら止める（ゲームの BGM は Game の Begin から鳴る）
	const float bgmRate = (m_phase == Phase::Dive) ? max(0.0f, 1.0f - m_phaseTime / m_param.diveTime) : 1.0f;
	nsSound::SetLoop(EnSound::TitleBgm, m_phase != Phase::Leave, bgmRate);
}

void TitleScene::UpdateCode()
{
	// 変わり続ける行（16 進の数字と、進み具合の棒）を作り直す
	m_codeRefreshTimer -= g_gameTime->GetRealFrameDeltaTime();
	if (m_codeRefreshTimer <= 0.0f)
	{
		m_codeRefreshTimer = m_param.codeRefreshTime;
		for (const int line : { HEX_TOP_LINE, HEX_BOTTOM_LINE })
		{
			std::string& text = m_codeText[line];
			for (size_t i = 0; i < text.size(); i++)
			{
				// 空白と「0X」（16 進の印）はそのままにする
				const bool isPrefix = text[i] == 'X' || (i + 1 < text.size() && text[i + 1] == 'X');
				if (text[i] != ' ' && !isPrefix)
				{
					text[i] = RandomHex();
				}
			}
		}

		const int percent = 41 + static_cast<int>(m_time * 23.0f) % 59;
		const int filled = percent / 10;
		char progress[64];
		sprintf_s(progress, "[%.*s%.*s] %d%% BUF=0X%c%c%c%c", filled, "##########", 10 - filled, "----------",
			percent, RandomHex(), RandomHex(), RandomHex(), RandomHex());
		m_codeText[PROGRESS_LINE] = progress;
	}

	// 行ごとに少し遅れて、1 文字ずつ打ち込むように出す
	for (int i = 0; i < CODE_LINE_NUM; i++)
	{
		const float typed = (m_time - m_param.codeLineDelay * i) * m_param.codeTypeSpeed;
		const int length = max(0, min(static_cast<int>(typed), static_cast<int>(m_codeText[i].size())));
		m_code[i].SetText(m_codeText[i].substr(0, length).c_str());
	}
}

void TitleScene::DrawPanel(RenderContext& rc, const float alpha, const float panelScale)
{
	if (alpha <= 0.0f)
	{
		return;
	}

	for (int i = 0; i < CODE_LINE_NUM; i++)
	{
		const bool isTop = i < CODE_LINE_NUM / 2;
		const float y = (isTop ? m_param.codeTopY : m_param.codeBottomY) - m_param.codeSpacing * (i % (CODE_LINE_NUM / 2));
		const Vector4& color = (i == ALERT_LINE) ? m_param.alertColor : m_param.codeColor;
		m_code[i].SetColor(Vector4(color.x, color.y, color.z, color.w * alpha));
		m_code[i].SetPosition(Vector2(m_panelCenter.x + m_param.codeLeft * panelScale, m_panelCenter.y + y * panelScale), panelScale);
		m_code[i].Draw();
	}

	// ロゴ: ふだんは光る本番の画像。ときどき（と、押した瞬間）色ずれのグリッチ版に切り替え、左右に震わせて帯を重ねる
	const bool isGlitch = fmodf(m_time, m_param.glitchInterval) < m_param.glitchTime || m_phase == Phase::Tap;
	SpriteRender& logo = isGlitch ? m_logoGlitch : m_logo;
	const float shake = isGlitch ? static_cast<float>(std::rand() % (m_param.logoShake * 2 + 1) - m_param.logoShake) : 0.0f;
	const float logoScale = isGlitch ? m_param.logoGlitchScale : 1.0f;
	logo.SetMulColor(Vector4(1.0f, 1.0f, 1.0f, alpha));
	logo.SetPosition(Vector3(m_panelCenter.x + shake * panelScale, m_panelCenter.y + m_param.logoY * panelScale, 0.0f));
	logo.SetScale(Vector3(logoScale * panelScale, logoScale * panelScale, 1.0f));
	logo.Update();
	logo.Draw(rc);

	if (isGlitch)
	{
		m_glitch.Update(Vector2(m_panelCenter.x, m_panelCenter.y + m_param.logoY * panelScale), Vector4(1.0f, 1.0f, 1.0f, alpha), 1.0f, 0.0f, 0.0f, panelScale);
		m_glitch.Draw();
	}

	// 「> PRESS ANY BUTTON_」の「_」はカーソルのように点滅する。押したら付けたままにする
	const bool isCursorOn = m_phase != Phase::Idle || fmodf(m_time, m_param.cursorBlinkTime * 2.0f) < m_param.cursorBlinkTime;
	m_press.SetText(isCursorOn ? PRESS_TEXT_CURSOR : PRESS_TEXT);
	m_press.SetColor(Vector4(m_param.pressColor.x, m_param.pressColor.y, m_param.pressColor.z, alpha));
	m_press.SetPosition(Vector2(m_panelCenter.x, m_panelCenter.y  + m_param.pressY * panelScale), panelScale);
	m_press.Draw();
}

void TitleScene::DrawFloatingDigits(const float panelScale)
{
	for (int i = 0; i < FLOAT_DIGIT_NUM; i++)
	{
		// ゆっくり上下にただよい、ちらつく。色は緑とマゼンタを混ぜる（企画書の絵）
		const float phase = m_time * 1.3f + i * 1.7f;
		const Vector2 position(FLOAT_DIGIT_POSITIONS[i].x * panelScale, (FLOAT_DIGIT_POSITIONS[i].y + sinf(phase) * 10.0f) * panelScale);
		const float flicker = 0.5f + 0.5f * sinf(phase * 2.3f);
		const Vector4 color = (i == 2) ? m_param.alertColor : m_param.codeColor;
		m_floatDigits[i].SetColor(Vector4(color.x, color.y, color.z, 0.4f + 0.5f * flicker));
		m_floatDigits[i].SetPosition(position, panelScale);
		m_floatDigits[i].Draw();
	}
}

void TitleScene::DrawDiveDigits()
{
	// 真ん中の近くから外へ、だんだん速く飛んでいく（自分が落ちていく速さに見せる）
	for (int i = 0; i < DIVE_DIGIT_NUM; i++)
	{
		const float angle = i * 2.4f;
		const float cycle = fmodf(m_phaseTime * 0.8f + i * 0.37f, 1.0f);
		const float distance = 80.0f + cycle * cycle * 900.0f;
		const Vector2 position(cosf(angle) * distance * 1.6f, sinf(angle) * distance);
		const float scale = 0.6f + cycle * 1.4f;
		const Vector4& color = (i % 4 == 0) ? m_param.alertColor : m_param.codeColor;
		m_diveDigits[i].SetColor(Vector4(color.x, color.y, color.z, min(cycle * 3.0f, 1.0f)));
		m_diveDigits[i].SetPosition(position, scale);
		m_diveDigits[i].Draw();
	}
}

void TitleScene::DrawDiveHero(RenderContext& rc, const float progress)
{
	// 画面の真ん中で、だんだん近づき（大きくなり）、ゆらゆら回る（前は titleDive.fx が影の形で描いていた動きと同じ）
	const float scale = m_param.diveHeroStartScale + (m_param.diveHeroEndScale - m_param.diveHeroStartScale) * progress;
	Quaternion rotation;
	rotation.SetRotationZ(sinf(m_time * m_param.diveHeroSwaySpeed) * m_param.diveHeroSwayAngle);
	m_diveHero.SetPosition(Vector3::Zero);
	m_diveHero.SetScale(Vector3(scale, scale, 1.0f));
	m_diveHero.SetRotation(rotation);
	m_diveHero.Update();
	m_diveHero.Draw(rc);
}

void TitleScene::Render(RenderContext& rc)
{
	if (m_phase == Phase::Dive || m_phase == Phase::Leave)
	{
		const float progress = (m_phase == Phase::Leave) ? 1.0f : min(m_phaseTime / m_param.diveTime, 1.0f);
		m_dive.Update(Vector2::Zero, Vector4::White, progress);
		m_dive.Draw();
		// 2D は描く予約をした順に重なる: 通路 → 主人公 → 手前へ飛んでくる数字
		DrawDiveHero(rc, progress);
		DrawDiveDigits();
		return;
	}

	// 3D: 背景・端末・腕
	m_backConstant.time = m_time;
	m_back.Draw(rc);
	m_tablet.Draw(rc);
	m_arms.Draw(rc);

	// 2D: 端末の画面（押した後は白く光る）と、親指のまわりの輪
	const float press = (m_phase == Phase::Tap) ? min(m_phaseTime / m_param.tapTime, 1.0f) : ((m_phase == Phase::Flash || m_phase == Phase::Zoom) ? 1.0f : 0.0f);
	const float flash = (m_phase == Phase::Flash) ? min(m_phaseTime / m_param.flashTime, 1.0f) : 0.0f;
	const float panelScale = m_panelSize.y / m_panelBaseHeight;
	m_panel.Update(m_panelCenter, Vector4::White, 0.0f, flash, m_panelSize.y / max(m_panelSize.x, 1.0f), panelScale);
	m_panel.Draw();

	DrawPanel(rc, 1.0f - flash, panelScale);
	m_touch.Update(m_touchPosition, Vector4::White, press);
	m_touch.Draw();
	DrawFloatingDigits(panelScale);
}
