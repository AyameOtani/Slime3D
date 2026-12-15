#include "GameUI_GraffitiRate.h"
#include "../Master.h"
#include "../Stage.h"
#include <algorithm>
#include <cmath>

using namespace Helper::DxLib_Math;


namespace
{
    // 背景の角丸四角形
    constexpr float BACK_RECT_RX = 12.0f;
    constexpr float BACK_RECT_RY = 12.0f;
    constexpr float BACK_RECT_CENTER_ANCHOR_X = 0.95f;
    constexpr int BACK_RECT_CENTER_Y = 32;
    constexpr int BACK_RECT_WIDTH = 500;
    constexpr int BACK_RECT_HEIGHT = 130;
    constexpr int BACK_RECT_POSNUM = 32;
    constexpr float BACK_RECT_OUTLINE = 6.0f;
    constexpr int BACK_ALPHA = 160;
    constexpr int DIVIDER_ALPHA = 80;   // 区切り線のアルファ

    // 落書き率ゲージ
    constexpr float GAUGE_RX = 12.0f;
    constexpr float GAUGE_RY = 12.0f;
    constexpr int GAUGE_POSNUM = 32;
    constexpr int GAUGE_WIDTH = 400;
    constexpr int GAUGE_HEIGHT = 30;
    constexpr int GAUGE_OFFSET_X = (BACK_RECT_WIDTH - GAUGE_WIDTH) / 2; // 背景の左上からの相対位置
    constexpr int GAUGE_OFFSET_Y = 6 + (BACK_RECT_HEIGHT - GAUGE_HEIGHT) / 2;   // 少し下にずらす
    constexpr float GAUGE_OUTLINE = 3.0f;

    // 危険ライン
    constexpr double DANGER_RATE = 0.8; // 危険判定とするゲージの割合
    constexpr int DANGER_DIVIDER_OVERHANG = 8; // 上下にはみ出す長さ
    constexpr int DANGER_DIVIDER_THICKNESS = 6; // 線の太さ

    // 枠の左上からの配置
    // 上段にアイコンと捕獲数、下段に残り数を表示する
    constexpr int PADDING_X = 18;
    constexpr int DIVIDER_Y = 76;
    constexpr int ICON_WIDTH = 80;
    constexpr int ICON_HEIGHT = 68;
    constexpr int ICON_GAP = 14;
    constexpr int LABEL_SIZE = 24;
    constexpr int PERCENT_SIZE = 40;
    constexpr int REMAINING_SIZE = 30;
    constexpr int UNIT_SIZE = 22;
    constexpr int LABEL_Y = 6;
    constexpr int CAPTURED_Y = 31;
    constexpr int UNIT_GAP = 6;
    constexpr int UNIT_BASELINE_ADJUST = 4; // サイズが異なる数字と「匹」の下端をそろえる

    constexpr double PAINTABLE_AREA_SCALE = 0.5; // 塗ることが可能な面積の補正倍率
}


//*---------------------------------------------------------------------------------------
//*【?】コンストラクタ
//*----------------------------------------------------------------------------------------
GameUI_GraffitiRate::GameUI_GraffitiRate()
    : Object2D(VEC_AllZero())
{
}

//*---------------------------------------------------------------------------------------
//*【?】デストラクタ
//*----------------------------------------------------------------------------------------
GameUI_GraffitiRate::~GameUI_GraffitiRate()
{

}

//*---------------------------------------------------------------------------------------
//*【?】初期化
//*
//* [引数] なし
//* [返値] なし
//*----------------------------------------------------------------------------------------
void GameUI_GraffitiRate::Init()
{
    m_IconHandle = Master::mpGameManager->GetResourceManager()->LoadGraphics("Resource/UI/SlimeIcon1.png");
    int width = 0;
    int height = 0;
    if (m_IconHandle < 0 || GetGraphSize(m_IconHandle, &width, &height) < 0 || width <= 0 || height <= 0)
    {
        m_IconHandle = -1;
        LogFileAdd("落書き率UIのアイコンを読み込めませんでした。");
        return;
    }

    m_IconScale = (std::min)(DOUBLE_CAST(ICON_WIDTH) / width, DOUBLE_CAST(ICON_HEIGHT) / height);
}

//*---------------------------------------------------------------------------------------
//*【?】更新
//*
//* [引数] なし
//* [返値] なし
//*----------------------------------------------------------------------------------------
void GameUI_GraffitiRate::Update()
{
    // ステージの取得
    const Stage* stage = Stage::Active();
    if (!stage)
    {
        m_GraffitiRate = 0.0;
        return;
    }

    // 塗られた範囲の情報
    const auto coverage = stage->GetPaintCoverage();


    // 100%に行くことが無いので、一旦ここで補正する
    const double paintableArea = coverage.paintableArea * PAINTABLE_AREA_SCALE;

    // 落書き率を計算
    m_GraffitiRate = paintableArea > 0.0
        ? std::clamp(coverage.dirtyArea / paintableArea, 0.0, 1.0)
        : 0.0;
}

//*---------------------------------------------------------------------------------------
//*【?】描画
//*
//* [引数] なし
//* [返値] なし
//*----------------------------------------------------------------------------------------
void GameUI_GraffitiRate::Draw()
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
    // 背景角丸矩形
    //
    SetDrawBlendMode(DX_BLENDMODE_ALPHA, BACK_ALPHA);
    DrawRoundRectAA(FLOAT_CAST(x), FLOAT_CAST(y), FLOAT_CAST(x + BACK_RECT_WIDTH), FLOAT_CAST(y + BACK_RECT_HEIGHT),
        BACK_RECT_RX, BACK_RECT_RY, BACK_RECT_POSNUM, GetColor(32, 50, 59), TRUE);
    SetDrawBlendMode(DX_BLENDMODE_ALPHA, DIVIDER_ALPHA);

    //
    // 縁取り
    //
    const float halfOutline = BACK_RECT_OUTLINE * 0.5f;
    DrawRoundRectAA(x - halfOutline, y - halfOutline,
        x + BACK_RECT_WIDTH + halfOutline, y + BACK_RECT_HEIGHT + halfOutline,
        BACK_RECT_RX + halfOutline, BACK_RECT_RY + halfOutline, BACK_RECT_POSNUM,
        white, FALSE, BACK_RECT_OUTLINE);
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);


    // パーセント表示用
    int percent = static_cast<int>(m_GraffitiRate * 100.0);

    // 危険判定
    const bool isDanger = m_GraffitiRate >= DANGER_RATE;

    // ゲージの色
    const unsigned int gaugeColor = isDanger ? GetColor(255, 32, 32) : GetColor(143, 133, 218);
    // ゲージの表示位置
    const int gaugeX = x + GAUGE_OFFSET_X;
    const int gaugeY = y + GAUGE_OFFSET_Y;

    // 落書き率に応じたゲージの横幅
    const int gaugeWidth = INT_CAST(GAUGE_WIDTH * m_GraffitiRate);
    // 
    // 落書き率ゲージ
    //
    DrawRoundRectAA(
        gaugeX, gaugeY,
        gaugeX + gaugeWidth,    // 落書き率に応じた横幅
        gaugeY + GAUGE_HEIGHT,
        GAUGE_RX, GAUGE_RY,
        GAUGE_POSNUM,
        gaugeColor, TRUE, 1.0f
    );

    // 
    // 落書き率ゲージの縁取り
    //
    const float halfGuageOutline = GAUGE_OUTLINE * 0.5f;
    DrawRoundRectAA(
        gaugeX - halfGuageOutline, 
        gaugeY - halfGuageOutline,
        gaugeX + GAUGE_WIDTH + halfGuageOutline,
        gaugeY + GAUGE_HEIGHT + halfGuageOutline,
        GAUGE_RX + halfGuageOutline,
        GAUGE_RY + halfGuageOutline,
        GAUGE_POSNUM,
        white, FALSE, GAUGE_OUTLINE
    );

    //
    // 危険ライン区切り線線
    //
    const int dangerDividerX = gaugeX + INT_CAST(GAUGE_WIDTH * DANGER_RATE);
    const int dangerDividerTopY = gaugeY - DANGER_DIVIDER_OVERHANG;
    const int dangerDividerBottomY = gaugeY + GAUGE_HEIGHT + DANGER_DIVIDER_OVERHANG;
    DrawLine(
        dangerDividerX, dangerDividerTopY, 
        dangerDividerX, dangerDividerBottomY, 
        GetColor(255, 103, 103),
        DANGER_DIVIDER_THICKNESS);


    const auto* slimes = Master::mpGameManager->GetSlimeManager();
    FontManager* font = Master::mpGameManager->GetFontManager();
    //
    // 上段は捕獲数を大きく表示し、桁数に合わせて 匹 を添える
    //
    // 文字の中心Y座標
    const int textCenterY = (y + gaugeY) / 2;

    // 落書き率の表示位置
    const int labelX = gaugeX;
    const int labelY = textCenterY - LABEL_SIZE / 2;

    // パーセンテージの表示位置
    const int percentWidth = font->GetDotStringWidth(PERCENT_SIZE, "%d%%", percent);
    const int percentX = gaugeX + GAUGE_WIDTH - percentWidth;
    const int percentY = textCenterY - PERCENT_SIZE / 2;

    // 文字の描画
    font->DrawDotString(labelX, labelY, LABEL_SIZE, white, "落書き率");
    font->DrawDotString(percentX, percentY, PERCENT_SIZE,
        GetColor(255, 220, 100), "%d%%", percent);

    SetDrawBlendMode(previousBlendMode, previousBlendParam);
}