#pragma once

enum class EnInputAction : int {
    Jump,               ///< A
    Shoot,              ///< RT
    Grapple,            ///< RB
    Pause,              ///< Start
    Restart,            ///< Back（ビュー）。最初からやり直す（試遊会で次の人に渡すとき用）
    ShoulderSwap,       ///< 右スティック押し込み（キーボードは 9）
    MenuUp,             ///< 十字キーの上（キーボードはテンキーの 8）。メニューで選ぶ
    MenuDown,           ///< 十字キーの下（キーボードはテンキーの 2）。メニューで選ぶ
    Cancel,             ///< B（キーボードは K）。メニューを閉じる
    MenuLeft,           ///< 十字キーの左（キーボードはテンキーの 4）。設定画面で値を変える
    MenuRight,          ///< 十字キーの右（キーボードはテンキーの 6）。設定画面で値を変える
    Num                 ///< 個数（配列の大きさに使う）
};

class InputManager
{
public:
    /** 複製できないようにする（入力は 1 つだけ） */
    InputManager(const InputManager&) = delete;
    InputManager& operator = (const InputManager&) = delete;
    void Update();

public:
    /**押した瞬間*/
    bool IsTrigger(const EnInputAction a) const;
    /** どれか 1 つでも押した瞬間（タイトルの「PRESS ANY BUTTON」用。押したままの入力では反応しない） */
    bool IsTriggerAny() const;
    /**押している間*/
    bool IsPress(const EnInputAction a) const;
    /**離した瞬間*/
    bool IsRelease(const EnInputAction a) const;
    /**押し続けている秒数*/
    float GetHoldTime(const EnInputAction a) const;
    /**左スティック（設定画面のデッドゾーンより小さい倒し方は 0）*/
    Vector2 GetMove() const;
    /**右スティック（同上）*/
    Vector2 GetCamera() const;
    /**入力を止める・戻す*/
    void SetEnable(const bool enable);
    /** 唯一の実体を返す（受け取るときは InputManager& で受ける） */
    static InputManager& GetInstance();

private:
    InputManager() = default;
 
private:
    static constexpr int ACTION_NUM = static_cast<int>(EnInputAction::Num);

    bool m_prevPress[ACTION_NUM] = {};
    bool m_press[ACTION_NUM] = {};
    float m_holdTime[ACTION_NUM] = {};
    bool m_enable = true;

    /** 操作を配列の添え字に変える */
    static int ToIndex(const EnInputAction a);
    /**
     * 倒した量（長さ）が設定のデッドゾーンより小さければ 0 にする
     * エンジンも 24% より内側を 0 にしているので、ここでは「それより広げる」分だけ効く
     */
    static Vector2 ApplyDeadZone(const Vector2& stick);
};

