#include "GameUI_Countdown.h"
#include "../Master.h"
#include <algorithm>
#include <cmath>

using namespace Helper::DxLib_Math;

namespace
{
    constexpr int FONT_SIZE = 64;     // 表示文字サイズ
    constexpr int TOP_MARGIN_Y = 24;  // 画面上端からの余白
    constexpr int SHADOW_OFFSET = 3;  // 視認性確保用の影オフセット
}

//*---------------------------------------------------------------------------------------
//*【?】カウントダウンUIを初期化する
//*
//* [引数]
//* maxTimeSeconds : カウントダウンの最大時間（秒）
//*----------------------------------------------------------------------------------------
GameUI_Countdown::GameUI_Countdown(float maxTimeSeconds)
    : Object2D(VEC_AllZero())
    , m_MaxTimeSeconds((std::max)(0.0f, maxTimeSeconds))
    , m_RemainingTime((std::max)(0.0f, maxTimeSeconds))
    , m_Paused(false)
{
}

GameUI_Countdown::~GameUI_Countdown()
{
}

void GameUI_Countdown::Init()
{
    Reset();
}

void GameUI_Countdown::Reset()
{
    m_RemainingTime = m_MaxTimeSeconds;
    m_Paused = false;
}

void GameUI_Countdown::Reset(float maxTimeSeconds)
{
    m_MaxTimeSeconds = (std::max)(0.0f, maxTimeSeconds);
    Reset();
}

//*---------------------------------------------------------------------------------------
//*【?】TimeManagerのデルタタイムを用いて残り時間を減算する
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void GameUI_Countdown::Update()
{
    if (m_Paused || m_RemainingTime <= 0.0f)
    {
        return;
    }

    if (!Master::mpGameManager || !Master::mpGameManager->GetTimeManager())
    {
        return;
    }

    const float deltaTime = Master::mpGameManager->GetTimeManager()->get_DeltaTime();
    if (deltaTime > 0.0f)
    {
        m_RemainingTime = (std::max)(0.0f, m_RemainingTime - deltaTime);
    }
}

//*---------------------------------------------------------------------------------------
//*【?】残り時間を「分:秒（例 2:33, 0:13）」形式で画面上部中央に描画する
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void GameUI_Countdown::Draw()
{
    if (!Master::mpGameManager)
    {
        return;
    }

    FontManager* fontManager = Master::mpGameManager->GetFontManager();
    if (!fontManager)
    {
        return;
    }

    // 端数を切り上げることで、開始直後に 3:00 から 2:59 へ即落ちせず 0.0秒到達時のみ 0:00 になる
    const int totalSeconds = (m_RemainingTime > 0.0f) ? static_cast<int>(std::ceil(m_RemainingTime)) : 0;
    const int minutes = totalSeconds / 60;
    const int seconds = totalSeconds % 60;

    const int textWidth = fontManager->GetDotStringWidth(FONT_SIZE, "%d:%02d", minutes, seconds);
    const int drawX = (Utility::SCREEN_WIDTH - textWidth) / 2;
    const int drawY = TOP_MARGIN_Y;

    fontManager->DrawDotString(
        drawX + SHADOW_OFFSET,
        drawY + SHADOW_OFFSET,
        FONT_SIZE,
        GetColor(0, 0, 0),
        "%d:%02d",
        minutes,
        seconds
    );

    fontManager->DrawDotString(
        drawX,
        drawY,
        FONT_SIZE,
        GetColor(255, 255, 255),
        "%d:%02d",
        minutes,
        seconds
    );
}
