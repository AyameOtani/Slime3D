#include "GameUI_Countdown.h"
#include "../Master.h"
#include <algorithm>
#include <cmath>

using namespace Helper::DxLib_Math;

namespace
{
    // 表示位置
    constexpr float GAUGE_CENTER_X_RATIO = 0.5f;   // 中心X：画面幅に対する割合（0.0～1.0, 0.5で中央）
    constexpr float GAUGE_CENTER_Y = 70.0f;        // 中心Y：画面上端からのピクセル数

    // 文字
    constexpr int FONT_SIZE = 32;                  // 表示文字サイズ
    constexpr int SHADOW_OFFSET = 3;               // 視認性確保用の影オフセット
    constexpr int SECONDS_PER_MINUTE = 60;         // 1分あたりの秒数
    constexpr const char* TIME_FORMAT = "%d:%02d"; // 「分:秒」の表示形式

    // ゲージ形状
    constexpr float GAUGE_RADIUS = 56.0f;          // ゲージ外枠の半径
    constexpr float GAUGE_INNER_GAP = 4.0f;        // 外枠とゲージ本体の隙間
    constexpr float GAUGE_LINE_WIDTH = 4.0f;       // 外枠・背景の線の太さ
    constexpr int   GAUGE_CIRCLE_POINTS = 96;      // 円の分割数
    constexpr float GAUGE_START_DEG = -90.0f;      // 開始角度（12時の位置）
    constexpr float GAUGE_STEP_DEG = 2.0f;         // 扇形1枚あたりの角度（細かさ）
    constexpr float FULL_CIRCLE_DEG = 360.0f;      // 円1周の角度
    constexpr float HALF_CIRCLE_DEG = 180.0f;      // 半周の角度（ラジアン変換用）

    // 残り秒数による色の切り替え
    constexpr int WARNING_SECONDS = 30;            // 黄色になる残り秒数
    constexpr int DANGER_SECONDS = 10;             // 赤色になる残り秒数

    // 色（R, G, B）
    struct Rgb
    {
        int r;
        int g;
        int b;
    };

    constexpr Rgb COLOR_TEXT = { 255, 255, 255 }; // 文字
    constexpr Rgb COLOR_SHADOW = { 0,   0,   0 }; // 文字の影
    constexpr Rgb COLOR_GAUGE_BACK = { 40,  40,  40 }; // 残っていない部分
    constexpr Rgb COLOR_GAUGE_LINE = { 80,  80,  80 }; // 外枠
    constexpr Rgb COLOR_NORMAL = { 100, 210, 255 }; // 通常（水色）
    constexpr Rgb COLOR_WARNING = { 255, 220,  60 }; // 警告（黄）
    constexpr Rgb COLOR_DANGER = { 250,  90,  90 }; // 危険（赤）

    unsigned int ToColor(const Rgb& c)
    {
        return GetColor(c.r, c.g, c.b);
    }

    // 度からラジアンへ変換する
    float DegToRad(float deg)
    {
        return deg * (float)DX_PI / HALF_CIRCLE_DEG;
    }

    // 表示用の残り秒数（切り上げ）
    int ToDisplaySeconds(float remainingTime)
    {
        return (remainingTime > 0.0f) ? static_cast<int>(std::ceil(remainingTime)) : 0;
    }

    // 残り秒数に応じたゲージ色
    unsigned int GetGaugeColor(int displaySeconds)
    {
        if (displaySeconds <= DANGER_SECONDS)
        {
            return ToColor(COLOR_DANGER);
        }
        if (displaySeconds <= WARNING_SECONDS)
        {
            return ToColor(COLOR_WARNING);
        }
        return ToColor(COLOR_NORMAL);
    }

    // 残りの割合(0～1)の分だけ、12時の位置から時計回りに扇形を塗る
    void DrawFanGauge(float cx, float cy, float r, float ratio, unsigned int color)
    {
        const float sweepDeg = FULL_CIRCLE_DEG * ratio;
        if (sweepDeg <= 0.0f)
        {
            return;
        }

        const int slices = (std::max)(1, static_cast<int>(std::ceil(sweepDeg / GAUGE_STEP_DEG)));
        const float stepDeg = sweepDeg / slices;

        for (int i = 0; i < slices; ++i)
        {
            const float a0 = DegToRad(GAUGE_START_DEG + stepDeg * i);
            const float a1 = DegToRad(GAUGE_START_DEG + stepDeg * (i + 1));
            const float x0 = cx + r * cosf(a0), y0 = cy + r * sinf(a0);
            const float x1 = cx + r * cosf(a1), y1 = cy + r * sinf(a1);
            DrawTriangleAA(cx, cy, x0, y0, x1, y1, color, TRUE);
        }
    }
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
//*【?】円形ゲージを描き、その中心に残り時間を「分:秒（例 2:33, 0:13）」形式で描画する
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

    // 端数を切り上げることで、開始直後に 3:00 から 2:59 へ即落ちせず 0.0秒到達時のみ 0:00 になる
    const int totalSeconds = ToDisplaySeconds(m_RemainingTime);
    const int minutes = totalSeconds / SECONDS_PER_MINUTE;
    const int seconds = totalSeconds % SECONDS_PER_MINUTE;

    const float ratio = (m_MaxTimeSeconds > 0.0f)
        ? std::clamp(m_RemainingTime / m_MaxTimeSeconds, 0.0f, 1.0f)
        : 0.0f;

    // 中心座標（画面幅の割合とピクセル指定から算出）
    const float centerX = Utility::SCREEN_WIDTH * GAUGE_CENTER_X_RATIO;
    const float centerY = GAUGE_CENTER_Y;

    // ---- 円形ゲージ ----
    // 背景（残っていない部分の色）
    DrawCircleAA(centerX, centerY, GAUGE_RADIUS, GAUGE_CIRCLE_POINTS,
        ToColor(COLOR_GAUGE_BACK), TRUE, GAUGE_LINE_WIDTH);

    // 残り時間の扇形
    DrawFanGauge(centerX, centerY, GAUGE_RADIUS - GAUGE_INNER_GAP, ratio,
        GetGaugeColor(totalSeconds));

    // 外枠
    DrawCircleAA(centerX, centerY, GAUGE_RADIUS, GAUGE_CIRCLE_POINTS,
        ToColor(COLOR_GAUGE_LINE), FALSE, GAUGE_LINE_WIDTH);

    // ---- 文字（ゲージの中心に重ねて描画）----
    FontManager* fontManager = Master::mpGameManager->GetFontManager();
    if (!fontManager)
    {
        return;
    }

    const int textWidth = fontManager->GetDotStringWidth(FONT_SIZE, TIME_FORMAT, minutes, seconds);
    const int drawX = static_cast<int>(centerX) - textWidth / 2;
    const int drawY = static_cast<int>(centerY) - FONT_SIZE / 2;

    fontManager->DrawDotString(
        drawX + SHADOW_OFFSET,
        drawY + SHADOW_OFFSET,
        FONT_SIZE,
        ToColor(COLOR_SHADOW),
        TIME_FORMAT,
        minutes,
        seconds
    );

    fontManager->DrawDotString(
        drawX,
        drawY,
        FONT_SIZE,
        ToColor(COLOR_TEXT),
        TIME_FORMAT,
        minutes,
        seconds
    );
}