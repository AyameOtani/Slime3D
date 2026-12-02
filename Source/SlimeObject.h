#pragma once
#include "Object3D.h"
#include "GameDefinitions.h"
#include "SlimeVisual.h"

class Stage;
class SlimeManager;

namespace SlimeDef = Game::Slime;

// ***************************************************************************************
// ---------------------------------------------------------------------------------------
/* --- @:SlimeObject Class --- */
//
// 【?】スライムの処理を行うクラス
//
// ***************************************************************************************
class SlimeObject : public Object3D
{
private:
	SlimeDef::SlimeRuntime m_Runtime;						// ランタイムデータ
	const SlimeDef::SlimeSizeDefinition* m_pSizeDefinition; // サイズごとの固定定義データの参照
	SlimeVisual m_Visual;	
	float m_PaintCooldown = 0.0f;
	bool m_HasPaintPoint = false;
	bool m_ReturnRequested;									// プールに返却をリクエスト
	VECTOR m_LastPaintPoint;	// 最後に塗った箇所

	int m_ShotsRemaining = 0;
	float m_ShotTimer = 0.0f; // 次のバーストまたは連射中の次弾までの秒数

	float m_StunTime = 0.0f;
	VECTOR m_SplitNormal{};
public:
	SlimeObject();
	~SlimeObject();

	void Init(const SlimeDef::SlimeSizeDefinition* definition, const SlimeDef::SLIME_SPLIT_PHASE splitPhase, const SlimeDef::SLIME_TYPE type, int color);
	void Update()override;
	void Draw()override;
	void DrawShadow()override;

	void RefreshVisual();										// 状態の初期化を行う（オブジェクトプール用）
	void ResetForReuse();										// 状態の初期化を行う（オブジェクトプール用）
	void RequestReturn();										// プールへの返却をリクエスト

	bool CanPull(const Game::SuctionInput& suction) const;
	bool CanSplitOnImpact() const;
	void BeginSplit(const VECTOR& away);
	void BeginScatter(VECTOR velocity);
	void ResumeWalking();
	VECTOR GetSplitNormal() const { return m_SplitNormal; }

	bool IsReturnRequested()const { return m_ReturnRequested; }	// プール返却リクエストフラグ

	void SetFace(int face);	// 表情の設定
	const SlimeDef::SlimeRuntime& GetRuntime() const { return m_Runtime; }	// ランタイムデータの取得
	float GetMoveSpeed() const {											// 移動速度の取得
		return m_pSizeDefinition ? m_pSizeDefinition->moveSpeed : 0.0f;
	}

private:
	void ResetShooting();
	bool UpdateShooting(SlimeManager& manager, float dt);
	void UpdateWanderDirection(float dt);
	bool PrepareFreeMovement(const Stage& stage, float dt, VECTOR& velocity);
	bool TryPaintGround(Stage& stage, const Game::SurfaceHit& hit, bool landed);
	void PlayPaintEffect(const VECTOR& position);
	bool UpdateVacuum(const Game::SuctionInput& suction, float dt);
	void UpdateFlight(float dt);
	void FollowNozzle(const Game::SuctionInput& suction);
};

