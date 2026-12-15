#include "stdafx.h"
#include "Game.h"
#include "actor/BattleCharacter.h"
#include "camera/GameCamera.h"
#include "param/GameParam.h"
#include "weapon/BulletSystem.h"
#include "input/InputManager.h"
#include "effect/EffectManager.h"
#include "sound/GameSound.h"
#include "scene/Fade.h"
#include "scene/ResultScene.h"
#include "scene/TitleScene.h"
#include "debug/LoadTimer.h"

namespace
{
	/** BGM の層。並びは Game::m_bgmLayerRates と同じ（Lv1・Lv3・全部） */
	const EnSound BGM_LAYERS[] = { EnSound::BgmLv1, EnSound::BgmLv3, EnSound::Bgm };
}

Game::~Game()
{
	// ポーズのまま消えても、次のシーンの時間が止まらないように戻す
	if (g_gameTime != nullptr)
	{
		g_gameTime->DisableFixedFrameDeltaTime();
	}
	DeleteGO(m_player);
	m_enemySpawner.DeleteAll();
	DeleteGO(m_gameCamera);
	DeleteGO(m_bulletSystem);
	DeleteGO(m_enemyBulletSystem);
	m_stage.DeleteAll();
	// アプリを閉じるときは、エンジンが GameObject を全部順に delete するので、ループの音が先に消えていることがある
	// （消えた音に Stop を呼ぶと落ちる）。エンジンはその前に g_gameTime を nullptr にするので、それで見分けて音に触らない
	// （音のエンジンもすぐ後に丸ごと消えるので、止めなくてよい）
	if (g_gameTime != nullptr)
	{
		nsSound::StopAllLoops();
	}
}

bool Game::Start()
{
	// 最初の 1 回だけ：時間を止めて、やることを並べる
	if (m_loadTasks.empty())
	{
		// 読み込みの間は時間を 0 にする（先に作り終わったプレイヤーや敵が、遊び始める前に動かないように。ポーズと同じ仕組み）
		g_gameTime->EnableFixedFrameDeltaTime(0.0f);
		BuildLoadTasks();
		m_lastLoadTime = std::chrono::steady_clock::now();
	}

	const auto frameStart = std::chrono::steady_clock::now();

	// 1 フレームの中では、前のフレームで NewGO したもの（プレイヤーや敵）の Start が、この Start より先に動く
	// 前の Start を抜けてから長くたっている＝このフレームはそれだけでもう重いので、作業を足さずに次のフレームへ回す
	// 続けて休むのは LOAD_MAX_REST_COUNT 回まで（PC が遅くて毎フレーム重いときに、読み込みが止まらないように）
	const std::chrono::duration<float> sinceLastLoad = frameStart - m_lastLoadTime;
	if (sinceLastLoad.count() >= LOAD_BUSY_SEC && m_loadRestCount < LOAD_MAX_REST_COUNT)
	{
		m_loadRestCount++;
		m_lastLoadTime = std::chrono::steady_clock::now();
		return false;
	}
	m_loadRestCount = 0;

	// 1 フレームに LOAD_BUDGET_SEC まで、作業を前から順に進める
	while (m_loadTaskIndex < static_cast<int>(m_loadTasks.size()))
	{
		// 今の作業をやる。false（まだ続きがある）なら、続きは次のフレーム
		if (!m_loadTasks[m_loadTaskIndex]())
		{
			m_lastLoadTime = std::chrono::steady_clock::now();
			return false;
		}
		m_loadTaskIndex++;

		// 予算を使い切ったら、次のフレームへ
		const std::chrono::duration<float> elapsed = std::chrono::steady_clock::now() - frameStart;
		if (elapsed.count() >= LOAD_BUDGET_SEC)
		{
			m_lastLoadTime = std::chrono::steady_clock::now();
			return false;
		}
	}
	// 全部終わった（ここで初めて IsStart() が true になり、IsReady() も true になる）
	return true;
}

void Game::Update()
{
	// 遊び始めるまで（タイトルがトンネルを見せている間）は、何もしない
	if (!m_isBegun)
	{
		return;
	}

	InputManager& input = InputManager::GetInstance();
	input.Update();

	if (m_leaveTo != LEAVE_NONE)
	{
		UpdateLeave();
		return;
	}
	if (m_isPaused)
	{
		UpdatePause();
		return;
	}
	// ポーズを閉じたフレームは、閉じた A をプレイヤーに渡さないように、次のフレームで入力を戻す
	if (m_isInputRestorePending)
	{
		m_playerController.SetInput(&input);
		m_isInputRestorePending = false;
	}
	// 突破の演出の間は、ポーズもやり直しもさせない（演出の途中でプレイヤーやカメラを戻すと、演出と食い違うため）
	const bool isBreaching = m_firewallBreach.IsActive();
	if (input.IsTrigger(EnInputAction::Pause) && !isBreaching)
	{
		SetPaused(true);
		return;
	}

	m_debugManager.Update();
	// Back ボタン（キーボードはスペース）でも最初からやり直せる。デバッグ画面のない Release でも使える（試遊会用）
	const bool isRestartPressed = InputManager::GetInstance().IsTrigger(EnInputAction::Restart);
	const bool isResetRequested = m_debugManager.ConsumeResetRequest();
	if ((isResetRequested || isRestartPressed) && !isBreaching)
	{
		Reset();
	}
	m_stage.Update();
	m_enemySpawner.Update();
	m_checkpoint.Update();
	m_giantFirewall.Update();
	// 判定の線を越えたかを見るので、巨大ファイアウォールの後に動かす
	m_firewallBreach.Update();
	m_hud.Update();
	m_levelUpFlash.Update();
	m_defeatFlash.Update();
	m_defeatBurst.Update();
	m_speedAura.Update();
	m_speedLines.Update();
	// 撃破の光がメーターに届いたら、メーターを光らせて針を跳ねさせる
	if (m_defeatBurst.IsArrived())
	{
		m_hud.PulseSpeedMeter();
	}
	// 足音は、プレイヤーが地上か壁を走っているときだけ（歩く敵も Run になるので、キャラの中では鳴らさない）
	const EnCharacterState playerState = m_player->GetCurrentState();
	nsSound::SetLoop(EnSound::Run, playerState == EnCharacterState::Run || playerState == EnCharacterState::WallRun);
	// スイングの「シュィーン」は、速いほど大きく高くする（スイングの速さの上限で最大）
	const float swingSpeedRate = min(m_player->GetMoveSpeed().Length() / m_player->GetParam().swing.maxSpeed, 1.0f);
	const float swingVolumeRate = m_soundMix.swingMinVolumeRate + (1.0f - m_soundMix.swingMinVolumeRate) * swingSpeedRate;
	const float swingPitch = m_soundMix.swingMinPitch + (m_soundMix.swingMaxPitch - m_soundMix.swingMinPitch) * swingSpeedRate;
	nsSound::SetLoop(EnSound::Swing, playerState == EnCharacterState::Swing, swingVolumeRate, swingPitch);
	// OVERDRIVE: 入った瞬間に 1 回鳴らし、その間ずっとうなりを鳴らす
	const bool isOverdrive = m_player->GetSpeedSystem().IsOverdrive();
	if (isOverdrive && !m_wasOverdrive)
	{
		nsSound::Play(EnSound::OverdriveStart);
	}
	nsSound::SetLoop(EnSound::OverdriveLoop, isOverdrive);
	m_wasOverdrive = isOverdrive;
	UpdateBgm();

	// 突破の演出（GOAL か ACCESS DENIED）を見せ終わったら、リザルトへ
	if (m_firewallBreach.IsFinished())
	{
		StartLeave(LEAVE_TO_RESULT);
	}
}

void Game::SetPaused(const bool isPaused)
{
	m_isPaused = isPaused;
	if (isPaused)
	{
		// ほかのオブジェクトは g_gameTime の 1 フレームの時間で動くので、0 にすると全部止まる（描くのは続く）
		g_gameTime->EnableFixedFrameDeltaTime(0.0f);
		// 時間が 0 でも、ジャンプや射撃のボタンは効いてしまうので、プレイヤーへの入力を止める
		m_playerController.SetInput(nullptr);
		StopLoopSounds();
		nsSound::Play(EnSound::PauseOpen);
		m_pauseMenu.Open();
		m_isSettingsOpen = false;
		return;
	}

	g_gameTime->DisableFixedFrameDeltaTime();
	m_isInputRestorePending = true;
}

void Game::Begin()
{
	m_isBegun = true;
	g_gameTime->DisableFixedFrameDeltaTime();
	if (m_fade != nullptr)
	{
		m_fade->StartFadeIn(m_gameParam.fadeTime);
	}
}

void Game::UpdatePause()
{
	// 設定画面を開いている間は、そちらだけを動かす。閉じたらポーズのメニューへ戻る（「設定」を選んだまま）
	if (m_isSettingsOpen)
	{
		if (m_settingsMenu.Update(InputManager::GetInstance()))
		{
			m_isSettingsOpen = false;
		}
		return;
	}

	switch (m_pauseMenu.Update(InputManager::GetInstance()))
	{
	case PauseMenu::Choice::Settings:
		m_settingsMenu.Open();
		m_isSettingsOpen = true;
		break;
	case PauseMenu::Choice::Resume:
		SetPaused(false);
		break;
	case PauseMenu::Choice::Checkpoint:
		SetPaused(false);
		m_checkpoint.Respawn();
		break;
	case PauseMenu::Choice::Title:
		SetPaused(false);
		StartLeave(LEAVE_TO_TITLE);
		break;
	case PauseMenu::Choice::None:
		break;
	}
}

void Game::StartLeave(const int next)
{
	m_leaveTo = next;
	m_playerController.SetInput(nullptr);
	m_isInputRestorePending = false;
	StopLoopSounds();
	if (m_fade != nullptr)
	{
		m_fade->StartFadeOut(m_gameParam.fadeTime);
	}
}

void Game::UpdateLeave()
{
	if (m_fade != nullptr && !m_fade->IsBlack())
	{
		return;
	}

	if (m_leaveTo == LEAVE_TO_RESULT)
	{
		ResultScene* result = NewGO<ResultScene>(0, "result");
		result->SetResult(m_hud.GetTime(), m_hud.GetAverageLevel(), m_player->GetDefeatCount(), m_hud.GetLevelHistory(), m_firewallBreach.IsCleared());
	}
	else
	{
		NewGO<TitleScene>(0, "title");
	}
	DeleteGO(this);
	// 消えるのはフレームの終わりなので、次のシーンを 2 回作らないように、もう抜けたことにする
	m_leaveTo = LEAVE_NONE;
	m_fade = nullptr;
}

void Game::StopLoopSounds()
{
	nsSound::SetLoop(EnSound::Run, false);
	nsSound::SetLoop(EnSound::Swing, false);
	nsSound::SetLoop(EnSound::OverdriveLoop, false);
	nsSound::SetLoop(EnSound::LaserHum, false);
}

void Game::UpdateBgm()
{
	static_assert(ARRAYSIZE(BGM_LAYERS) == BGM_LAYER_NUM, "BGM_LAYERS の数を BGM_LAYER_NUM と合わせてください");

	// 今の Lv で聞かせる層（0: Lv1、1: Lv3、2: 全部）
	const int level = m_player->GetSpeedSystem().GetLevel();
	int target = 0;
	if (level >= m_soundMix.bgmFullLevel)
	{
		target = 2;
	}
	else if (level >= m_soundMix.bgmLv3Level)
	{
		target = 1;
	}

	// 聞かせる層を 1 に、ほかを 0 に、sound.json の mix.bgmLayerFadeTime 秒かけて近づける
	// 聞こえない層も音量 0 で鳴らし続ける（止めると、次に鳴らしたときに曲の頭から始まって、ほかの層とずれるため）
	const float step = g_gameTime->GetFrameDeltaTime() / m_soundMix.bgmLayerFadeTime;
	for (int i = 0; i < BGM_LAYER_NUM; i++)
	{
		float& rate = m_bgmLayerRates[i];
		rate = (i == target) ? min(rate + step, 1.0f) : max(rate - step, 0.0f);
		nsSound::SetLoop(BGM_LAYERS[i], true, rate);
	}
}

void Game::BuildLoadTasks()
{
	// エフェクトと音の準備。調整用の値（JSON）は、タイトルの間に GamePrefetcher が読んでいる
	m_loadTasks.push_back([this]()
		{
			LoadTimer timer("EffectSound::Load");
			nsEffect::Load();
			nsSound::Load();
			return true;
		});

	// 弾の係（プレイヤー用・敵用）。キャラが Start で FindGO して使うので、キャラより先に作る
	// 弾の係の Start は重い（2 つで約 0.3 秒）ので、ステージを作っている間に済ませて、プレイヤーの Start と同じフレームに重ねない
	m_loadTasks.push_back([this]()
		{
			LoadTimer timer("PlayerBullet::Init");
			m_bulletSystem = NewGO<BulletSystem>(0, "bulletSystem");
			m_bulletSystem->Init("enemy");
			return true;
		});
	m_loadTasks.push_back([this]()
		{
			LoadTimer timer("EnemyBullet::Init");
			m_enemyBulletSystem = NewGO<BulletSystem>(0, "enemyBulletSystem");
			m_enemyBulletSystem->Init("player");
			return true;
		});

	// 箱と背景の見た目
	m_loadTasks.push_back([this]()
		{
			LoadTimer timer("Stage::InitRenderer");
			m_stage.InitRenderer();
			return true;
		});
	// 舞うデータの粒
	m_loadTasks.push_back([this]()
		{
			LoadTimer timer("Stage::InitParticle");
			m_stage.InitParticle();
			return true;
		});
	// 小物の見た目（種類ごとに 1 つの作業。i はループの間に変わるので、値で取り込む）
	for (int i = 0; i < StageParam::PROP_TYPE_COUNT; i++)
	{
		m_loadTasks.push_back([this, i]()
			{
				LoadTimer timer("Stage::InitProp");
				m_stage.InitProp(i);
				return true;
			});
	}
	// 箱・アンカー・ギミックを置き始める（前の分を片づける）
	m_loadTasks.push_back([this]()
		{
			m_stage.BeginBuild();
			return true;
		});
	// 区間を 1 つずつ置く（全部置いたら true。それまでは続きを次のフレームで）
	m_loadTasks.push_back([this]()
		{
			LoadTimer timer("Stage::BuildNextSection");
			return m_stage.BuildNextSection();
		});

	// アンカーを 3 個ずつ置く（全部置いたら true）
	m_loadTasks.push_back([this]()
		{
			LoadTimer timer("Stage::PlaceNextAnchors");
			return m_stage.PlaceNextAnchors();
		});

	// プレイヤーも敵も同じ BattleCharacter。違うのは、渡す設定（JSON）と Controller だけ
	m_loadTasks.push_back([this]()
		{
			LoadTimer timer("Player::Init");
			m_player = NewGO<BattleCharacter>(0, "player");
			const std::array<float, 3>& playerStart = nsGameParam::Get().stage.playerStart;
			m_player->SetStartPosition(Vector3(playerStart[0], playerStart[1], playerStart[2]));
			m_playerController.SetInput(&InputManager::GetInstance());
			m_player->SetController(&m_playerController);
			m_player->SetParam(nsGameParam::Get().player);
			return true;
		});

	// ここから下のカメラ・HUD・メニューは、どれもプレイヤーを使うので、プレイヤーの後に作る
	// 重いもの（ロックオン・巨大ファイアウォール・HUD・ポーズメニュー）は 1 つで 1 作業にする（軽いものは予算の中で同じフレームにまとまる）

	// カメラは Start でプレイヤーの位置を読むので、プレイヤーの準備（Start は 3 フレームに分かれている）が終わってから作る
	m_loadTasks.push_back([this]() { return m_player->IsStart(); });

	// カメラとデバッグ画面
	m_loadTasks.push_back([this]()
		{
			LoadTimer timer("Hud::Camera");
			m_gameCamera = NewGO<GameCamera>(1, "gameCamera");
			m_gameCamera->SetTarget(m_player);
			m_gameCamera->SetInput(&InputManager::GetInstance());
			m_debugManager.Init(m_player);
			return true;
		});

	// マルチロックオンのドーナツ
	m_loadTasks.push_back([this]()
		{
			LoadTimer timer("Hud::LockOnHud");
			m_lockOnHud.Init(m_player);
			return true;
		});

	// チェックポイントと巨大ファイアウォール（HUD が両方を使うので、HUD より先）
	m_loadTasks.push_back([this]()
		{
			LoadTimer timer("Hud::GiantFirewall");
			m_checkpoint.Init(m_player);
			m_giantFirewall.Init(m_player);
			return true;
		});

	// HUD が使う相手を覚える（タイム・チェックポイント・巨大ファイアウォール。この 2 つより後）
	m_loadTasks.push_back([this]()
		{
			m_hud.Init(m_player, &m_checkpoint, &m_giantFirewall);
			return true;
		});

	// HUD の部品（スピードメーター・案内・照準・文字・SIGNAL LOST）を 1 フレームに 1 まとまりずつ準備する
	m_loadTasks.push_back([this]()
		{
			LoadTimer timer("Hud::InitNextPart");
			return m_hud.InitNextPart();
		});

	// 画面の光・ギミックが見るプレイヤー・突破の演出（BGM はタイトルの BGM と重ならないように、遊び始めてから UpdateBgm で鳴らす）
	// 突破の演出はカメラ・オーラ・巨大ファイアウォールを借りるだけ（オーラの準備は後の作業だが、使うのは遊び始めてから）
	m_loadTasks.push_back([this]()
		{
			LoadTimer timer("Hud::Flash");
			m_levelUpFlash.Init(m_player);
			m_defeatFlash.Init(m_player);
			m_stage.SetPlayer(m_player);
			m_firewallBreach.Init(m_player, &m_playerController, m_gameCamera, &m_speedAura, &m_giantFirewall);
			return true;
		});

	// 抵抗の殻と撃破の光の粒（板が多いので、ほかと分ける）
	m_loadTasks.push_back([this]()
		{
			LoadTimer timer("Hud::DefeatBurst");
			m_defeatBurst.Init(m_player);
			return true;
		});

	// 炎のオーラ
	m_loadTasks.push_back([this]()
		{
			LoadTimer timer("Effect::SpeedAura");
			m_speedAura.Init(m_player);
			return true;
		});

	// 集中線と端の色（画像を 5 枚読むので、ほかと分ける）
	m_loadTasks.push_back([this]()
		{
			LoadTimer timer("Hud::SpeedLines");
			m_speedLines.Init(m_player);
			return true;
		});

	// ポーズのメニューと設定画面と、黒くする係（黒から戻すのは Begin）
	m_loadTasks.push_back([this]()
		{
			LoadTimer timer("Hud::PauseMenu");
			m_pauseMenu.Init();
			m_settingsMenu.Init();
			m_fade = FindGO<Fade>(Fade::NAME);
			return true;
		});

	// 敵を出す場所（敵はまだ出さない）
	m_loadTasks.push_back([this]()
		{
			LoadTimer timer("enemySpawner::Init");
			m_enemySpawner.Init(m_player);
			return true;
		});

	// 敵を数体ずつ出す（全部出し終わったら true。それまでは false で、続きは次のフレーム）
	m_loadTasks.push_back([this]()
		{
			LoadTimer timer("enemySpawner::SpawnNext");
			return m_enemySpawner.SpawnNext();
		});

	// プレイヤーと敵の準備（Start は何フレームかに分かれている）が全部終わるまで待つ
	m_loadTasks.push_back([this]() { return m_player->IsStart() && m_enemySpawner.IsAllStarted(); });
}

void Game::Reset()
{
	const std::array<float, 3>& playerStart = nsGameParam::Get().stage.playerStart;
	m_player->Respawn(Vector3(playerStart[0], playerStart[1], playerStart[2]));
	m_checkpoint.Reset();
	m_giantFirewall.Reset();
	m_firewallBreach.Reset();
	m_hud.Reset();
	m_defeatFlash.Reset();
	m_defeatBurst.Reset();
	m_levelUpFlash.Reset();
	m_speedAura.Reset();
	m_speedLines.Reset();
	m_wasOverdrive = false;
	m_enemySpawner.Reset();
}

void Game::Render(RenderContext& rc)
{
	// 遊び始めるまで（タイトルがトンネルを見せている間）は、何もしない
	if (!m_isBegun)
	{
		return;
	}

	// 突破の演出の間は、横からの構図を見せるので、HUD・集中線・照準などの画面の飾りを出さない
	const bool isBreaching = m_firewallBreach.IsActive();

	m_stage.Draw(rc);
	m_speedAura.Draw(rc);
	// 集中線と端の色は、ほかの 2D（光・HUD）より下に重ねる
	if (!isBreaching)
	{
		m_speedLines.Draw(rc);
	}
	m_levelUpFlash.Draw(rc);
	m_defeatFlash.Draw(rc);
	// 殻は HUD の下、撃破の光はメーターの上に重ねる（2D は登録した順に描かれる）
	if (!isBreaching)
	{
		m_defeatBurst.DrawShell();
		// PV の撮影で HUD を隠すときは、メーター・タイム・照準・チュートリアルを出さない（撃破の殻と光は演出なので出す）
		if (!m_debugManager.IsHudHidden())
		{
			m_hud.Draw(rc);
		}
		m_defeatBurst.DrawSparks();
		if (!m_debugManager.IsHudHidden())
		{
			m_lockOnHud.Draw(rc);
		}
	}
	m_giantFirewall.Draw(rc);
	m_firewallBreach.Draw();

	// メニューは HUD の上に重ねるので、最後に描く
	if (m_isPaused && m_isSettingsOpen)
	{
		// 設定画面は画面いっぱいに、後ろを暗くして出す
		m_settingsMenu.Draw(rc, Vector2::Zero, 1.0f, 1.0f, true);
	}
	else if (m_isPaused)
	{
		m_pauseMenu.Draw(rc);
	}
}
