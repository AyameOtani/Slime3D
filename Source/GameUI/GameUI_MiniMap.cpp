#include "GameUI_MiniMap.h"
#include "../Master.h"
#include "../Camera.h"

using namespace Helper;
using namespace Helper::DxLib_Math;

namespace
{
    const int MINIMAP_X = 1720;
    const int MINIMAP_Y = 800;
    const float MINIMAP_SCALE = 2.0f;
	const int MINIMAP_RADIUS = 130;
    const int ENEMY_SIZE = 4;
    const int PLAYER_SIZE = 4;
    const int ITEM_SIZE = 5;
    const int OUTLINE = 1.5;    //縁取り
}

GameUI_MiniMap::GameUI_MiniMap(const std::vector<VECTOR>& slimePositions, const std::vector<VECTOR>& itemPositions)
    : Object2D(VEC_AllZero())
    , m_HorizontalAngle(0.0f)
    , m_CenterPos(VEC_AllZero())
    , m_SlimePositions(slimePositions)
    , m_ItemPositions(itemPositions)
{

}

GameUI_MiniMap::~GameUI_MiniMap()
{

}

void GameUI_MiniMap::Init()
{

}

void GameUI_MiniMap::Update()
{
}

void GameUI_MiniMap::Draw()
{
    SetDrawBlendMode(DX_BLENDMODE_ALPHA, 96);
    int centerMapX = MINIMAP_X;
    int centerMapY = MINIMAP_Y;

    DrawCircle(MINIMAP_X, MINIMAP_Y, MINIMAP_RADIUS + 15,   GetColor(0, 0, 0), TRUE);
    DrawCircle(MINIMAP_X, MINIMAP_Y, MINIMAP_RADIUS + 10,   GetColor(70, 122, 122), TRUE);
    DrawCircle(MINIMAP_X, MINIMAP_Y, MINIMAP_RADIUS + 4,    GetColor(0, 0, 0), TRUE);
    DrawCircle(MINIMAP_X, MINIMAP_Y, MINIMAP_RADIUS + 2,    GetColor(200, 200, 200), TRUE);
    DrawCircle(MINIMAP_X, MINIMAP_Y, MINIMAP_RADIUS,        GetColor(128, 255, 255), TRUE);
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

    // マップの中の線
    DrawCircle(MINIMAP_X, MINIMAP_Y, MINIMAP_RADIUS * 0.5f,               GetColor(0, 206, 209), FALSE);
    DrawLine(MINIMAP_X, MINIMAP_Y, MINIMAP_X + MINIMAP_RADIUS, MINIMAP_Y, GetColor(0, 206, 209), FALSE); // 右
    DrawLine(MINIMAP_X, MINIMAP_Y, MINIMAP_X - MINIMAP_RADIUS, MINIMAP_Y, GetColor(0, 206, 209), FALSE); // 左
    DrawLine(MINIMAP_X, MINIMAP_Y, MINIMAP_X, MINIMAP_Y - MINIMAP_RADIUS, GetColor(0, 206, 209), FALSE); // 上
    DrawLine(MINIMAP_X, MINIMAP_Y, MINIMAP_X, MINIMAP_Y + MINIMAP_RADIUS, GetColor(0, 206, 209), FALSE); // 下

    /* ソナーのスケーリング */
    static int frame = 0;
    frame++;
    float t = frame / 120.0f;
    float scale = t * t * (3 - 2 * t);
    if (scale >= 1.0f)
    {
        frame = 0;
    }

    // ソナーみたいなやつ
    DrawCircle(MINIMAP_X, MINIMAP_Y, MINIMAP_RADIUS * scale, GetColor(255, 255, 255), FALSE);

    //プレイヤー
    DrawCircle(centerMapX, centerMapY, PLAYER_SIZE + OUTLINE, GetColor(0, 0, 0), TRUE);
    DrawCircle(centerMapX, centerMapY, PLAYER_SIZE, GetColor(255, 255, 255), TRUE);

    //敵
    for (int i = 0; i < m_SlimePositions.size(); i++)
    {
        int enemyMapX = ConvertToMiniMapX(m_SlimePositions[i].x, m_SlimePositions[i].z, m_CenterPos.x, m_CenterPos.z);
        int enemyMapY = ConvertToMiniMapY(m_SlimePositions[i].x, m_SlimePositions[i].z, m_CenterPos.x, m_CenterPos.z);
        ClampToMinimap(enemyMapX, enemyMapY, MINIMAP_X, MINIMAP_Y, MINIMAP_RADIUS);

        // ミニマップ内に収まるようにする
        if (abs(enemyMapX - MINIMAP_X) < MINIMAP_RADIUS + 5 && abs(enemyMapY - MINIMAP_Y) < MINIMAP_RADIUS + 5)
        {
            DrawCircle(enemyMapX, enemyMapY, ENEMY_SIZE + OUTLINE, GetColor(32, 32, 32), TRUE);
            DrawCircle(enemyMapX, enemyMapY, ENEMY_SIZE, GetColor(32, 255, 255), TRUE);
        }
        //else
        //{
        //    // ミニマップ内に収まるようにする
        //    if (abs(enemyMapX - MINIMAP_X) > 100)
        //    {
        //        DrawCircle(MINIMAP_X + 100, enemyMapY, ENEMY_SIZE + OUTLINE, GetColor(0, 0, 0), TRUE);
        //        DrawCircle(MINIMAP_X + 100, enemyMapY, ENEMY_SIZE, GetColor(255, 0, 0), TRUE);
        //    }
        //}
    }


    //アイテム
    for (int i = 0; i < m_ItemPositions.size(); i++)
    {
        int itemMapX = ConvertToMiniMapX(m_ItemPositions[i].x, m_ItemPositions[i].z, m_CenterPos.x, m_CenterPos.z);
        int itemMapY = ConvertToMiniMapY(m_ItemPositions[i].x, m_ItemPositions[i].z, m_CenterPos.x, m_CenterPos.z);
        ClampToMinimap(itemMapX, itemMapY, MINIMAP_X, MINIMAP_Y, MINIMAP_RADIUS);

        // ミニマップ内に収まるようにする
        if (abs(itemMapX - MINIMAP_X) < MINIMAP_RADIUS + 5 && abs(itemMapY - MINIMAP_Y) < MINIMAP_RADIUS + 5)
        {
            DrawCircle(itemMapX, itemMapY, ITEM_SIZE + OUTLINE + 1, GetColor(255, 128, 255), TRUE); // ピンクっぽい縁
            DrawCircle(itemMapX, itemMapY, ITEM_SIZE, GetColor(255, 255, 0), TRUE);
        }
    }

}


//ミニマップ座標に変換(X)
float GameUI_MiniMap::ConvertToMiniMapX(float worldX, float worldZ, float playerX, float playerZ)
{
    float relativeX = worldX - playerX;
    float relativeZ = worldZ - playerZ;

    float rad = m_HorizontalAngle;

    //if (relativeX > 15000.0)
    //{
    //    relativeX = 15000.0;
    //}
    //if (relativeZ > 15000.0)
    //{
    //    relativeZ = 15000.0;
    //} 
    //if (relativeX < -15000.0)
    //{
    //    relativeX = -15000.0;
    //}
    //if (relativeZ < -15000.0)
    //{
    //    relativeZ = -15000.0;
    //}

    float rot = relativeX * cos(rad) - relativeZ * sin(rad);

    return MINIMAP_X + rot * MINIMAP_SCALE;
}

//ミニマップ座標に変換(Y)
float GameUI_MiniMap::ConvertToMiniMapY(float worldX, float worldZ, float playerX, float playerZ)
{
    float relativeX = worldX - playerX;
    float relativeZ = worldZ - playerZ;

    float rad = m_HorizontalAngle;

    //if (relativeX > 15000.0)
    //{
    //    relativeX = 15000.0;
    //}
    //if (relativeZ > 15000.0)
    //{
    //    relativeZ = 15000.0;
    //}
    //if (relativeX < -15000.0)
    //{
    //    relativeX = -15000.0;
    //}
    //if (relativeZ < -15000.0)
    //{
    //    relativeZ = -15000.0;
    //}

    float rot = relativeX * sin(rad) + relativeZ * cos(rad);

    return MINIMAP_Y - rot * MINIMAP_SCALE;
}



// 位置をミニマップ内の端に制限するユーティリティ
void GameUI_MiniMap::ClampToMinimap(int& x, int& y, int centerX, int centerY, float radius)
{
    int dx = x - centerX;
    int dy = y - centerY;
    float dist = sqrtf(dx * dx + dy * dy);
    if (dist > radius)
    {
        float scale = radius / dist;
        dx = static_cast<int>(dx * scale);
        dy = static_cast<int>(dy * scale);
        x = centerX + dx;
        y = centerY + dy;
    }
}
