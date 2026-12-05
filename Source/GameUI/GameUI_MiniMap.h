#pragma once
#include "../Object2D.h"
#include <vector>

// ***************************************************************************************
// ---------------------------------------------------------------------------------------
/* --- @:GameUI_MiniMap Class --- */
//
// 【?】ゲーム中に表示する円形のミニマップ
// 
// [表示アイコン]
//		アイテム：黄
//		スライム：赤
//
// ***************************************************************************************
class GameUI_MiniMap : public Object2D
{
private:
	float m_HorizontalAngle;      // ミニマップの水平回転角度（ラジアン）
    VECTOR m_CenterPos; // ミニマップの中心座標
    const std::vector<VECTOR>&m_SlimePositions;
	const std::vector<VECTOR>&m_ItemPositions;
public:
    GameUI_MiniMap(const std::vector<VECTOR>& slimePositions, const std::vector<VECTOR>& itemPositions);
    ~GameUI_MiniMap();

    void Init();
    void Update() override;
    void Draw()override;

    float ConvertToMiniMapX(float worldX, float worldZ, float playerX, float playerZ);
    float ConvertToMiniMapY(float worldX, float worldZ, float playerX, float playerZ);

    /*　ミニマップ内に収める */
    void ClampToMinimap(int& x, int& y, int centerX, int centerY, float radius);

	void SetHorizontalAngle(float angle) { m_HorizontalAngle = angle; }
	void SetCenterPos(const VECTOR& pos) { m_CenterPos = pos; }
};

