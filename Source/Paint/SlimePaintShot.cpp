#include "SlimePaintShot.h"
#include "../Stage.h"
#include "../PlayerObject.h"
#include "../Master.h"
#include <algorithm>

namespace
{
    constexpr float SHOT_RADIUS = 0.3f;
    constexpr float GRAVITY = 24.0f;
    constexpr float FLIGHT_TIME_TO_TARGET = 1.15f;
    constexpr float MAX_LIFETIME = 5.0f;
    constexpr float HIT_SOUND_RADIUS = 30.0f;
}

//*---------------------------------------------------------------------------------------
//*【?】口元から狙った位置を通る放物線の初速を決める
//*
//* [引数] slimeCenter : 発射元の中心、target : 発射時の狙い位置
//* slimeRadius : 発射元の現在の半径、color : 塗装色
//* [返値] なし
//*----------------------------------------------------------------------------------------
SlimePaintShot::SlimePaintShot(VECTOR slimeCenter, VECTOR target, float slimeRadius, Game::PAINT_COLOR color)
    : m_Position(slimeCenter), m_Velocity{}, m_PaintRadius(slimeRadius * Game::Slime::Shooter::PAINT_RADIUS_SCALE),
      m_TimeRemaining(MAX_LIFETIME), m_Color(color)
{
    VECTOR forward = VSub(target, slimeCenter);
    forward.y = 0.0f;
    const float distance = VSize(forward);
    const float mouthOffset = (std::min)(slimeRadius * 0.75f, distance * 0.5f);
    if (distance > 0.0f)
    {
        m_Position = VAdd(m_Position, VScale(forward, mouthOffset / distance));
    }
    m_Velocity = VScale(VSub(target, m_Position), 1.0f / FLIGHT_TIME_TO_TARGET);
    m_Velocity.y += 0.5f * GRAVITY * FLIGHT_TIME_TO_TARGET;
    const float horizontalSpeed = (distance - mouthOffset) / FLIGHT_TIME_TO_TARGET;
    if (horizontalSpeed > 0.0f)
    {
        m_TimeRemaining = (std::min)(MAX_LIFETIME, (Game::Slime::Shooter::RANGE - mouthOffset) / horizontalSpeed);
    }
}

//*---------------------------------------------------------------------------------------
//*【?】弾の飛行区間を調べ、最初に触れた対象に応じて塗装または命中を通知する
//*
//* [引数] dt : ゲーム時間（秒）、stage : 地形、playerFrom, playerTo : 前後のプレイヤーカプセルの中心
//* [返値] Flying : 飛行中、Finished : 地形への着弾または射程終了、HitPlayer : プレイヤーに命中
//*----------------------------------------------------------------------------------------
SlimePaintShot::Result SlimePaintShot::Update(float dt, Stage& stage, VECTOR playerFrom, VECTOR playerTo)
{
    if (dt <= 0.0f)
    {
        return Result::Flying;
    }
    const float step = (std::min)(dt, m_TimeRemaining);
    VECTOR travel = VScale(m_Velocity, step);
    travel.y -= 0.5f * GRAVITY * step * step;
    const VECTOR next = VAdd(m_Position, travel);
    Game::SurfaceHit hit{};
    float fraction = 1.0f;
    const bool hitStage = stage.SweepSphere(m_Position, next, SHOT_RADIUS, hit, fraction);

    // 地形に届くまでの区間だけを、動いているプレイヤーから見た相対座標で判定する。
    const VECTOR relativeTravel = VSub(travel, VScale(VSub(playerTo, playerFrom), step / dt));
    const VECTOR segmentEnd = VAdd(m_Position, VScale(relativeTravel, fraction));
    const VECTOR halfAxis = VGet(0, PlayerObject::BODY_HEIGHT * 0.5f, 0);
    if (fraction > 0.0f && HitCheck_Capsule_Capsule(m_Position, segmentEnd, SHOT_RADIUS,
        VSub(playerFrom, halfAxis), VAdd(playerFrom, halfAxis), PlayerObject::BODY_RADIUS))
    {
        return Result::HitPlayer;
    }
    if (hitStage)
    {
        //
        // 着弾サウンド再生
        //
        Master::mpGameManager->GetSoundManager()->PlaySE3D(
            SoundManager::SE_SLIME_SHOT_HIT, hit.point, HIT_SOUND_RADIUS
        );

        if (hit.normal.y >= Stage::PAINTABLE_FLOOR_NORMAL_Y)
        {
            stage.ApplyPaint(hit, m_PaintRadius, m_Color);
        }
        return Result::Finished;
    }
    m_Position = next;
    m_Velocity.y -= GRAVITY * step;
    m_TimeRemaining -= step;
    return m_TimeRemaining > 0.0f ? Result::Flying : Result::Finished;
}

//*---------------------------------------------------------------------------------------
//*【?】ペイント弾を仮の球で描画する
//*
//* [引数] なし
//* [返値] なし
//*----------------------------------------------------------------------------------------
void SlimePaintShot::Draw() const
{
    unsigned int color = DxLib::GetColor(255, 210, 255); // 虹色個体の仮表示
    switch (m_Color)
    {
    case Game::PAINT_COLOR::RED:   color = DxLib::GetColor(255, 55, 55); break;
    case Game::PAINT_COLOR::BLUE:  color = DxLib::GetColor(50, 110, 255); break;
    case Game::PAINT_COLOR::GREEN: color = DxLib::GetColor(55, 220, 75); break;
    default: break;
    }
    DrawSphere3D(m_Position, SHOT_RADIUS, 8, color, DxLib::GetColor(255, 255, 255), TRUE);
}
