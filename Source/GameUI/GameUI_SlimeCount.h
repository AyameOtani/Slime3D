#pragma once
#include "../Object2D.h"

// ***************************************************************************************
// ---------------------------------------------------------------------------------------
/* --- @:GameUI_SlimeCount Class --- */
//
// 【?】スライムの捕獲数、残りスライム数を表示する
// 
// ***************************************************************************************
class GameUI_SlimeCount : public Object2D
{
private:
    int m_IconHandle = -1;  // 画像の管理・解放はResourceManagerが行う
    double m_IconScale = 1.0;

public:
    GameUI_SlimeCount();
    ~GameUI_SlimeCount();

    void Init();
    void Update() override;
    void Draw()override;
};

