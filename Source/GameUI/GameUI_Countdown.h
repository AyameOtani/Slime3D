#pragma once
#include "../Object2D.h"

// ***************************************************************************************
// ---------------------------------------------------------------------------------------
/* --- @:GameUI_Countdown Class --- */
//
// 【?】ゲーム中の残り時間を画面上部中央にカウントダウン表示するUI
//      残り時間を円形ゲージで表示し、文字はゲージの上に重ねて描画する
//
// ***************************************************************************************
class GameUI_Countdown : public Object2D
{
public:
    static constexpr float DEFAULT_MAX_TIME_SECONDS = 180.0f; // 最大時間（3分 = 180秒）

    explicit GameUI_Countdown(float maxTimeSeconds = DEFAULT_MAX_TIME_SECONDS);
    ~GameUI_Countdown();

    void Init();
    void Update() override;
    void Draw() override;

    void Reset();
    void Reset(float maxTimeSeconds);
    void SetPaused(bool paused) { m_Paused = paused; }

    bool IsFinished() const { return m_RemainingTime <= 0.0f; }
    float GetRemainingTime() const { return m_RemainingTime; }

private:
    float m_MaxTimeSeconds;
    float m_RemainingTime;
    bool m_Paused;
};