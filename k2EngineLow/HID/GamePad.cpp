/*!
*@brief	パッド。
*/
#include "k2EngineLowPreCompile.h"
#include "GamePad.h"
#include <limits.h>
#include <SDL3/SDL.h>

namespace nsK2EngineLow {
#define INPUT_DEADZONE  ( 0.24f * FLOAT(0x7FFF) )  // Default to 24% of the +/- 32767 range.   This is a reasonable default value but can be altered if needed.
	std::array<GamePad*, GamePad::CONNECT_PAD_MAX> g_pad;

	namespace {
		/*!
		*@brief	仮想ボタンとXBoxコントローラのボタンとの関連付けを表す構造体。
		*/
		struct VirtualPadToXPad {
			EnButton vButton;		//!<仮想ボタン。
			DWORD	 xButton;		//!<XBoxコントローラのボタン。
		};

		const VirtualPadToXPad vPadToXPadTable[enButtonNum] = {
			{ enButtonUp		, XINPUT_GAMEPAD_DPAD_UP },
			{ enButtonDown		, XINPUT_GAMEPAD_DPAD_DOWN },
			{ enButtonLeft		, XINPUT_GAMEPAD_DPAD_LEFT },
			{ enButtonRight		, XINPUT_GAMEPAD_DPAD_RIGHT },
			{ enButtonA			, XINPUT_GAMEPAD_A },
			{ enButtonB			, XINPUT_GAMEPAD_B },
			{ enButtonY			, XINPUT_GAMEPAD_Y },
			{ enButtonX			, XINPUT_GAMEPAD_X },
			{ enButtonSelect	, XINPUT_GAMEPAD_BACK },
			{ enButtonStart		, XINPUT_GAMEPAD_START },
			{ enButtonRB1		, XINPUT_GAMEPAD_RIGHT_SHOULDER },
			{ enButtonRB2		, 0 },
			{ enButtonRB3		, XINPUT_GAMEPAD_RIGHT_THUMB },
			{ enButtonLB1		, XINPUT_GAMEPAD_LEFT_SHOULDER },
			{ enButtonLB2		, 0 },
			{ enButtonLB3		, XINPUT_GAMEPAD_LEFT_THUMB },
		};
		/*!
		*@brief	仮想ボタンとキーボードとの関連付けを表す構造体。
		*/
		struct VirtualPadToKeyboard {
			EnButton vButton;		//!<仮想ボタン
			DWORD keyCoord1;		//!<キーボードのキーコード。
			DWORD keyCoord2;		//!<キーボードのキーコード。
		};
		const VirtualPadToKeyboard vPadToKeyboardTable[enButtonNum] = {
			{ enButtonUp		, VK_NUMPAD8,	'8' 		},
			{ enButtonDown		, VK_NUMPAD2,	'2' 		},
			{ enButtonLeft		, VK_NUMPAD4,	'4' 		},
			{ enButtonRight		, VK_NUMPAD6,	'6' 		},
			{ enButtonA			, 'J',			0xFFFFFFFF	},
			{ enButtonB			, 'K',			0xFFFFFFFF	},
			{ enButtonY			, 'I',			0xFFFFFFFF	},
			{ enButtonX			, 'L',			0xFFFFFFFF	},
			{ enButtonSelect	, VK_SPACE,		0xFFFFFFFF	},
			{ enButtonStart		, VK_RETURN,	0xFFFFFFFF	},
			{ enButtonRB1		, '7',			0xFFFFFFFF	},
			{ enButtonRB2		, '8',			0xFFFFFFFF	},
			{ enButtonRB3		, '9',			0xFFFFFFFF	},
			{ enButtonLB1		, 'B',			0xFFFFFFFF	},
			{ enButtonLB2		, 'N',			0xFFFFFFFF	},
			{ enButtonLB3		, 'M',			0xFFFFFFFF	},
		};
	}
	namespace {
		/*!
		*@brief	SDL3 で開いたパッド。添え字がパッド番号（g_pad の番号）。
		*@details	XInput は Xbox のパッドしか読めないので、SDL3 で DualSense やプロコンも読む。
		*			抜けたパッドより後ろは前へ詰めるので、1 台だけなら必ず 0 番になる。
		*/
		SDL_Gamepad* g_sdlPads[GamePad::MAX_PAD] = { nullptr };
		bool g_isSdlInitTried = false;	//!<SDL の初期化を試したか。
		bool g_isSdlReady = false;		//!<SDL の初期化に成功したか。

		/*!
		*@brief	SDL のボタンと XInput のボタンの対応。
		*@details	SDL のボタンは「位置」で決まる（SOUTH は右の 4 つのうち下）。
		*			Xbox の A、DualSense の×、プロコンの B が、どれも enButtonA になる。
		*/
		struct SdlButtonToXButton {
			SDL_GamepadButton sdlButton;	//!<SDL のボタン。
			WORD xButton;					//!<XInput のボタン。
		};
		const SdlButtonToXButton sdlToXButtonTable[] = {
			{ SDL_GAMEPAD_BUTTON_DPAD_UP		, XINPUT_GAMEPAD_DPAD_UP },
			{ SDL_GAMEPAD_BUTTON_DPAD_DOWN		, XINPUT_GAMEPAD_DPAD_DOWN },
			{ SDL_GAMEPAD_BUTTON_DPAD_LEFT		, XINPUT_GAMEPAD_DPAD_LEFT },
			{ SDL_GAMEPAD_BUTTON_DPAD_RIGHT		, XINPUT_GAMEPAD_DPAD_RIGHT },
			{ SDL_GAMEPAD_BUTTON_SOUTH			, XINPUT_GAMEPAD_A },
			{ SDL_GAMEPAD_BUTTON_EAST			, XINPUT_GAMEPAD_B },
			{ SDL_GAMEPAD_BUTTON_WEST			, XINPUT_GAMEPAD_X },
			{ SDL_GAMEPAD_BUTTON_NORTH			, XINPUT_GAMEPAD_Y },
			{ SDL_GAMEPAD_BUTTON_BACK			, XINPUT_GAMEPAD_BACK },
			{ SDL_GAMEPAD_BUTTON_START			, XINPUT_GAMEPAD_START },
			{ SDL_GAMEPAD_BUTTON_LEFT_SHOULDER	, XINPUT_GAMEPAD_LEFT_SHOULDER },
			{ SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER	, XINPUT_GAMEPAD_RIGHT_SHOULDER },
			{ SDL_GAMEPAD_BUTTON_LEFT_STICK		, XINPUT_GAMEPAD_LEFT_THUMB },
			{ SDL_GAMEPAD_BUTTON_RIGHT_STICK	, XINPUT_GAMEPAD_RIGHT_THUMB },
		};

		/*!
		*@brief	SDL を初めて使うときに 1 回だけ初期化する。
		*/
		void InitSdl()
		{
			if (g_isSdlInitTried) {
				return;
			}
			g_isSdlInitTried = true;
			//ゲームの窓が手前でなくてもパッドを読む（XInput のときと同じ動き）。
			SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
			if (!SDL_Init(SDL_INIT_GAMEPAD)) {
				//失敗してもキーボードで遊べるので止めない。
				OutputDebugStringA("SDL_Init(SDL_INIT_GAMEPAD) failed: ");
				OutputDebugStringA(SDL_GetError());
				OutputDebugStringA("\n");
				return;
			}
			g_isSdlReady = true;
			atexit(SDL_Quit);
		}
		/*!
		*@brief	つながったパッドを開いて、空いている番号に入れる。
		*/
		void OpenSdlPad(SDL_JoystickID id)
		{
			for (SDL_Gamepad* pad : g_sdlPads) {
				if (pad != nullptr && SDL_GetGamepadID(pad) == id) {
					//もう開いている。
					return;
				}
			}
			for (SDL_Gamepad*& pad : g_sdlPads) {
				if (pad == nullptr) {
					pad = SDL_OpenGamepad(id);
					return;
				}
			}
			//空きがない（5 台目）ときは使わない。
		}
		/*!
		*@brief	抜けたパッドを閉じて、後ろのパッドを前へ詰める。
		*/
		void CloseSdlPad(SDL_JoystickID id)
		{
			for (int i = 0; i < GamePad::MAX_PAD; i++) {
				if (g_sdlPads[i] == nullptr || SDL_GetGamepadID(g_sdlPads[i]) != id) {
					continue;
				}
				SDL_CloseGamepad(g_sdlPads[i]);
				for (int j = i; j < GamePad::MAX_PAD - 1; j++) {
					g_sdlPads[j] = g_sdlPads[j + 1];
				}
				g_sdlPads[GamePad::MAX_PAD - 1] = nullptr;
				return;
			}
		}
		/*!
		*@brief	SDL のスティックの値（-32768～32767）を XInput の値にする。
		*@param[in]	isFlip	true なら上下を逆にする（SDL は下がプラス、XInput は上がプラス）。
		*/
		SHORT ToXInputStick(Sint16 value, bool isFlip)
		{
			int v = isFlip ? -static_cast<int>(value) : static_cast<int>(value);
			if (v > SHRT_MAX) {
				v = SHRT_MAX;
			}
			return static_cast<SHORT>(v);
		}
		/*!
		*@brief	SDL のトリガーの値（0～32767）を XInput の値（0～255）にする。
		*@details	DualSense などのアナログのトリガーは、離していても少し値が出ることがあるので、
		*			XInput のしきい値より小さい値は 0 にする（UpdateCore は 0 でなければ押したことにするため）。
		*/
		BYTE ToXInputTrigger(Sint16 value)
		{
			int v = static_cast<int>(value) * 255 / SDL_JOYSTICK_AXIS_MAX;
			if (v < XINPUT_GAMEPAD_TRIGGER_THRESHOLD) {
				v = 0;
			}
			if (v > 255) {
				v = 255;
			}
			return static_cast<BYTE>(v);
		}
		/*!
		*@brief	SDL のパッドの状態を XINPUT_STATE に詰め替える。
		*@details	詰め替えれば、デッドゾーンや正規化は今までの UpdateCore がそのまま使える。
		*/
		void ToXInputState(SDL_Gamepad* pad, XINPUT_STATE& state)
		{
			memset(&state, 0, sizeof(state));
			for (const SdlButtonToXButton& sdlToXButton : sdlToXButtonTable) {
				if (SDL_GetGamepadButton(pad, sdlToXButton.sdlButton)) {
					state.Gamepad.wButtons |= sdlToXButton.xButton;
				}
			}
			state.Gamepad.bLeftTrigger = ToXInputTrigger(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER));
			state.Gamepad.bRightTrigger = ToXInputTrigger(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER));
			state.Gamepad.sThumbLX = ToXInputStick(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX), false);
			state.Gamepad.sThumbLY = ToXInputStick(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY), true);
			state.Gamepad.sThumbRX = ToXInputStick(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTX), false);
			state.Gamepad.sThumbRY = ToXInputStick(SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHTY), true);
		}
	}
	GamePad::GamePad()
	{
		memset(&m_state, 0, sizeof(m_state));
		memset(m_trigger, 0, sizeof(m_trigger));
		memset(m_press, 0, sizeof(m_press));
	}
	GamePad::~GamePad()
	{
	}
	void GamePad::BeginFrame()
	{
		//パッドを抜き差ししたことを受け取る。SDL_PollEvent の中で、パッドの状態も新しくなる。
		//（エンジンはパッドの数だけ呼ぶが、2 回目からは受け取るものがないだけなので、そのままにしている）
		InitSdl();
		if (!g_isSdlReady) {
			return;
		}
		SDL_Event event;
		while (SDL_PollEvent(&event)) {
			switch (event.type) {
			case SDL_EVENT_GAMEPAD_ADDED:
				OpenSdlPad(event.gdevice.which);
				break;
			case SDL_EVENT_GAMEPAD_REMOVED:
				CloseSdlPad(event.gdevice.which);
				break;
			default:
				break;
			}
		}
	}
	void GamePad::SetRumble(int padNo, float normalizedPower, float durationSec)
	{
		if (padNo < 0 || padNo >= MAX_PAD || g_sdlPads[padNo] == nullptr) {
			return;
		}
		normalizedPower = max(0.0f, min(normalizedPower, 1.0f));
		durationSec = max(0.0f, durationSec);
		Uint16 power = static_cast<Uint16>(UINT16_MAX * normalizedPower);
		//時間が過ぎると SDL が止める（最長は約 65 秒）。
		Uint32 durationMs = static_cast<Uint32>(durationSec * 1000.0f);
		SDL_RumbleGamepad(g_sdlPads[padNo], power, power, durationMs);
	}
	void GamePad::UpdateCore(XINPUT_STATE xInputState)
	{
		for (const VirtualPadToXPad& vPadToXPad : vPadToXPadTable) {
			if (xInputState.Gamepad.wButtons & vPadToXPad.xButton) {
				m_trigger[vPadToXPad.vButton] = 1 ^ m_press[vPadToXPad.vButton];
				m_press[vPadToXPad.vButton] = 1;
			}
			else {
				m_trigger[vPadToXPad.vButton] = 0;
				m_press[vPadToXPad.vButton] = 0;
			}
		}
		//左トリガー。
		if (xInputState.Gamepad.bLeftTrigger != 0) {
			m_trigger[enButtonLB2] = 1 ^ m_press[enButtonLB2];
			m_press[enButtonLB2] = 1;
		}
		else {
			m_trigger[enButtonLB2] = 0;
			m_press[enButtonLB2] = 0;
		}
		//右トリガー
		if (xInputState.Gamepad.bRightTrigger != 0) {
			m_trigger[enButtonRB2] = 1 ^ m_press[enButtonRB2];
			m_press[enButtonRB2] = 1;
		}
		else {
			m_trigger[enButtonRB2] = 0;
			m_press[enButtonRB2] = 0;
		}
		if ((xInputState.Gamepad.sThumbLX < INPUT_DEADZONE &&
			xInputState.Gamepad.sThumbLX > -INPUT_DEADZONE) &&
			(xInputState.Gamepad.sThumbLY < INPUT_DEADZONE &&
				xInputState.Gamepad.sThumbLY > -INPUT_DEADZONE))
		{
			xInputState.Gamepad.sThumbLX = 0;
			xInputState.Gamepad.sThumbLY = 0;
			m_lStickX = 0.0f;
			m_lStickY = 0.0f;
		}
		else {
			//左スティックの入力量。
			if (xInputState.Gamepad.sThumbLX > 0) {
				m_lStickX = static_cast<float>(xInputState.Gamepad.sThumbLX) / SHRT_MAX;
			}
			else {
				m_lStickX = static_cast<float>(xInputState.Gamepad.sThumbLX) / -SHRT_MIN;
			}
			if (xInputState.Gamepad.sThumbLY > 0) {
				m_lStickY = static_cast<float>(xInputState.Gamepad.sThumbLY) / SHRT_MAX;
			}
			else {
				m_lStickY = static_cast<float>(xInputState.Gamepad.sThumbLY) / -SHRT_MIN;
			}

			// 入力量を正規化する。
			float t = sqrtf(m_lStickX * m_lStickX + m_lStickY * m_lStickY);
			if (t > 0.001f) {
				m_lStickX /= t;
				m_lStickY /= t;
			}
		}

		if ((xInputState.Gamepad.sThumbRX < INPUT_DEADZONE &&
			xInputState.Gamepad.sThumbRX > -INPUT_DEADZONE) &&
			(xInputState.Gamepad.sThumbRY < INPUT_DEADZONE &&
				xInputState.Gamepad.sThumbRY > -INPUT_DEADZONE))
		{
			xInputState.Gamepad.sThumbRX = 0;
			xInputState.Gamepad.sThumbRY = 0;
			m_rStickX = 0.0f;
			m_rStickY = 0.0f;
		}
		else {
			//右スティックの入力量。
			if (xInputState.Gamepad.sThumbRX > 0) {
				m_rStickX = static_cast<float>(xInputState.Gamepad.sThumbRX) / SHRT_MAX;
			}
			else {
				m_rStickX = static_cast<float>(xInputState.Gamepad.sThumbRX) / -SHRT_MIN;
			}
			if (xInputState.Gamepad.sThumbRY > 0) {
				m_rStickY = static_cast<float>(xInputState.Gamepad.sThumbRY) / SHRT_MAX;
			}
			else {
				m_rStickY = static_cast<float>(xInputState.Gamepad.sThumbRY) / -SHRT_MIN;
			}
			// 入力量を正規化する。
			float t = sqrtf(m_rStickX * m_rStickX + m_rStickY * m_rStickY);
			if (t > 0.001f) {
				m_rStickX /= t;
				m_rStickY /= t;
			}
		}
	}
	void GamePad::Update(const XINPUT_STATE& xInputState)
	{
		m_state.bConnected = true;
		UpdateCore(xInputState);
	}
	void GamePad::Update()
	{
		SDL_Gamepad* sdlPad = nullptr;
		if (0 <= m_padNo && m_padNo < MAX_PAD) {
			sdlPad = g_sdlPads[m_padNo];
		}
		if (sdlPad != nullptr) {
			//接続されている。SDL の状態を XInput の形に詰め替えて、今までと同じ処理に渡す。
			ToXInputState(sdlPad, m_state.state);
			m_state.bConnected = true;
			UpdateCore(m_state.state);
		}
		else {
			//接続されていない場合はキーボードの入力でエミュレートする。
			if (m_state.bConnected) {
				//未接続になった。
				memset(&m_state, 0, sizeof(m_state));
				memset(m_trigger, 0, sizeof(m_trigger));
				memset(m_press, 0, sizeof(m_press));
			}
			m_lStickX = 0.0f;
			m_lStickY = 0.0f;
			m_rStickX = 0.0f;
			m_rStickY = 0.0f;

			if (GetAsyncKeyState(VK_LEFT)) {
				m_rStickX = -1.0f;
			}
			else if (GetAsyncKeyState(VK_RIGHT)) {
				m_rStickX = 1.0f;
			}
			if (GetAsyncKeyState(VK_UP)) {
				m_rStickY = 1.0f;
			}
			else if (GetAsyncKeyState(VK_DOWN)) {
				m_rStickY = -1.0f;
			}
			//スティックの入力量を正規化。
			float t = fabsf(m_rStickX) + fabsf(m_rStickY);
			if (t > 0.0f) {
				m_rStickX /= t;
				m_rStickY /= t;
			}

			if (GetAsyncKeyState('A')) {
				m_lStickX = -1.0f;
			}
			else if (GetAsyncKeyState('D')) {
				m_lStickX = 1.0f;
			}
			if (GetAsyncKeyState('W')) {
				m_lStickY = 1.0f;
			}
			else if (GetAsyncKeyState('S')) {
				m_lStickY = -1.0f;
			}
			//スティックの入力量を正規化。
			t = fabsf(m_lStickX) + fabsf(m_lStickY);
			if (t > 0.0f) {
				m_lStickX /= t;
				m_lStickY /= t;
			}

			for (const VirtualPadToKeyboard& vPadToKeyboard : vPadToKeyboardTable) {
				if (GetAsyncKeyState(vPadToKeyboard.keyCoord1)) {
					//優先順位１番目のキー。
					m_trigger[vPadToKeyboard.vButton] = 1 ^ m_press[vPadToKeyboard.vButton];
					m_press[vPadToKeyboard.vButton] = 1;
				}
				else if (vPadToKeyboard.keyCoord2 != 0xFFFFFFFF
					&& GetAsyncKeyState(vPadToKeyboard.keyCoord2)) {
					//優先順位２番目のキー。
					m_trigger[vPadToKeyboard.vButton] = 1 ^ m_press[vPadToKeyboard.vButton];
					m_press[vPadToKeyboard.vButton] = 1;
				}
				else {
					m_trigger[vPadToKeyboard.vButton] = 0;
					m_press[vPadToKeyboard.vButton] = 0;
				}
			}
		}
	}
}
