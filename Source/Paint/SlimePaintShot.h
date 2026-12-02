#pragma once
#include "../GameDefinitions.h"

class Stage;

// 発射時の速度・サイズ・色を持つ。発射した個体の分裂やプール返却後も飛行できる。
class SlimePaintShot
{
public:
    enum class Result { Flying, Finished, HitPlayer };

    SlimePaintShot(VECTOR slimeCenter, VECTOR target, float slimeRadius, Game::PAINT_COLOR color);
    Result Update(float dt, Stage& stage, VECTOR playerFrom, VECTOR playerTo);
    void Draw() const;
    Game::PAINT_COLOR GetColor() const { return m_Color; }

private:
    VECTOR m_Position;
    VECTOR m_Velocity;
    float m_PaintRadius;
    float m_TimeRemaining;
    Game::PAINT_COLOR m_Color;
};
