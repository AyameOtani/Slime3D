#include "GameUI_SlimeCount.h"
#include "../Master.h"
#include <algorithm>
#include <cmath>

using namespace Helper::DxLib_Math;

namespace
{
    // ”wŒi‚ÌŠpŠÛŽlŠpŒ`
    constexpr float BACK_RECT_RX = 12.0f;
    constexpr float BACK_RECT_RY = 12.0f;
    constexpr float BACK_RECT_CENTER_ANCHOR_X = 0.03f;
    constexpr int BACK_RECT_CENTER_Y = 32;
    constexpr int BACK_RECT_WIDTH = 400;
    constexpr int BACK_RECT_HEIGHT = 120;
    constexpr int BACK_RECT_POSNUM = 32;
    constexpr float BACK_RECT_OUTLINE = 6.0f;
    constexpr int BACK_ALPHA = 160;
    constexpr int DIVIDER_ALPHA = 80;   // ‹æØ‚èü‚ÌƒAƒ‹ƒtƒ@

    // ˜g‚Ì¶ã‚©‚ç‚Ì”z’u
    // ã’i‚ÉƒAƒCƒRƒ“‚Æ•ßŠl”A‰º’i‚ÉŽc‚è”‚ð•\Ž¦‚·‚é
    constexpr int PADDING_X = 18;
    constexpr int DIVIDER_Y = 76;
    constexpr int ICON_WIDTH = 80;
    constexpr int ICON_HEIGHT = 68;
    constexpr int ICON_GAP = 14;
    constexpr int LABEL_SIZE = 24;
    constexpr int CAPTURED_SIZE = 40;
    constexpr int REMAINING_SIZE = 30;
    constexpr int UNIT_SIZE = 22;
    constexpr int LABEL_Y = 6;
    constexpr int CAPTURED_Y = 31;
    constexpr int UNIT_GAP = 6;
    constexpr int UNIT_BASELINE_ADJUST = 4; // ƒTƒCƒY‚ªˆÙ‚È‚é”Žš‚Æu•Cv‚Ì‰º’[‚ð‚»‚ë‚¦‚é
}

//*---------------------------------------------------------------------------------------
//*y?zƒRƒ“ƒXƒgƒ‰ƒNƒ^
//*----------------------------------------------------------------------------------------
GameUI_SlimeCount::GameUI_SlimeCount()
    : Object2D(VEC_AllZero())
{
}

//*---------------------------------------------------------------------------------------
//*y?zƒfƒXƒgƒ‰ƒNƒ^
//*----------------------------------------------------------------------------------------
GameUI_SlimeCount::~GameUI_SlimeCount()
{

}


//*---------------------------------------------------------------------------------------
//*y?zƒAƒCƒRƒ“‚ð“Ç‚Ýž‚ÝAc‰¡”ä‚ð•Û‚Á‚Äã’i‚ÉŽû‚Ü‚é”{—¦‚ð‹‚ß‚é
//*
//* [ˆø”] ‚È‚µ
//* [•Ô’l] ‚È‚µ
//*----------------------------------------------------------------------------------------
void GameUI_SlimeCount::Init()
{
    m_IconHandle = Master::mpGameManager->GetResourceManager()->LoadGraphics("Resource/UI/SlimeIcon1.png");
    int width = 0;
    int height = 0;
    if (m_IconHandle < 0 || GetGraphSize(m_IconHandle, &width, &height) < 0 || width <= 0 || height <= 0)
    {
        m_IconHandle = -1;
        LogFileAdd("ƒXƒ‰ƒCƒ€”UI‚ÌƒAƒCƒRƒ“‚ð“Ç‚Ýž‚ß‚Ü‚¹‚ñ‚Å‚µ‚½B");
        return;
    }

    m_IconScale = (std::min)(DOUBLE_CAST(ICON_WIDTH) / width, DOUBLE_CAST(ICON_HEIGHT) / height);
}


//*---------------------------------------------------------------------------------------
//*y?zXV
//*
//* [ˆø”] ‚È‚µ
//* [•Ô’l] ‚È‚µ
//*----------------------------------------------------------------------------------------
void GameUI_SlimeCount::Update()
{
}

//*---------------------------------------------------------------------------------------
//*y?z•ßŠl‚Æ•ª—ô‚Ìˆ—‚ªÏ‚ñ‚¾Žž“_‚Ì•ßŠl”‚ÆŽc‚è”‚ð¶ã‚É•`‰æ‚·‚é
//*
//* [ˆø”] ‚È‚µ
//* [•Ô’l] ‚È‚µ
//*----------------------------------------------------------------------------------------
void GameUI_SlimeCount::Draw()
{
    const int x = INT_CAST(std::round((Utility::SCREEN_WIDTH - BACK_RECT_WIDTH) * BACK_RECT_CENTER_ANCHOR_X));
    const int y = BACK_RECT_CENTER_Y;
    const int left = x + PADDING_X;
    const int right = x + BACK_RECT_WIDTH - PADDING_X;
    const unsigned int white = GetColor(255, 255, 255);

    int previousBlendMode = DX_BLENDMODE_NOBLEND;
    int previousBlendParam = 0;
    GetDrawBlendMode(&previousBlendMode, &previousBlendParam);

    //
    // ”wŒiŠpŠÛ‹éŒ`
    //
    SetDrawBlendMode(DX_BLENDMODE_ALPHA, BACK_ALPHA);
    DrawRoundRectAA(FLOAT_CAST(x), FLOAT_CAST(y), FLOAT_CAST(x + BACK_RECT_WIDTH), FLOAT_CAST(y + BACK_RECT_HEIGHT),
        BACK_RECT_RX, BACK_RECT_RY, BACK_RECT_POSNUM, GetColor(32, 50, 59), TRUE);
    SetDrawBlendMode(DX_BLENDMODE_ALPHA, DIVIDER_ALPHA);
    
    //
    // ‹æØ‚èüü
    //
    DrawLine(left, y + DIVIDER_Y, right, y + DIVIDER_Y, white);
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

    //
    // ‰Žæ‚è
    //
    const float halfOutline = BACK_RECT_OUTLINE * 0.5f;
    DrawRoundRectAA(x - halfOutline, y - halfOutline,
        x + BACK_RECT_WIDTH + halfOutline, y + BACK_RECT_HEIGHT + halfOutline,
        BACK_RECT_RX + halfOutline, BACK_RECT_RY + halfOutline, BACK_RECT_POSNUM,
        white, FALSE, BACK_RECT_OUTLINE);

    //
    // ƒXƒ‰ƒCƒ€‚ÌƒAƒCƒRƒ“
    //
    if (m_IconHandle >= 0)
    {
        const int previousMode = GetDrawMode();
        SetDrawMode(DX_DRAWMODE_BILINEAR);
        DrawRotaGraph(left + ICON_WIDTH / 2, y + DIVIDER_Y / 2, m_IconScale, 0.0, m_IconHandle, TRUE);
        SetDrawMode(previousMode);
    }

    const auto* slimes = Master::mpGameManager->GetSlimeManager();
    FontManager* font = Master::mpGameManager->GetFontManager();
    // ƒXƒ‰ƒCƒ€‚Ì•ßŠl”‚ÆŽc‚èƒXƒ‰ƒCƒ€”‚ðŽæ“¾
    const int captured = slimes->GetCapturedCount();
    const int remaining = slimes->GetRemainingCaptureCount();

    //
    // ã’i‚Í•ßŠl”‚ð‘å‚«‚­•\Ž¦‚µAŒ…”‚É‡‚í‚¹‚Ä •C ‚ð“Y‚¦‚é
    //
    const int textX = left + ICON_WIDTH + ICON_GAP;
    const int unitX = textX + font->GetDotStringWidth(CAPTURED_SIZE, "%d", captured) + UNIT_GAP;
    font->DrawDotString(textX, y + LABEL_Y, LABEL_SIZE, white, "•ßŠl‚µ‚½ƒXƒ‰ƒCƒ€");
    font->DrawDotString(textX, y + CAPTURED_Y, CAPTURED_SIZE, GetColor(182, 248, 108), "%d", captured);
    const int unitY = y + CAPTURED_Y + CAPTURED_SIZE - UNIT_SIZE - UNIT_BASELINE_ADJUST;
    font->DrawDotString(unitX, unitY, UNIT_SIZE, white, "•C");

    //
    // ‰º’i‚ÌŽc‚è”‚ÍŒ…”‚ª•Ï‚í‚Á‚Ä‚à‰E’[‚ð‘µ‚¦‚é
    //
    const int centerY = y + (DIVIDER_Y + BACK_RECT_HEIGHT) / 2;
    const int remainingWidth = font->GetDotStringWidth(REMAINING_SIZE, "%d •C", remaining);
    font->DrawDotString(left, centerY - LABEL_SIZE / 2, LABEL_SIZE, white, "Žc‚èƒXƒ‰ƒCƒ€");
    font->DrawDotString(right - remainingWidth, centerY - REMAINING_SIZE / 2, REMAINING_SIZE, white, "%d •C", remaining);
    SetDrawBlendMode(previousBlendMode, previousBlendParam);
}
