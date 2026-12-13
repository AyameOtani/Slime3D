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


public:
    GameUI_SlimeCount();
    ~GameUI_SlimeCount();

    void Init();
    void Update() override;
    void Draw()override;
};

