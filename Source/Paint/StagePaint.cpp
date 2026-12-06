#include "StagePaint.h"
#include "../Stage.h"
#include "../VacuumTool.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

using namespace Game;

namespace
{
    constexpr float PAINT_SURFACE_OFFSET = 0.016f;
    constexpr int MAX_SUCTION_CELLS_PER_UPDATE = 1024;
    constexpr double PAINT_AREA_PER_FRAGMENT = 0.04;
    constexpr int MAX_PAINT_FRAGMENTS = 256;
    constexpr float PEEL_SECONDS = 0.12f;
    constexpr float PEEL_HEIGHT = 0.22f;
    constexpr float PEEL_TILT = 0.8f;
    constexpr float FRAGMENT_ARRIVAL_RADIUS = 0.06f;
    constexpr float MIN_FRAGMENT_SCALE = 0.55f;
    constexpr float FRAGMENT_DRAW_SCALE = 3.8f; // スケール倍率

    //*---------------------------------------------------------------------------------------
    //*【?】描画用の3頂点からセルの中心を求める
    //*
    //* [引数]
    //* vertices : セルを描画する3頂点
    //*
    //* [返値]
    //* セルの中心座標
    //*----------------------------------------------------------------------------------------
    VECTOR CellCenter(const VERTEX3D* vertices)
    {
        return VScale(VAdd(VAdd(vertices[0].pos, vertices[1].pos), vertices[2].pos), 1.0f / 3.0f);
    }

    struct CellTriangle
    {
        VECTOR a, b, c;
    };

    struct Brush
    {
        VECTOR center;
        float radius;
    };

    VECTOR Midpoint(VECTOR a, VECTOR b)
    {
        return VScale(VAdd(a, b), 0.5f);
    }

    template<class Visitor>
    void VisitCells(const CellTriangle& t, int divisions, int firstCell,
        float longestEdge, const Brush* brush, const Visitor& visit)
    {
        if (brush)
        {
            // この三角形全体は、a を中心、最長辺を半径とする球の中にある
            const float reach = brush->radius + longestEdge;
            if (VSquareSize(VSub(brush->center, t.a)) > reach * reach)
                return;
        }

        if (divisions == 1)
        {
            if (brush)
            {
                const VECTOR center = VScale(VAdd(VAdd(t.a, t.b), t.c), 1.0f / 3.0f);
                if (VSquareSize(VSub(center, brush->center)) >
                    brush->radius * brush->radius)
                    return;
            }

            visit(firstCell, t);
            return;
        }

        const VECTOR ab = Midpoint(t.a, t.b);
        const VECTOR bc = Midpoint(t.b, t.c);
        const VECTOR ca = Midpoint(t.c, t.a);

        const int half = divisions / 2;
        const int childCells = half * half;
        const float childEdge = longestEdge * 0.5f;

        VisitCells({ t.a, ab, ca }, half, firstCell, childEdge, brush, visit);
        VisitCells({ ab, t.b, bc }, half, firstCell + childCells, childEdge, brush, visit);
        VisitCells({ ca, bc, t.c }, half, firstCell + 2 * childCells, childEdge, brush, visit);
        VisitCells({ ab, bc, ca }, half, firstCell + 3 * childCells, childEdge, brush, visit);
    }


    COLOR_U8 CellColor(VECTOR p, std::uint8_t bits)
    {
        if ((bits & 8) == 0)
        {
            // ワールド座標から、なだらかな明暗のムラを作ri、質感を表現
            const float variation =
                std::sin(p.x * 4.0f + p.z * 2.0f) *
                std::sin(p.z * 5.0f - p.x * 2.0f);
            const float brightness = 1.0f + 0.1f * variation;

            const auto shade = [brightness](int channel) {
                const float value = channel * brightness;
                return static_cast<int>((std::min)(255.0f, value) + 0.5f);
                };

            return GetColorU8(
                shade((bits & 1) ? 245 : 25),
                shade((bits & 4) ? 225 : 25),
                shade((bits & 2) ? 245 : 25),
                255);
        }

        static const int colors[7][3] = {
            {245,35,45}, {255,125,15}, {250,230,20}, {30,205,65},
            {10,200,235}, {35,75,240}, {155,35,225}
        };
        const float phase = (p.x + 0.45f * p.z + 0.3f * p.y) * (2.0f * DX_PI_F / 2.4f);
        const float t = (0.5f - 0.5f * std::cos(phase)) * 6.0f;
        const int i = (std::min)(5, static_cast<int>(t));
        const float f = t - i;

        auto channel = [&](int k) {
            return static_cast<int>(colors[i][k] + (colors[i + 1][k] - colors[i][k]) * f);
            };
        return GetColorU8(channel(0), channel(1), channel(2), 255);
    }
}

//*---------------------------------------------------------------------------------------
//*【?】ペイントの適用
//*
//* [引数]
//* hit    : 衝突情報
//* radius : 範囲
//* color  : 何色で塗るか
//*
//* [返値] なし
//*----------------------------------------------------------------------------------------
void StagePaint::
RegisterTriangle(int triangleId, const VECTOR& a, const VECTOR& b, const VECTOR& c)
{
    if (triangleId < 0 || m_Faces.count(triangleId) != 0)
        return;

    const VECTOR ab = VSub(b, a);
    const VECTOR ac = VSub(c, a);
    const VECTOR cross = VCross(ab, ac);
    const float twiceArea = VSize(cross);

    if (!(twiceArea > 0.0f) || !std::isfinite(twiceArea))
        return;

    Face face{};
    face.a = a;
    face.b = b;
    face.c = c;
    face.normal = VScale(cross, 1.0f / twiceArea);

    // 現在の対象は床と斜面。モデルの頂点順にかかわらず上側へ描画する。
    if (face.normal.y < 0.0f)
        face.normal = VScale(face.normal, -1.0f);

    face.longestEdge = (std::max)({ VSize(ab), VSize(ac), VSize(VSub(c, b)) });

    constexpr float targetCellEdge = 0.1f;  // セルの一辺の長さ（大きいほど粗くなる）
    constexpr int maxDivisions = 32;        // 元の三角形の辺を何分割するか
    while (face.divisions < maxDivisions &&
        face.longestEdge > targetCellEdge * face.divisions)
    {
        face.divisions *= 2;
    }

    const double area = static_cast<double>(twiceArea) * 0.5;
    face.cellArea = area / (face.divisions * face.divisions);

    m_Faces.emplace(triangleId, std::move(face));
    m_Coverage.paintableArea += area;
}


void StagePaint::
ApplyToTriangle(int triangleId, const VECTOR& center, float radius, Game::PAINT_COLOR color)
{
    std::uint8_t ink;
    switch (color)
    {
    case Game::PAINT_COLOR::RED:     ink = 1; break;
    case Game::PAINT_COLOR::BLUE:    ink = 2; break;
    case Game::PAINT_COLOR::GREEN:   ink = 4; break;
    case Game::PAINT_COLOR::RAINBOW: ink = 8; break;
    default: return;
    }

    EditTriangle(triangleId, center, radius, ink);
}

double StagePaint::
CleanTriangle(int triangleId, const VECTOR& center, float radius)
{
    return EditTriangle(triangleId, center, radius, 0);
}

//*---------------------------------------------------------------------------------------
//*【?】飛んでいる落書きを更新し、吸引中は手前から一定の面積を剥がす
//*
//* [引数]
//* stage : 地形の遮蔽を調べるステージ
//* suction : ノズルの姿勢と吸引性能
//* deltaTime : 経過時間（秒）
//* triangleIds : 吸引範囲と重なる床・斜面の三角形ID
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void StagePaint::UpdateSuction(const Stage& stage, const SuctionInput& suction,
    float deltaTime, const std::vector<int>& triangleIds)
{
    // 吸引を止めても、すでに剥がれた破片はノズルまで飛ばす。
    for (std::size_t index = 0; index < m_Fragments.size();)
    {
        if (AdvanceFragment(m_Fragments[index], suction, deltaTime))
        {
            m_Fragments[index] = m_Fragments.back();
            m_Fragments.pop_back();
        }
        else
        {
            ++index;
        }
    }

    if (!suction.active || triangleIds.empty())
    {
        m_PaintAreaOverrun = 0.0;
        m_PaintAreaUntilNextFragment = 0.0;
        return;
    }

    // 面積で制限すると、細かく分割された床も同じ速さで掃除できる。
    double remainingArea = static_cast<double>(suction.settings.paintAreaPerSecond) * deltaTime
        - m_PaintAreaOverrun;
    if (remainingArea <= 0.0)
    {
        m_PaintAreaOverrun = -remainingArea;
        return;
    }

    for (int triangleId : triangleIds)
    {
        auto it = m_Faces.find(triangleId);
        if (it == m_Faces.end() || it->second.cellForSlot.empty())
        {
            continue;
        }

        Face& face = it->second;
        const VECTOR surfaceOffset = VScale(face.normal, PAINT_SURFACE_OFFSET);
        for (std::size_t slot = 0; slot < face.cellForSlot.size(); ++slot)
        {
            const VECTOR center = VSub(CellCenter(face.vertices.data() + slot * 3), surfaceOffset);
            if (VacuumTool::IsInRange(suction, center, 0.0f, suction.settings.paintExtraDepth))
            {
                m_SuctionCandidates.push_back({
                    &face, face.cellForSlot[slot], VSquareSize(VSub(center, suction.nozzle))
                });
            }
        }
    }

    // 近い順に必要な候補だけを取り出し、床や壁に遮られるセルを避ける。
    const auto fartherFirst = [](const SuctionCandidate& a, const SuctionCandidate& b)
    {
        return a.distanceSq > b.distanceSq;
    };
    std::make_heap(m_SuctionCandidates.begin(), m_SuctionCandidates.end(), fartherFirst);
    int removedCells = 0;
    while (remainingArea > 0.0 && removedCells < MAX_SUCTION_CELLS_PER_UPDATE &&
        !m_SuctionCandidates.empty())
    {
        std::pop_heap(m_SuctionCandidates.begin(), m_SuctionCandidates.end(), fartherFirst);
        const SuctionCandidate candidate = m_SuctionCandidates.back();
        m_SuctionCandidates.pop_back();

        Face& face = *candidate.face;
        const int slot = face.slotForCell[candidate.cellIndex];
        const VERTEX3D* vertices = face.vertices.data() + slot * 3;
        const VECTOR center = CellCenter(vertices);
        if (stage.BlocksSegment(suction.nozzle, center))
        {
            continue;
        }

        // 剥がした面積に応じて色付きの破片を出し、描画数が上限でも掃除を続ける。
        if (m_PaintAreaUntilNextFragment <= 0.0)
        {
            m_PaintAreaUntilNextFragment = PAINT_AREA_PER_FRAGMENT;
            if (m_Fragments.size() < MAX_PAINT_FRAGMENTS)
            {
                PaintFragment fragment{};
                std::copy_n(vertices, 3, fragment.vertices);
                fragment.origin = center;
                fragment.position = center;
                fragment.peelAxis = VNorm(VCross(face.normal, suction.forward));
                m_Fragments.push_back(fragment);
            }
        }
        m_PaintAreaUntilNextFragment -= face.cellArea;

        RemoveCell(face, candidate.cellIndex);
        remainingArea -= UpdateCoverage(face, -1);
        ++removedCells;
    }

    // セルは分割せずに剥がすため、端数の超過分だけを次のフレームで調整する。
    m_PaintAreaOverrun = (std::max)(0.0, -remainingArea);
    if (m_SuctionCandidates.empty())
    {
        m_PaintAreaUntilNextFragment = 0.0;
    }
    m_SuctionCandidates.clear();
}

//*---------------------------------------------------------------------------------------
//*【?】破片を法線方向に持ち上げてから、縮めながらノズルへ移動させる
//*
//* [引数]
//* fragment : 移動させる落書きの破片
//* suction : 現在のノズル位置と吸引力
//* deltaTime : 経過時間（秒）
//*
//* [返値]
//* true : ノズルに到着した
//* false : 剥がれ中、または移動中
//*----------------------------------------------------------------------------------------
bool StagePaint::AdvanceFragment(PaintFragment& fragment, const SuctionInput& suction, float deltaTime)
{
    if (fragment.liftTime < PEEL_SECONDS)
    {
        const float liftStep = (std::min)(deltaTime, PEEL_SECONDS - fragment.liftTime);
        fragment.liftTime += liftStep;
        const float progress = fragment.liftTime / PEEL_SECONDS;
        const float lift = PEEL_HEIGHT * progress * (2.0f - progress);
        fragment.position = VAdd(fragment.origin, VScale(fragment.vertices[0].norm, lift));
        deltaTime -= liftStep;
    }

    if (deltaTime <= 0.0f)
    {
        return false;
    }

    const VECTOR toNozzle = VSub(suction.nozzle, fragment.position);
    const float distance = VSize(toNozzle);
    const float step = suction.settings.pullSpeed * deltaTime;
    if (distance <= step + FRAGMENT_ARRIVAL_RADIUS)
    {
        return true;
    }

    if (fragment.pullStartDistance == 0.0f)
    {
        fragment.pullStartDistance = distance;
    }
    fragment.position = VAdd(fragment.position, VScale(toNozzle, step / distance));
    const float scale = (std::max)(MIN_FRAGMENT_SCALE, (distance - step) / fragment.pullStartDistance);
    fragment.scale = (std::min)(fragment.scale, scale);
    return false;
}

//*---------------------------------------------------------------------------------------
//*【?】剥がれた破片を持ち上がりに合わせて傾け、まとめて描画する
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void StagePaint::DrawFragments()
{
    if (m_Fragments.empty())
    {
        return;
    }

    m_FragmentVertices.resize(m_Fragments.size() * 3);
    auto vertex = m_FragmentVertices.begin();
    for (const PaintFragment& fragment : m_Fragments)
    {
        const float tilt = PEEL_TILT * fragment.liftTime / PEEL_SECONDS;
        const MATRIX rotation = MGetRotAxis(fragment.peelAxis, tilt);
        const VECTOR normal = VTransformSR(fragment.vertices[0].norm, rotation);
        for (const VERTEX3D& original : fragment.vertices)
        {
            *vertex = original;
            const VECTOR local = VScale(VSub(original.pos, fragment.origin), fragment.scale * FRAGMENT_DRAW_SCALE);
            vertex->pos = VAdd(fragment.position, VTransformSR(local, rotation));
            vertex->norm = normal;
            ++vertex;
        }
    }

    DrawPolygon3D(m_FragmentVertices.data(), static_cast<int>(m_Fragments.size()), DX_NONE_GRAPH, TRUE);
}

//*---------------------------------------------------------------------------------------
//*【?】床の落書きと吸い込み中の破片を描画する
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void StagePaint::Draw()
{
    const int previousCulling = GetUseBackCulling();
    SetUseBackCulling(DX_CULLING_NONE);

    for (const auto& entry : m_Faces)
    {
        const Face& face = entry.second;
        if (face.vertices.empty())
        {
            continue;
        }

        DrawPolygon3D(face.vertices.data(),
            static_cast<int>(face.cellForSlot.size()),
            DX_NONE_GRAPH, TRUE);
    }

    DrawFragments();
    SetUseBackCulling(previousCulling);
}

//*---------------------------------------------------------------------------------------
//*【?】ステージの落書きと吸引中のデータを初期化する
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void StagePaint::Clear()
{
    m_SuctionCandidates.clear();
    m_Fragments.clear();
    m_FragmentVertices.clear();
    m_PaintAreaOverrun = 0.0;
    m_PaintAreaUntilNextFragment = 0.0;
    m_Faces.clear();
    m_PaintMapBlocks.clear();
    m_PaintMapRuns.clear();
    m_PaintMapRunsDirty = false;
    m_Coverage = {};
    m_PaintedCellCount = 0;
}

//*---------------------------------------------------------------------------------------
//*【?】連続する塗装区画をまとめた描画用の行を返す
//*
//* [引数]
//* なし
//*
//* [返値]
//* Z、Xの順に並ぶ塗装区間の読み取り専用参照
//*----------------------------------------------------------------------------------------
const std::vector<Game::PaintMapRun>& StagePaint::GetPaintMapRuns() const
{
    if (!m_PaintMapRunsDirty)
    {
        return m_PaintMapRuns;
    }

    m_PaintMapRuns.clear();
    const auto appendRun = [&](int z, int firstX, int lastX)
    {
        if (!m_PaintMapRuns.empty())
        {
            auto& previous = m_PaintMapRuns.back();
            if (previous.z == z && previous.lastX + 1 == firstX)
            {
                previous.lastX = lastX;
                return;
            }
        }
        m_PaintMapRuns.push_back({ z, firstX, lastX });
    };
    for (const auto& [key, block] : m_PaintMapBlocks)
    {
        const auto [z, left] = key;
        if (block.occupied == PAINT_BLOCK_WIDTH)
        {
            appendRun(z, left, left + PAINT_BLOCK_WIDTH - 1);
            continue;
        }
        for (int i = 0; i < PAINT_BLOCK_WIDTH; ++i)
        {
            if (block.counts[i] > 0)
            {
                appendRun(z, left + i, left + i);
            }
        }
    }
    m_PaintMapRunsDirty = false;
    return m_PaintMapRuns;
}

PaintCoverage StagePaint::
GetPaintCoverage() const
{
    return m_Coverage;
}

//*---------------------------------------------------------------------------------------
//*【?】ブラシが重なるセルを塗る、または消す
//*
//* [引数]
//* triangleId : 対象面の番号
//* center : ブラシの中心座標
//* radius : ブラシの半径
//* ink : 塗る色のビット。0 の場合は消去
//*
//* [返値]
//* 変化した面積の絶対値
//*----------------------------------------------------------------------------------------
double StagePaint::EditTriangle(int triangleId, const VECTOR& center, float radius, std::uint8_t ink)
{
    auto it = m_Faces.find(triangleId);
    if (it == m_Faces.end() || !std::isfinite(radius) || radius <= 0.0f)
    {
        return 0.0;
    }

    Face& face = it->second;
    if (ink == 0 && face.cellForSlot.empty())
    {
        return 0.0;
    }

    const int countBefore = static_cast<int>(face.cellForSlot.size());
    const VECTOR offset = VScale(face.normal, PAINT_SURFACE_OFFSET);
    const Brush brush{ center, radius };

    VisitCells({ face.a, face.b, face.c }, face.divisions, 0,
        face.longestEdge, &brush, [&](int index, const CellTriangle& triangle)
        {
            if (face.cells.empty())
            {
                const int cellCount = face.divisions * face.divisions;
                face.cells.assign(cellCount, 0);
                face.slotForCell.assign(cellCount, -1);
            }

            // 既存の混色規則。0 は掃除、8 は虹、1・2・4 は赤・青・緑。
            const std::uint8_t before = face.cells[index];
            std::uint8_t after = 0;
            if (ink == 8)
            {
                after = static_cast<std::uint8_t>(before | 8);
            }
            else if (ink != 0)
            {
                after = static_cast<std::uint8_t>((before & 7) | ink);
            }

            if (before == after)
            {
                return;
            }

            if (after == 0)
            {
                RemoveCell(face, index);
                return;
            }

            int slot = face.slotForCell[index];

            // 新規塗装。新しいセルだけ、頂点3個分の場所を取る
            if (before == 0)
            {
                slot = static_cast<int>(face.cellForSlot.size());
                face.cellForSlot.push_back(index);
                face.slotForCell[index] = slot;
                face.vertices.resize(face.vertices.size() + 3);
            }

            const VECTOR points[3] = { triangle.a, triangle.b, triangle.c };
            for (int k = 0; k < 3; ++k)
            {
                VERTEX3D& vertex = face.vertices[slot * 3 + k];

                if (before == 0)
                {
                    vertex.pos = VAdd(points[k], offset);
                    vertex.norm = face.normal;
                }

                // 元の床座標で色を求めるので、虹の模様も従来と同じ
                vertex.dif = CellColor(points[k], after); 
                vertex.spc = GetColorU8(140, 140, 140, 255);
            }

            if (before == 0)
            {
                UpdatePaintMapTiles(face.vertices.data() + slot * 3, 1);
            }
            face.cells[index] = after;
        });

    const int countAfter = static_cast<int>(face.cellForSlot.size());
    return UpdateCoverage(face, countAfter - countBefore);
}

//*---------------------------------------------------------------------------------------
//*【?】同じ行の塗装セル数を更新し、表示範囲が変わったときだけ再集計を予約する
//*
//* [引数]
//* z : 区画の行番号
//* firstX, endX : 更新するX区間（endXは含まない）
//* cellDelta : 塗装は1、掃除は-1
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void StagePaint::UpdatePaintMapRow(int z, int firstX, int endX, int cellDelta)
{
    for (int x = firstX; x < endX;)
    {
        // 負の座標も含め、同じ32区画は1回の検索でまとめて更新する。
        const int offset = (x % PAINT_BLOCK_WIDTH + PAINT_BLOCK_WIDTH) % PAINT_BLOCK_WIDTH;
        const int length = (std::min)(endX - x, PAINT_BLOCK_WIDTH - offset);
        auto it = m_PaintMapBlocks.try_emplace({ z, x - offset }).first;
        auto& block = it->second;
        for (int i = offset; i < offset + length; ++i)
        {
            int& count = block.counts[i];
            const bool wasPainted = count > 0;
            count += cellDelta;
            if (wasPainted != (count > 0))
            {
                block.occupied += cellDelta;
                m_PaintMapRunsDirty = true;
            }
        }
        if (block.occupied == 0)
        {
            m_PaintMapBlocks.erase(it);
        }
        x += length;
    }
}

//*---------------------------------------------------------------------------------------
//*【?】塗装セルの三角形が面積を持って重なるXZ区画の個数を更新する
//*
//* [引数]
//* vertices : 塗装セルの3頂点
//* cellDelta : 新規塗装は1、掃除は-1
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void StagePaint::UpdatePaintMapTiles(const VERTEX3D* vertices, int cellDelta)
{
    const VECTOR& a = vertices[0].pos;
    const VECTOR& b = vertices[1].pos;
    const VECTOR& c = vertices[2].pos;
    const auto firstTile = [](float value) { return static_cast<int>(std::floor(value / PAINT_MAP_TILE_SIZE)); };
    const auto pastLastTile = [](float value) { return static_cast<int>(std::ceil(value / PAINT_MAP_TILE_SIZE)); };
    const int firstX = firstTile((std::min)({ a.x, b.x, c.x }));
    const int endX = pastLastTile((std::max)({ a.x, b.x, c.x }));
    const int firstZ = firstTile((std::min)({ a.z, b.z, c.z }));
    const int endZ = pastLastTile((std::max)({ a.z, b.z, c.z }));

    // 大半の小さなセルは1区画に収まる。
    if (endX == firstX + 1 && endZ == firstZ + 1)
    {
        UpdatePaintMapRow(firstZ, firstX, endX, cellDelta);
        return;
    }

    // Z方向に1行ずつ三角形を切り、その帯にかかるX区間を埋める。
    for (int z = firstZ; z < endZ; ++z)
    {
        const float rowMin = z * PAINT_MAP_TILE_SIZE;
        const float rowMax = (z + 1) * PAINT_MAP_TILE_SIZE;
        float minX = (std::numeric_limits<float>::max)();
        float maxX = (std::numeric_limits<float>::lowest)();
        for (int edge = 0; edge < 3; ++edge)
        {
            const VECTOR* low = &vertices[edge].pos;
            const VECTOR* high = &vertices[(edge + 1) % 3].pos;
            if (low->z > high->z)
            {
                std::swap(low, high);
            }
            const float from = (std::max)(rowMin, low->z);
            const float to = (std::min)(rowMax, high->z);
            if (from >= to)
            {
                continue;
            }
            const float slope = (high->x - low->x) / (high->z - low->z);
            const float x0 = from == low->z ? low->x : low->x + (from - low->z) * slope;
            const float x1 = to == high->z ? high->x : low->x + (to - low->z) * slope;
            minX = (std::min)({ minX, x0, x1 });
            maxX = (std::max)({ maxX, x0, x1 });
        }
        if (minX < maxX)
        {
            UpdatePaintMapRow(z, firstTile(minX), pastLastTile(maxX), cellDelta);
        }
    }
}

//*---------------------------------------------------------------------------------------
//*【?】セルの塗りを消し、最後のセルで空いた描画スロットを埋める
//*
//* [引数]
//* face : セルを保持する面
//* index : 消す塗装済みセルの番号
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void StagePaint::RemoveCell(Face& face, int index)
{
    const int slot = face.slotForCell[index];
    // スロットを詰める前に、消す三角形が覆っていた区画から取り除く。
    UpdatePaintMapTiles(face.vertices.data() + slot * 3, -1);

    const int lastSlot = static_cast<int>(face.cellForSlot.size()) - 1;
    if (slot != lastSlot)
    {
        std::copy_n(face.vertices.data() + lastSlot * 3, 3, face.vertices.data() + slot * 3);
        const int movedCell = face.cellForSlot[lastSlot];
        face.cellForSlot[slot] = movedCell;
        face.slotForCell[movedCell] = slot;
    }

    face.vertices.resize(lastSlot * 3);
    face.cellForSlot.pop_back();
    face.slotForCell[index] = -1;
    face.cells[index] = 0;
}

//*---------------------------------------------------------------------------------------
//*【?】セル数の増減に合わせて、ステージ全体の塗られた面積を更新する
//*
//* [引数]
//* face : 変更したセルを保持する面
//* cellDelta : 増減したセル数
//*
//* [返値]
//* 変化した面積の絶対値
//*----------------------------------------------------------------------------------------
double StagePaint::UpdateCoverage(const Face& face, int cellDelta)
{
    const double areaDelta = cellDelta * face.cellArea;
    m_PaintedCellCount += cellDelta;
    m_Coverage.dirtyArea += areaDelta;
    if (m_PaintedCellCount == 0)
    {
        m_Coverage.dirtyArea = 0.0;
    }
    return std::abs(areaDelta);
}
