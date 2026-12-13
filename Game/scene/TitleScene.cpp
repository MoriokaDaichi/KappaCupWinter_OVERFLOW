#include "stdafx.h"
#include "scene/TitleScene.h"

#include "Game.h"
#include "input/InputManager.h"
#include "camera/ScreenPosition.h"
#include "scene/Fade.h"
#include "scene/SceneExposure.h"
#include "param/GameParam.h"
#include "sound/GameSound.h"
#include "settings/GameSettings.h"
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

	/** オープニング動画（make_opening.py で作った。1280x720・30fps・音なし。音は EnSound::Opening） */
	const wchar_t* OPENING_MOVIE_PATH = L"Assets/movie/opening.mp4";

	/** オープニングを流したか。起動して最初のタイトルだけ流し、リザルトやポーズから戻ってきたときは流さない */
	bool s_isOpeningShown = false;

	/** メニューの項目（並びは MENU_GAME_START・MENU_SETTINGS と同じ） */
	const char* MENU_TEXTS[] = { u8"ゲームスタート", u8"設定" };

	/** 0〜1 の t を、始めと終わりをゆっくりにした 0〜1 にする */
	float SmoothStep(const float t)
	{
		return t * t * (3.0f - 2.0f * t);
	}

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

	// 腕と手は骨入りで、親指でスワイプするアニメーションを流す（TitleArms）
	m_arms.Init(zUpToYUp);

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
}

void TitleScene::UpdateThumb(const float dt)
{
	// 親指の先の骨が、画面の上で映る位置（輪と光の跡を出す）
	const Vector3 tip = m_arms.GetThumbTipPosition();
	nsScreen::CalcScreenPosition(tip, m_touchPosition);

	// 画面の表からの高さが swipeTouchHeight より低ければ、画面に当たっているとみなす
	// （画面は左右に対称なので、モデルが左右反転して映っていても高さは変わらない）
	const Vector3 toTip = tip - ToEngine(TABLET_CENTER + TABLET_NORMAL * SCREEN_FRONT);
	const float height = toTip.Dot(ToEngine(TABLET_NORMAL));
	const bool isTouching = height < m_menuParam.swipeTouchHeight && (m_phase == Phase::Swipe || m_phase == Phase::SwipeBack);

	// 光の跡: 当たっている間、swipeTrailInterval ごとに今の位置を置く。置いた点は swipeTrailLifeTime で消える
	for (float& age : m_trailAges)
	{
		age += dt;
	}
	m_trailTimer -= dt;
	if (isTouching && m_trailTimer <= 0.0f)
	{
		m_trailTimer = m_menuParam.swipeTrailInterval;
		m_trailPoints[m_trailNext] = m_touchPosition;
		m_trailAges[m_trailNext] = 0.0f;
		m_trailNext = (m_trailNext + 1) % TRAIL_POINT_NUM;
	}
}

float TitleScene::GetScreenDistance() const
{
	// 端末の中心までの長さから、画面の出っぱりを引く
	return ToEngine(TABLET_CENTER).Length() - SCREEN_FRONT;
}

void TitleScene::MoveCamera(const float moveDistance, const float viewAngle)
{
	// 目から端末の中心への向きは、画面の向き（TABLET_NORMAL）のちょうど逆なので、この線の上を進めば画面は真ん中のまま大きくなる
	// Normalize で書き換えるので const にしない
	Vector3 toScreen = ToEngine(TABLET_CENTER);
	toScreen.Normalize();

	g_camera3D->SetPosition(toScreen * moveDistance);
	g_camera3D->SetViewAngle(Math::DegToRad(viewAngle));
	g_camera3D->Update();
	// カメラが動いたので、画面が映る位置と大きさを出し直す（2D の中身をここに重ねるため）
	CalcPanelRect();
}

void TitleScene::UpdateZoomCamera()
{
	const float rate = min(m_phaseTime / m_param.zoomTime, 1.0f);
	const float easedRate = rate * rate * rate;
	const float moveDistance = (GetScreenDistance() - m_param.zoomEndDistance) * easedRate;

	// Zoom の終わりのほう（zoomWidenStartRate から）だけ視野角を広げる。その間の進み（0〜1）
	const float widenRate = max(0.0f,(rate - m_param.zoomWidenStartRate) / (1.0f - m_param.zoomWidenStartRate));
	const float viewAngle = Math::Lerp(widenRate, m_param.cameraViewAngle, m_param.zoomEndViewAngle);
	MoveCamera(moveDistance, viewAngle);
}

bool TitleScene::UpdateOpeningPullCamera()
{
	// Zoom の逆。Zoom は「最初ゆっくり、最後に一気に」（t の 3 乗）なので、引きは「最初一気に、最後ゆっくり」にする
	const float rate = min(m_phaseTime / m_openingPullTime, 1.0f);
	const float easedRate = 1.0f - (1.0f - rate) * (1.0f - rate) * (1.0f - rate);
	const float moveDistance = (GetScreenDistance() - m_param.zoomEndDistance) * (1.0f - easedRate);
	// 視野角も Zoom の終わりの値から元へ戻す
	const float viewAngle = Math::Lerp(easedRate, m_param.zoomEndViewAngle, m_param.cameraViewAngle);
	MoveCamera(moveDistance, viewAngle);
	return rate >= 1.0f;
}

void TitleScene::StartOpeningPull(const bool isSkipped)
{
	// 動画はもう使わないので、デコーダーとメモリを返す
	m_movie.Close();
	m_openingPullTime = isSkipped ? m_openingParam.skipPullTime : m_openingParam.pullTime;
	// 飛ばしたときは音も止める（最後まで見たときは、ロゴの音の余韻を引きの間も残し、Idle で止める）
	if (isSkipped)
	{
		nsSound::SetLoop(EnSound::Opening, false);
	}
	// 画面の中のコードは、引いている間に打ち始めるように、時間を 0 からにする
	m_time = 0.0f;
	ChangePhase(Phase::OpeningPull);
	// 最初のフレームから、寄りきった所にカメラを置く（真っ白な画面が視界を埋める）
	UpdateOpeningPullCamera();
}

bool TitleScene::UpdateSettingsZoom(const float dt)
{
	// 開いていれば 1 へ、閉じていれば 0 へ、時間に比例して進める（途中で閉じても、そこから引き返す）
	const float step = dt / m_menuParam.settingsZoomTime;
	m_settingsZoom = m_isSettingsOpen ? min(m_settingsZoom + step, 1.0f) : max(m_settingsZoom - step, 0.0f);

	// 映る高さは、画面までの距離に反比例する（寄る前の高さ m_panelBaseHeight × 寄る前の距離 ÷ 今の距離）
	// なので、映る高さを settingsPanelHeight にするには、画面までの距離を「寄る前の高さ × 寄る前の距離 ÷ settingsPanelHeight」にする
	const float screenDistance = GetScreenDistance();
	const float endDistance = m_panelBaseHeight * screenDistance / m_menuParam.settingsPanelHeight;
	MoveCamera((screenDistance - endDistance) * SmoothStep(m_settingsZoom), m_param.cameraViewAngle);

	return !m_isSettingsOpen && m_settingsZoom <= 0.0f;
}

Vector2 TitleScene::GetMenuItemPosition(const int index, const float panelScale) const
{
	const float y = m_menuParam.menuItemTopY - m_menuParam.menuItemSpacing * index;
	return Vector2(m_panelCenter.x, m_panelCenter.y + y * panelScale);
}

bool TitleScene::Start()
{
	static_assert(ARRAYSIZE(CODE_LINES) == CODE_LINE_NUM, "CODE_LINES の数を CODE_LINE_NUM と合わせてください");
	static_assert(ARRAYSIZE(FLOAT_DIGITS) == FLOAT_DIGIT_NUM, "FLOAT_DIGITS の数を FLOAT_DIGIT_NUM と合わせてください");
	static_assert(ARRAYSIZE(MENU_TEXTS) == MENU_ITEM_NUM, "MENU_TEXTS の数を MENU_ITEM_NUM と合わせてください");

	// 音とタイトルの値（sound.json・title.json・text.json）は、この下ですぐ使うので最初に読む
	// 裏の読み込み（m_prefetcher）を始める前に、メインのスレッドで読む
	nsGameParam::LoadForTitle();
	// 設定（音量など）は、音を鳴らす前に読む
	nsSettings::Load();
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
	for (HudShape& dot : m_trailDots)
	{
		dot.Init("Assets/shader/titleSwipe.fx", m_menuParam.swipeTrailSize, m_menuParam.swipeTrailSize);
	}
	// 置いていない点は、最初から消えている扱いにする
	m_trailAges.fill(m_menuParam.swipeTrailLifeTime);
	m_menuCursor.Init("Assets/shader/hudTutorial.fx", m_menuParam.menuCursorWidth, m_menuParam.menuCursorHeight);
	m_menuCursor.SetRealTime(true);
	for (int i = 0; i < MENU_ITEM_NUM; i++)
	{
		m_menuItems[i].Init(m_menuParam.menuItemHeight, JapaneseText::Align::Center);
		m_menuItems[i].SetText(MENU_TEXTS[i]);
	}
	m_menuGuide.Init(m_menuParam.menuGuideHeight, JapaneseText::Align::Center);
	m_menuGuide.SetText(u8"[A] 決定　[B] 戻る");
	m_settingsMenu.Init();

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
	// オープニングを流している間も読み進めるので、動画の時間が読み込みの時間に使える
	m_prefetcher.Start();

	// 起動して最初の 1 回だけ、オープニング動画を流す。開けなかったら（ファイルがないなど）飛ばして Idle から
	if (!s_isOpeningShown)
	{
		s_isOpeningShown = true;
		if (m_movie.Open(OPENING_MOVIE_PATH))
		{
			nsSound::SetLoop(EnSound::Opening, true);
			ChangePhase(Phase::Opening);
		}
	}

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
	m_arms.Update(dt);

	switch (m_phase)
	{
	case Phase::Opening:
		m_movie.Update(dt);
		// どのボタンでも飛ばす（押した瞬間だけ見る。引いている間の入力は使わないので、飛ばしたボタンでメニューは開かない）
		if (input.IsTriggerAny())
		{
			StartOpeningPull(true);
		}
		else if (m_movie.IsEnd())
		{
			StartOpeningPull(false);
		}
		break;
	case Phase::OpeningPull:
		if (UpdateOpeningPullCamera())
		{
			nsSound::SetLoop(EnSound::Opening, false);
			ChangePhase(Phase::Idle);
		}
		break;
	case Phase::Idle:
		// どのボタンでもメニューへ（押した瞬間だけ。リザルトから押したまま戻ってきても、すぐには進まない）
		if (input.IsTriggerAny())
		{
			nsSound::Play(EnSound::UiDecide);
			m_menuSelector.Reset(MENU_GAME_START);
			m_arms.Play(TitleArms::Clip::Swipe);
			ChangePhase(Phase::Swipe);
		}
		break;
	case Phase::Swipe:
		if (m_phaseTime >= m_menuParam.swipeTime)
		{
			ChangePhase(Phase::Menu);
		}
		break;
	case Phase::Menu:
		if (m_menuSelector.Update(input, MENU_ITEM_NUM))
		{
			nsSound::Play(EnSound::UiCursor);
		}
		if (input.IsTrigger(EnInputAction::Cancel))
		{
			nsSound::Play(EnSound::UiCancel);
			m_arms.Play(TitleArms::Clip::SwipeBack);
			ChangePhase(Phase::SwipeBack);
		}
		else if (input.IsTrigger(EnInputAction::Jump))
		{
			nsSound::Play(EnSound::UiDecide);
			if (m_menuSelector.GetIndex() == MENU_GAME_START)
			{
				ChangePhase(Phase::Tap);
			}
			else
			{
				m_settingsMenu.Open();
				m_isSettingsOpen = true;
				ChangePhase(Phase::Settings);
			}
		}
		break;
	case Phase::SwipeBack:
		if (m_phaseTime >= m_menuParam.swipeBackTime)
		{
			ChangePhase(Phase::Idle);
		}
		break;
	case Phase::Settings:
		// 寄りきってから操作を受け付ける（寄っている途中の文字は小さくて読めないため）
		if (m_isSettingsOpen && m_settingsZoom >= 1.0f && m_settingsMenu.Update(input))
		{
			m_isSettingsOpen = false;
		}
		if (UpdateSettingsZoom(dt))
		{
			ChangePhase(Phase::Menu);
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

	// カメラを動かし終えてから、親指の先が映る位置を出す
	UpdateThumb(dt);

	// BGM は、落ちていく間にだんだん小さくし、黒くし始めたら止める（ゲームの BGM は Game の Begin から鳴る）
	// オープニング動画の間は鳴らさない（動画の音とぶつかるため）。引き始めから鳴らす
	const float bgmRate = (m_phase == Phase::Dive) ? max(0.0f, 1.0f - m_phaseTime / m_param.diveTime) : 1.0f;
	nsSound::SetLoop(EnSound::TitleBgm, m_phase != Phase::Leave && m_phase != Phase::Opening, bgmRate);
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

void TitleScene::CalcPageLook(float& logoAlpha, float& logoOffset, float& menuAlpha, float& menuOffset) const
{
	logoAlpha = 0.0f;
	logoOffset = 0.0f;
	menuAlpha = 0.0f;
	menuOffset = 0.0f;

	if (m_phase == Phase::Idle || m_phase == Phase::OpeningPull)
	{
		logoAlpha = 1.0f;
		return;
	}
	if (m_phase != Phase::Swipe && m_phase != Phase::SwipeBack)
	{
		menuAlpha = 1.0f;
		return;
	}

	// 出ていく画面は、入れ替える所まで親指と同じ向きへ少しずれながら薄くなる。入ってくる画面は、反対側から少しずれて濃くなる
	// 上へスワイプ（メニューへ）なら dir は +1、下へ（ロゴへ戻る）なら -1（ずらすのは縦。画面の座標は上がプラス）
	const bool isForward = m_phase == Phase::Swipe;
	const float dir = isForward ? 1.0f : -1.0f;
	const float rate = GetSwipeRate();
	const float switchRate = GetSwipeSwitchRate();
	float outAlpha = 0.0f;
	float outOffset = 0.0f;
	float inAlpha = 0.0f;
	float inOffset = 0.0f;
	if (rate < switchRate)
	{
		const float outRate = rate / switchRate;
		outAlpha = 1.0f - outRate * 0.5f;
		outOffset = dir * m_menuParam.swipeSlide * outRate;
	}
	else
	{
		const float inRate = (rate - switchRate) / (1.0f - switchRate);
		inAlpha = inRate;
		inOffset = -dir * m_menuParam.swipeSlide * (1.0f - inRate);
	}

	logoAlpha = isForward ? outAlpha : inAlpha;
	logoOffset = isForward ? outOffset : inOffset;
	menuAlpha = isForward ? inAlpha : outAlpha;
	menuOffset = isForward ? inOffset : outOffset;
}

bool TitleScene::IsSwipeGlitch() const
{
	if (m_phase != Phase::Swipe && m_phase != Phase::SwipeBack)
	{
		return false;
	}
	// 入れ替える瞬間の前後 glitchTime の間
	const float switchTime = GetSwipeSwitchRate() * GetSwipeTime();
	return fabsf(m_phaseTime - switchTime) < m_param.glitchTime * 0.5f;
}

float TitleScene::GetSwipeTime() const
{
	return (m_phase == Phase::SwipeBack) ? m_menuParam.swipeBackTime : m_menuParam.swipeTime;
}

float TitleScene::GetSwipeSwitchRate() const
{
	return (m_phase == Phase::SwipeBack) ? m_menuParam.swipeBackSwitchRate : m_menuParam.swipeSwitchRate;
}

float TitleScene::GetSwipeRate() const
{
	return min(m_phaseTime / GetSwipeTime(), 1.0f);
}

void TitleScene::DrawCode(const float alpha, const float panelScale)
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
}

void TitleScene::DrawLogoPage(RenderContext& rc, const float alpha, const float offsetY, const float panelScale)
{
	if (alpha <= 0.0f)
	{
		return;
	}
	const float x = m_panelCenter.x;
	// 中心の高さをずらす（スワイプ）。以下の高さはすべてここから
	const float centerY = m_panelCenter.y + offsetY * panelScale;

	// ロゴ: ふだんは光る本番の画像。ときどき（と、スワイプで入れ替わる瞬間）色ずれのグリッチ版に切り替え、左右に震わせて帯を重ねる
	const bool isSwipeGlitch = IsSwipeGlitch();
	const bool isGlitch = fmodf(m_time, m_param.glitchInterval) < m_param.glitchTime || isSwipeGlitch;
	SpriteRender& logo = isGlitch ? m_logoGlitch : m_logo;
	const float shake = isGlitch ? static_cast<float>(std::rand() % (m_param.logoShake * 2 + 1) - m_param.logoShake) : 0.0f;
	const float logoScale = isGlitch ? m_param.logoGlitchScale : 1.0f;
	logo.SetMulColor(Vector4(1.0f, 1.0f, 1.0f, alpha));
	logo.SetPosition(Vector3(x + shake * panelScale, centerY + m_param.logoY * panelScale, 0.0f));
	logo.SetScale(Vector3(logoScale * panelScale, logoScale * panelScale, 1.0f));
	logo.Update();
	logo.Draw(rc);

	// スワイプの瞬間の帯は Render が 1 回だけ描く（1 つの板は 1 フレームに 1 回しか描けないため）
	if (isGlitch && !isSwipeGlitch)
	{
		m_glitch.Update(Vector2(x, centerY + m_param.logoY * panelScale), Vector4(1.0f, 1.0f, 1.0f, alpha), 1.0f, 0.0f, 0.0f, panelScale);
		m_glitch.Draw();
	}

	// 「> PRESS ANY BUTTON_」の「_」はカーソルのように点滅する。押したら付けたままにする
	const bool isCursorOn = m_phase != Phase::Idle || fmodf(m_time, m_param.cursorBlinkTime * 2.0f) < m_param.cursorBlinkTime;
	m_press.SetText(isCursorOn ? PRESS_TEXT_CURSOR : PRESS_TEXT);
	m_press.SetColor(Vector4(m_param.pressColor.x, m_param.pressColor.y, m_param.pressColor.z, alpha));
	m_press.SetPosition(Vector2(x, centerY + m_param.pressY * panelScale), panelScale);
	m_press.Draw();
}

void TitleScene::DrawMenuPage(RenderContext& rc, const float alpha, const float offsetY, const float panelScale)
{
	if (alpha <= 0.0f)
	{
		return;
	}
	const float y = offsetY * panelScale;

	// 帯を先に描き、その上に文字を重ねる（2D は描く予約をした順に重なる）
	const int selected = m_menuSelector.GetIndex();
	const Vector4& cursorColor = m_menuParam.menuCursorColor;
	// Vector2 には足し算がないので、y だけずらす
	Vector2 cursorPosition = GetMenuItemPosition(selected, panelScale);
	cursorPosition.y += y;
	m_menuCursor.Update(cursorPosition, Vector4(cursorColor.x, cursorColor.y, cursorColor.z, cursorColor.w * alpha), 1.0f, 0.0f, 0.0f, panelScale);
	m_menuCursor.Draw();

	for (int i = 0; i < MENU_ITEM_NUM; i++)
	{
		const Vector4& color = (i == selected) ? m_menuParam.menuSelectedColor : m_menuParam.menuUnselectedColor;
		Vector2 itemPosition = GetMenuItemPosition(i, panelScale);
		itemPosition.y += y;
		m_menuItems[i].SetColor(Vector4(color.x, color.y, color.z, color.w * alpha));
		m_menuItems[i].SetPosition(itemPosition, panelScale);
		m_menuItems[i].Draw(rc);
	}

	const Vector4& guideColor = m_menuParam.menuGuideColor;
	m_menuGuide.SetColor(Vector4(guideColor.x, guideColor.y, guideColor.z, guideColor.w * alpha));
	m_menuGuide.SetPosition(Vector2(m_panelCenter.x, m_panelCenter.y + y + m_menuParam.menuGuideY * panelScale), panelScale);
	m_menuGuide.Draw(rc);
}

void TitleScene::DrawTouch(const float panelScale)
{
	// 設定を出している間は、親指は画面の外（寄っているので見えない）
	if (m_phase == Phase::Settings)
	{
		return;
	}

	// スワイプの光の跡: 親指の先が通った所に置いた点を、古いほど薄く小さく描く
	for (int i = 0; i < TRAIL_POINT_NUM; i++)
	{
		const float life = 1.0f - m_trailAges[i] / m_menuParam.swipeTrailLifeTime;
		if (life <= 0.0f)
		{
			continue;
		}
		m_trailDots[i].Update(m_trailPoints[i], Vector4(1.0f, 1.0f, 1.0f, life), 0.0f, 0.0f, 0.0f, (0.4f + 0.6f * life) * panelScale);
		m_trailDots[i].Draw();
	}

	// ゲームスタートを押す間は、その文字の所に輪を出して広げる。それ以外は、親指の先（骨の位置）でゆっくり脈打つ
	const bool isTapping = m_phase == Phase::Tap || m_phase == Phase::Zoom || m_phase == Phase::Flash;
	const float press = (m_phase == Phase::Tap) ? min(m_phaseTime / m_param.tapTime, 1.0f) : (isTapping ? 1.0f : 0.0f);
	const Vector2 position = isTapping ? GetMenuItemPosition(MENU_GAME_START, panelScale) : m_touchPosition;
	m_touch.Update(position, Vector4::White, press);
	m_touch.Draw();
}

void TitleScene::DrawFloatingDigits(const float panelScale, const float alpha)
{
	for (int i = 0; i < FLOAT_DIGIT_NUM; i++)
	{
		// ゆっくり上下にただよい、ちらつく。色は緑とマゼンタを混ぜる（企画書の絵）
		const float phase = m_time * 1.3f + i * 1.7f;
		const Vector2 position(FLOAT_DIGIT_POSITIONS[i].x * panelScale, (FLOAT_DIGIT_POSITIONS[i].y + sinf(phase) * 10.0f) * panelScale);
		const float flicker = 0.5f + 0.5f * sinf(phase * 2.3f);
		const Vector4 color = (i == 2) ? m_param.alertColor : m_param.codeColor;
		m_floatDigits[i].SetColor(Vector4(color.x, color.y, color.z, (0.4f + 0.5f * flicker) * alpha));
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
	// オープニング動画の間は、動画だけを画面いっぱいに描く
	if (m_phase == Phase::Opening)
	{
		m_movie.Draw();
		return;
	}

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
	m_arms.Draw();

	// 2D: 端末の画面（押した後は白く光る。オープニングの引き始めは、動画の最後の白から戻っていく）
	float flash = 0.0f;
	if (m_phase == Phase::Flash)
	{
		flash = min(m_phaseTime / m_param.flashTime, 1.0f);
	}
	else if (m_phase == Phase::OpeningPull)
	{
		flash = 1.0f - SmoothStep(min(m_phaseTime / m_openingParam.flashFadeTime, 1.0f));
	}
	const float panelScale = m_panelSize.y / m_panelBaseHeight;
	m_panel.Update(m_panelCenter, Vector4::White, 0.0f, flash, m_panelSize.y / max(m_panelSize.x, 1.0f), panelScale);
	m_panel.Draw();

	// 画面の中身（コード・ロゴの画面・メニューの画面）。設定へ寄っていく間は薄くして、設定の文字と入れ替える
	const float settingsRate = SmoothStep(m_settingsZoom);
	const float contentAlpha = (1.0f - flash) * (1.0f - settingsRate);
	DrawCode(contentAlpha, panelScale);
	float logoAlpha = 0.0f;
	float logoOffset = 0.0f;
	float menuAlpha = 0.0f;
	float menuOffset = 0.0f;
	CalcPageLook(logoAlpha, logoOffset, menuAlpha, menuOffset);
	DrawLogoPage(rc, contentAlpha * logoAlpha, logoOffset, panelScale);
	DrawMenuPage(rc, contentAlpha * menuAlpha, menuOffset, panelScale);
	if (IsSwipeGlitch())
	{
		m_glitch.Update(Vector2(m_panelCenter.x, m_panelCenter.y + m_param.logoY * panelScale), Vector4::White, 1.0f, 0.0f, 0.0f, panelScale);
		m_glitch.Draw();
	}

	// 設定: 寄りきる少し前（settingsShowRate）から濃くする。大きさは、端末の画面の高さに合わせて 1920×1080 の配置を縮める
	if (m_phase == Phase::Settings)
	{
		const float settingsAlpha = max(0.0f, (settingsRate - m_menuParam.settingsShowRate) / (1.0f - m_menuParam.settingsShowRate));
		m_settingsMenu.Draw(rc, m_panelCenter, m_panelSize.y / UI_SPACE_HEIGHT, settingsAlpha, false);
	}

	DrawTouch(panelScale);
	DrawFloatingDigits(panelScale, 1.0f - settingsRate);
}
