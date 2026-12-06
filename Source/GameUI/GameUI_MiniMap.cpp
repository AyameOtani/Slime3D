#include "GameUI_MiniMap.h"
#include "../Master.h"
#include "../Camera.h"
#include <algorithm>
#include <cmath>

using namespace Helper;
using namespace Helper::DxLib_Math;

namespace
{
    const int MINIMAP_X = 1720;
    const int MINIMAP_Y = 800;
    const float MINIMAP_SCALE = 2.0f;
	const int MINIMAP_RADIUS = 130;
    constexpr float MIN_PAINT_HALF_PIXELS = 2.0f; // 塗り跡の最小半幅（ピクセル）
    const int ENEMY_SIZE = 4;
    const int PLAYER_SIZE = 4;
    const int ITEM_SIZE = 5;
    const int OUTLINE = 1.5;    //縁取り
}

//*---------------------------------------------------------------------------------------
//*【?】出現中のスライムとアイテムの表示座標を参照する
//*
//* [引数]
//* slimePositions : スライムの座標
//* itemPositions : アイテムの座標
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
GameUI_MiniMap::GameUI_MiniMap(const std::vector<VECTOR>& slimePositions, const std::vector<VECTOR>& itemPositions)
    : Object2D(VEC_AllZero())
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

//*---------------------------------------------------------------------------------------
//*【?】円形ミニマップに塗り跡、目盛り、アイコンを重ねて描画する
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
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

    if (!m_PaintVertices.empty())
    {
        DrawPolygon2D(m_PaintVertices.data(), static_cast<int>(m_PaintVertices.size() / 3), DX_NONE_GRAPH, TRUE);
    }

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


//*---------------------------------------------------------------------------------------
//*【?】各行で円内に収まる区画を切り出し、連続部分ごとに描画用の四角形を作る
//*
//* [引数]
//* runs : 行Z、Xの順に並んだ塗装区間
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void GameUI_MiniMap::PreparePaintAreas(const std::vector<Game::PaintMapRun>& runs)
{
    m_PaintVertices.clear();
    const COLOR_U8 color = GetColorU8(166, 74, 178, 255);
    const float half = (std::max)(Game::PAINT_MAP_TILE_SIZE * 0.5f, MIN_PAINT_HALF_PIXELS / MINIMAP_SCALE);
    const float worldRadius = MINIMAP_RADIUS / MINIMAP_SCALE;
    const auto makeVertex = [&](float x, float z) -> VERTEX2D
    {
        const float mapX = ConvertToMiniMapX(x, z, m_CenterPos.x, m_CenterPos.z);
        const float mapY = ConvertToMiniMapY(x, z, m_CenterPos.x, m_CenterPos.z);
        return { VGet(mapX, mapY, 0.0f), 1.0f, color, 0.0f, 0.0f };
    };
    const float tileSize = Game::PAINT_MAP_TILE_SIZE;
    const float minRow = (m_CenterPos.z - worldRadius) / tileSize - 0.5f;
    auto it = std::lower_bound(runs.begin(), runs.end(), minRow,
        [](const Game::PaintMapRun& run, float z) { return run.z < z; });
    for (; it != runs.end(); ++it)
    {
        const float z = (it->z + 0.5f) * tileSize;
        if (z > m_CenterPos.z + worldRadius)
        {
            break;
        }
        const float farZ = std::abs(z - m_CenterPos.z) + half;
        if (farZ >= worldRadius)
        {
            continue;
        }

        // 四隅が円に入る区画の中心だけを残す。横長の帯も縁で正しく途切れる。
        const float reachX = std::sqrt(worldRadius * worldRadius - farZ * farZ) - half;
        const int firstX = (std::max)(it->firstX, static_cast<int>(std::ceil((m_CenterPos.x - reachX) / tileSize - 0.5f)));
        const int lastX = (std::min)(it->lastX, static_cast<int>(std::floor((m_CenterPos.x + reachX) / tileSize - 0.5f)));
        if (firstX > lastX)
        {
            continue;
        }
        const float left = (firstX + 0.5f) * tileSize - half;
        const float right = (lastX + 0.5f) * tileSize + half;
        const VERTEX2D a = makeVertex(left, z - half);
        const VERTEX2D b = makeVertex(left, z + half);
        const VERTEX2D c = makeVertex(right, z + half);
        const VERTEX2D d = makeVertex(right, z - half);
        m_PaintVertices.insert(m_PaintVertices.end(), { a, b, c, a, c, d });
    }
}

//*---------------------------------------------------------------------------------------
//*【?】このフレームの全座標変換で使う回転成分を更新する
//*
//* [引数]
//* angle : カメラの水平角（ラジアン）
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void GameUI_MiniMap::SetHorizontalAngle(float angle)
{
    m_MapCos = std::cos(angle);
    m_MapSin = std::sin(angle);
}

//*---------------------------------------------------------------------------------------
//*【?】ワールド座標をミニマップ上のX座標に変換する
//*
//* [引数]
//* worldX, worldZ : 対象のワールド座標
//* playerX, playerZ : プレイヤーのワールド座標
//*
//* [返値]
//* 画面上のX座標
//*----------------------------------------------------------------------------------------
float GameUI_MiniMap::ConvertToMiniMapX(float worldX, float worldZ, float playerX, float playerZ)
{
    float relativeX = worldX - playerX;
    float relativeZ = worldZ - playerZ;

    float rot = relativeX * m_MapCos - relativeZ * m_MapSin;

    return MINIMAP_X + rot * MINIMAP_SCALE;
}

//*---------------------------------------------------------------------------------------
//*【?】ワールド座標をミニマップ上のY座標に変換する
//*
//* [引数]
//* worldX, worldZ : 対象のワールド座標
//* playerX, playerZ : プレイヤーのワールド座標
//*
//* [返値]
//* 画面上のY座標
//*----------------------------------------------------------------------------------------
float GameUI_MiniMap::ConvertToMiniMapY(float worldX, float worldZ, float playerX, float playerZ)
{
    float relativeX = worldX - playerX;
    float relativeZ = worldZ - playerZ;

    float rot = relativeX * m_MapSin + relativeZ * m_MapCos;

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
