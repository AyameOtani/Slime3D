#pragma once
#include "Object3D.h"
#include "GameDefinitions.h"
#include "VacuumTool.h"
#include "SlimeModel.h"
#include "Animation/Animator.h"
#include <vector>

// ***************************************************************************************
// ---------------------------------------------------------------------------------------
/* --- @:PlayerObject Class --- */
//
// 【?】プレイヤーの処理を行うクラス
//
// ***************************************************************************************
class PlayerObject :  public Object3D
{
private:
	Animator m_Animator;
	int m_ModelHandle = -1;
	int m_RightHandFrameIndex = -1;
	int m_VacuumModelHandle = -1;
	std::vector<int> m_MotionHandles; // ResourceManagerから取得した複製を所有する
	VacuumTool m_VacuumTool;		// 吸引ツール
	bool m_IsCameraRelativeMove;	// カメラの向きに合わせて、移動方向を変えるかどうかのフラグ
	bool m_IsGrounded;				// 接地状態か
	float m_MoveMaxSpeed;			// 最大速度
	float m_GroundMoveScale = 1.0f;
	float m_DeltaTime;				// 前回の更新から経過した秒数
	float m_Acceleration;			// 加速度
	VECTOR m_Velocity;				// 移動速度
	VECTOR m_CameraForward;			// カメラの向き
	bool m_OldSpace;
	float m_ImpactUponLandingEffectCoolDown;
public:
	static constexpr float BODY_RADIUS = 0.5f;
	static constexpr float BODY_HEIGHT = 1.0f;

	VECTOR GetFootPosition() const { return VAdd(GetPosition(), VGet(0, -BODY_RADIUS, 0)); }
	VECTOR GetPaintAimPoint() const { return VAdd(GetPosition(), VGet(0, BODY_HEIGHT * 0.5f, 0)); }
	void OnPaintShotHit(Game::PAINT_COLOR color);

	PlayerObject();
	~PlayerObject();

	VacuumTool& GetVacuumTool() { return m_VacuumTool; }

	void Init();
	void Update()override;
	void Draw()override;
	void DrawShadow()override;

	void SetIsCameraRelativeMove(bool flag) { m_IsCameraRelativeMove = flag; }	// カメラの向きに合わせて移動方向を変えるかのフラグ設定

	// 移動に必要なパラメータの設定
	void SetMoveParameters(const VECTOR& camerafoward, float dt, float groundMoveScale = 1.0f);

	void UpdateTitle(float dt);

private:
	void ReleaseModel();
	void UpdateModelPose();
	void UpdateAnimation(bool wasGrounded, bool jumped);
	void ResolveCollision(const Game::BoxCollider& box);
	VECTOR ClosestPoint(const VECTOR& p, const Game::BoxCollider& box);
};

