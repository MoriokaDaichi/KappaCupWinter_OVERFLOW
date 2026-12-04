#include "stdafx.h"
#include "input/InputManager.h"

#include "settings/GameSettings.h"

namespace
{
    /** EnInputAction の順番に、対応するパッドのボタンを並べる */
    const EnButton ACTION_TO_BUTTON[] = {
        enButtonA,    // Jump
        enButtonRB2,  // Shoot
        enButtonRB1,  // Grapple
        enButtonStart, // Pause
        enButtonSelect, // Restart（キーボードではスペース）
        enButtonRB3,    // ShoulderSwap
        enButtonUp,     // MenuUp
        enButtonDown,   // MenuDown
        enButtonB,      // Cancel
        enButtonLeft,   // MenuLeft
        enButtonRight   // MenuRight
    };

    static_assert(ARRAYSIZE(ACTION_TO_BUTTON) == static_cast<size_t>(EnInputAction::Num),
        "ACTION_TO_BUTTON の要素数が EnInputAction と合っていません");
}

void InputManager::Update()
{
    if (!m_enable)
    {
        for (int i = 0; i < ACTION_NUM; i++)
        {
            m_prevPress[i] = false;
            m_press[i] = false;
            m_holdTime[i] = 0.0f;
        }
        return;
    }

    for (int i = 0; i < ACTION_NUM; i++)
    {
        m_prevPress[i] = m_press[i];
        m_press[i] = g_pad[0]->IsPress(ACTION_TO_BUTTON[i]);

        if (m_press[i])
        {
            m_holdTime[i] += g_gameTime->GetFrameDeltaTime();
        }
        else
        {
            m_holdTime[i] = 0.0f;
        }
    }
}

bool InputManager::IsTrigger(const EnInputAction a) const
{
    return m_press[ToIndex(a)] && !m_prevPress[ToIndex(a)];
}

bool InputManager::IsTriggerAny() const
{
    for (int i = 0; i < ACTION_NUM; i++)
    {
        if (IsTrigger(static_cast<EnInputAction>(i)))
        {
            return true;
        }
    }
    return false;
}

bool InputManager::IsPress(const EnInputAction a) const
{
    return m_press[ToIndex(a)];
}

bool InputManager::IsRelease(const EnInputAction a) const
{
    return !m_press[ToIndex(a)] && m_prevPress[ToIndex(a)];
}

float InputManager::GetHoldTime(const EnInputAction a) const
{
    return m_holdTime[ToIndex(a)];
}

Vector2 InputManager::GetMove() const
{
    if (!m_enable)     //止めているなら
    {
        return Vector2::Zero;
    }
    return ApplyDeadZone(Vector2(g_pad[0]->GetLStickXF(), g_pad[0]->GetLStickYF()));
}

Vector2 InputManager::GetCamera() const
{
    if (!m_enable)    //止めているなら
    {
        return Vector2::Zero;
    }
    return ApplyDeadZone(Vector2(g_pad[0]->GetRStickXF(), g_pad[0]->GetRStickYF()));
}

void InputManager::SetEnable(const bool enable)
{
    m_enable = enable;
}

InputManager& InputManager::GetInstance()
{
    static InputManager instance;
    return instance;
}

Vector2 InputManager::ApplyDeadZone(const Vector2& stick)
{
    // 長さを比べるだけなので、2 乗どうしで比べる。キーボード（WASD・矢印）は斜めでも長さ約 0.7 なので消えない
    const float deadZone = nsSettings::GetDeadZone();
    // Vector2 には LengthSq がないので、2 乗の和を自分で出す
    const float lengthSq = stick.x * stick.x + stick.y * stick.y;
    if (lengthSq < deadZone * deadZone)
    {
        return Vector2::Zero;
    }
    // デッドゾーンの外はそのまま返す（エンジンの 24% と同じ形。端から 0 に伸ばし直すと、今の操作の手触りが変わるため）
    return stick;
}

int InputManager::ToIndex(const EnInputAction a)
{
    const int i = static_cast<int>(a);
    K2_ASSERT(i >= 0 && i < ACTION_NUM, "EnInputAction の範囲外です");
    return i;
}
