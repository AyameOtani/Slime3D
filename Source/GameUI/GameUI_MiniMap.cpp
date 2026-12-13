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
    const int MINIMAP_Y = 900;
    const float MINIMAP_SCALE = 2.0f;
    constexpr int MINIMAP_RADIUS = 130;
    constexpr float MIN_PAINT_HALF_PIXELS = 2.0f; // 塗り跡の最小半幅（ピクセル）

    constexpr int BACK_ALPHA = 156;
    constexpr int GRID_ALPHA = 76;
    constexpr int SONAR_ALPHA = 132;
    constexpr int CIRCLE_POINTS = 96;
    constexpr float FRAME_WIDTH = 5.0f;

    constexpr int ENEMY_SIZE = 3;
    constexpr int PLAYER_SIZE = 6;
    constexpr int ITEM_SIZE = 7;    // アイテムはちょっと大きめに
    constexpr int OUTLINE = 2;
    constexpr int ITEM_OUTER_SIZE = ITEM_SIZE + 3; // ひし形の斜辺でも約2pxの縁を確保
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
    int previousBlendMode = DX_BLENDMODE_NOBLEND;
    int previousBlendParam = 0;
    GetDrawBlendMode(&previousBlendMode, &previousBlendParam);

    const unsigned int background = GetColor(52, 70, 79);   // 背景
    const unsigned int white = GetColor(255, 255, 255);     // 
    const unsigned int sonar = GetColor(200, 210, 255);     // ソナー
    const unsigned int outline = GetColor(12, 25, 38);      // 縁撮り
    const unsigned int slimeColor = GetColor(255, 32, 50);// スライムアイコン
    const unsigned int itemColor = GetColor(255, 220, 60);  // アイテムアイコン

    //
    // 背景の円
    //
    SetDrawBlendMode(DX_BLENDMODE_ALPHA, BACK_ALPHA);
    DrawCircleAA(MINIMAP_X, MINIMAP_Y, MINIMAP_RADIUS, CIRCLE_POINTS, background, TRUE);

    if (!m_PaintVertices.empty())
    {
        SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
        DrawPolygon2D(m_PaintVertices.data(), static_cast<int>(m_PaintVertices.size() / 3), DX_NONE_GRAPH, TRUE);
    }

    SetDrawBlendMode(DX_BLENDMODE_ALPHA, GRID_ALPHA);
    DrawCircleAA(MINIMAP_X, MINIMAP_Y, MINIMAP_RADIUS * 0.5f, CIRCLE_POINTS, white, FALSE);
    DrawLine(MINIMAP_X - MINIMAP_RADIUS, MINIMAP_Y, MINIMAP_X + MINIMAP_RADIUS, MINIMAP_Y, white);
    DrawLine(MINIMAP_X, MINIMAP_Y - MINIMAP_RADIUS, MINIMAP_X, MINIMAP_Y + MINIMAP_RADIUS, white);

    static int frame = 0;
    frame++;
    const float t = frame / 120.0f;
    const float scale = t * t * (3 - 2 * t);
    if (scale >= 1.0f)
    {
        frame = 0;
    }

    //
    // ソナー的な
    // 
    SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(SONAR_ALPHA * (1.0f - scale)));
    DrawCircleAA(MINIMAP_X, MINIMAP_Y, MINIMAP_RADIUS * scale, CIRCLE_POINTS, sonar, FALSE);
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
    DrawCircleAA(MINIMAP_X, MINIMAP_Y, MINIMAP_RADIUS + FRAME_WIDTH * 0.5f, CIRCLE_POINTS, white, FALSE, FRAME_WIDTH);

    //
    // スライム
    //
    for (const VECTOR& pos : m_SlimePositions)
    {
        int x = static_cast<int>(ConvertToMiniMapX(pos.x, pos.z, m_CenterPos.x, m_CenterPos.z));
        int y = static_cast<int>(ConvertToMiniMapY(pos.x, pos.z, m_CenterPos.x, m_CenterPos.z));
        ClampToMinimap(x, y, MINIMAP_X, MINIMAP_Y, MINIMAP_RADIUS);

        DrawCircle(x, y, ENEMY_SIZE + OUTLINE, outline, TRUE);
        DrawCircle(x, y, ENEMY_SIZE, slimeColor, TRUE);
    }

    //
    // アイテムはひし形にし、ちょっと特別感ある感じに
    //
    for (const VECTOR& pos : m_ItemPositions)
    {
        int x = static_cast<int>(ConvertToMiniMapX(pos.x, pos.z, m_CenterPos.x, m_CenterPos.z));
        int y = static_cast<int>(ConvertToMiniMapY(pos.x, pos.z, m_CenterPos.x, m_CenterPos.z));
        ClampToMinimap(x, y, MINIMAP_X, MINIMAP_Y, MINIMAP_RADIUS);

        DrawQuadrangle(
            x, y - ITEM_OUTER_SIZE, x + ITEM_OUTER_SIZE, y,
            x, y + ITEM_OUTER_SIZE, x - ITEM_OUTER_SIZE, y, 
            outline, TRUE
        );
        DrawQuadrangle(
            x, y - ITEM_SIZE, x + ITEM_SIZE, y,
            x, y + ITEM_SIZE, x - ITEM_SIZE, y, 
            itemColor, TRUE
        );
    }

    //
    // スライムと重なっても自分の位置が見えるように最後に描く
    //
    DrawCircle(MINIMAP_X, MINIMAP_Y, PLAYER_SIZE + OUTLINE, outline, TRUE);
    DrawCircle(MINIMAP_X, MINIMAP_Y, PLAYER_SIZE, white, TRUE);
    SetDrawBlendMode(previousBlendMode, previousBlendParam);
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
    const COLOR_U8 paintColor = GetColorU8(143, 133, 218, 255);
    const float half = (std::max)(Game::PAINT_MAP_TILE_SIZE * 0.5f, MIN_PAINT_HALF_PIXELS / MINIMAP_SCALE);
    const float worldRadius = MINIMAP_RADIUS / MINIMAP_SCALE;
    const auto makeVertex = [&](float x, float z) -> VERTEX2D
    {
        const float mapX = ConvertToMiniMapX(x, z, m_CenterPos.x, m_CenterPos.z);
        const float mapY = ConvertToMiniMapY(x, z, m_CenterPos.x, m_CenterPos.z);
        return { VGet(mapX, mapY, 0.0f), 1.0f, paintColor, 0.0f, 0.0f };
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
