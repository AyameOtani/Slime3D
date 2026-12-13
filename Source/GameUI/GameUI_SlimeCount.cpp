#include "GameUI_SlimeCount.h"
#include "../Master.h"
#include "../Camera.h"
#include <algorithm>
#include <cmath>

using namespace Helper;
using namespace Helper::DxLib_Math;

namespace
{
    constexpr float BACK_RECT_RX = 12.0f;
    constexpr float BACK_RECT_RY = 12.0f;
    constexpr float BACK_RECT_CENTER_ANCHOR_X = 0.03f;
    constexpr float BACK_RECT_CENTER_Y = 32.0f;
    constexpr float BACK_RECT_WIDTH = 400.0f;
    constexpr float BACK_RECT_HEIGHT = 120.0f;
    constexpr float BACK_RECT_POSNUM = 32.0f;
    constexpr float BACK_RECT_OUTLINE = 6.0f;
}

//*---------------------------------------------------------------------------------------
//*Åy?ÅzÉRÉìÉXÉgÉâÉNÉ^
//*----------------------------------------------------------------------------------------
GameUI_SlimeCount::GameUI_SlimeCount()
    : Object2D(VEC_AllZero())
{
}

//*---------------------------------------------------------------------------------------
//*Åy?ÅzÉfÉXÉgÉâÉNÉ^
//*----------------------------------------------------------------------------------------
GameUI_SlimeCount::~GameUI_SlimeCount()
{

}


//*---------------------------------------------------------------------------------------
//*Åy?Åzèâä˙âª
//*
//* [à¯êî] Ç»Çµ
//* [ï‘íl] Ç»Çµ
//*----------------------------------------------------------------------------------------
void GameUI_SlimeCount::Init()
{

}


//*---------------------------------------------------------------------------------------
//*Åy?ÅzçXêV
//*
//* [à¯êî] Ç»Çµ
//* [ï‘íl] Ç»Çµ
//*----------------------------------------------------------------------------------------
void GameUI_SlimeCount::Update()
{
}

//*---------------------------------------------------------------------------------------
//*Åy?Åzï`âÊ
//*
//* [à¯êî] Ç»Çµ
//* [ï‘íl] Ç»Çµ
//*----------------------------------------------------------------------------------------
void GameUI_SlimeCount::Draw()
{
    const float x = Utility::SCREEN_WIDTH * BACK_RECT_CENTER_ANCHOR_X - BACK_RECT_WIDTH * BACK_RECT_CENTER_ANCHOR_X;
    const float y = BACK_RECT_CENTER_Y;

    // îwåiÇÃä€äpéläpå`
    {
        // îwåiÇÃâèéÊÇË
        DrawRoundRectAA(
            x - BACK_RECT_OUTLINE, y - BACK_RECT_OUTLINE,
            x + BACK_RECT_WIDTH + BACK_RECT_OUTLINE, y + BACK_RECT_HEIGHT + BACK_RECT_OUTLINE,
            BACK_RECT_RX, BACK_RECT_RY, BACK_RECT_POSNUM,
            GetColor(255, 255, 255),
            TRUE
        );

        // îºìßñæï`âÊÇ…ê›íË
        SetDrawBlendMode(DX_BLENDMODE_ALPHA, 64);

        // îwåi
        DrawRoundRectAA(
            x, y,
            x + BACK_RECT_WIDTH, y + BACK_RECT_HEIGHT,
            BACK_RECT_RX, BACK_RECT_RY, BACK_RECT_POSNUM,
            GetColor(32, 64, 32),
            TRUE
        );

        // í èÌï`âÊÇ…ñﬂÇ∑
        SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
    }
}
