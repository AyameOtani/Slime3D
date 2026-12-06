#pragma once
#include <vector>
#include <unordered_map>
#include <cstdint>
#include <map>
#include <array>
#include <utility>
#include "../GameDefinitions.h"

class Stage;

// ***************************************************************************************
// ---------------------------------------------------------------------------------------
/* --- @:StagePaint Class --- */
//
// 【?】
//
// ***************************************************************************************
class StagePaint
{
private:
    struct Face
    {
        VECTOR a, b, c;
        VECTOR normal{};                    // 描画時に床の上へ少し浮かせる方向
        int divisions = 1;
        double cellArea = 0.0;
        float longestEdge = 0.0f;           // ブラシから遠い領域を除外するために使う


        std::vector<std::uint8_t> cells;  // セル番号 → 色。0 は未塗装
        std::vector<int> slotForCell;     // セル番号 → 描画位置。-1 は未塗装
        std::vector<int> cellForSlot;     // 描画位置 → セル番号
        std::vector<VERTEX3D> vertices;   // 着色セル1個につき連続する3頂点
    };

    struct SuctionCandidate
    {
        Face* face;
        int cellIndex;
        float distanceSq;
    };

    struct PaintFragment
    {
        VERTEX3D vertices[3];
        VECTOR origin;
        VECTOR position;
        VECTOR peelAxis;
        float liftTime = 0.0f;
        float pullStartDistance = 0.0f;
        float scale = 1.0f;
    };

    std::unordered_map<int, Face> m_Faces;
    static constexpr int PAINT_BLOCK_WIDTH = 32;
    struct PaintMapBlock
    {
        std::array<int, PAINT_BLOCK_WIDTH> counts{}; // 各区画に重なる塗装セル数
        int occupied = 0;
    };
    std::map<std::pair<int, int>, PaintMapBlock> m_PaintMapBlocks; // (行Z, ブロック左端X) 順
    mutable std::vector<Game::PaintMapRun> m_PaintMapRuns;
    mutable bool m_PaintMapRunsDirty = false;
    std::vector<SuctionCandidate> m_SuctionCandidates;
    std::vector<PaintFragment> m_Fragments;
    std::vector<VERTEX3D> m_FragmentVertices;
    double m_PaintAreaOverrun = 0.0;           // セル単位で面積を超過した分を次のフレームから引く
    double m_PaintAreaUntilNextFragment = 0.0; // 次の破片を描画するまでに吸う面積
    Game::PaintCoverage m_Coverage{};
    std::int64_t m_PaintedCellCount = 0;  // ステージ全体の着色セル数
public:
    void RegisterTriangle(int triangleId, const VECTOR& a, const VECTOR& b, const VECTOR& c);
    void Clear();
    void ApplyToTriangle(int triangleId, const VECTOR& center, float radius, Game::PAINT_COLOR color);
    double CleanTriangle(int triangleId, const VECTOR& center, float radius);
    Game::PaintCoverage GetPaintCoverage() const;
    const std::vector<Game::PaintMapRun>& GetPaintMapRuns() const;
    void UpdateSuction(const Stage& stage, const Game::SuctionInput& suction,
        float deltaTime, const std::vector<int>& triangleIds);
    void Draw();

private:
    double EditTriangle(int triangleId, const VECTOR& center, float radius, std::uint8_t ink);
    void UpdatePaintMapRow(int z, int firstX, int endX, int cellDelta);
    void UpdatePaintMapTiles(const VERTEX3D* vertices, int cellDelta);
    void RemoveCell(Face& face, int index);
    double UpdateCoverage(const Face& face, int cellDelta);
    void DrawFragments();
    static bool AdvanceFragment(PaintFragment& fragment, const Game::SuctionInput& suction, float deltaTime);
};

