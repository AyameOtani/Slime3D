#pragma once
#include "../Object2D.h"


// ***************************************************************************************
// ---------------------------------------------------------------------------------------
/* --- @:GameUI_GraffitiRate Class --- */
//
// 【?】落書き率を表示する
// 
// ***************************************************************************************
class GameUI_GraffitiRate : public Object2D
{
private:
    int m_IconHandle = -1;  // 画像の管理・解放はResourceManagerが行う
    double m_IconScale = 1.0;
    double m_GraffitiRate = 0.0; // 落書き率（0.0～1.0）
    //bool m_IsDenger = false;    // 危険判定フラグ
    //int m_GaugeWidth = 0.0f;    // 落書き率ゲージの横幅
    //int m_Percent = 0;          // 落書き率

public:
    GameUI_GraffitiRate();
    ~GameUI_GraffitiRate();

    void Init();
    void Update() override;
    void Draw()override;
};

