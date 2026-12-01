#include "VacuumTool.h"
#include "Master.h"
#include <cmath>

namespace
{
	constexpr float GRIP_HEIGHT = 0.5f;
	constexpr float NOZZLE_LENGTH = 0.6f;
	constexpr float SUCTION_RANGE = 8.0f;
	constexpr float COS_HALF_ANGLE_SQ = 0.25f; // 半角60度
	constexpr unsigned int END_SUCTION_TRIGGER = 0;
}

//*---------------------------------------------------------------------------------------
//*【?】ノズルの位置と向きを更新し、吸引・射出の入力を取得する
//*
//* [引数]
//* playerPosition : プレイヤーのワールド座標
//* aimDirection : 照準の方向
//*
//* [返値]
//* このフレームの吸引・射出入力とノズルの姿勢
//*----------------------------------------------------------------------------------------
Game::SuctionInput VacuumTool::Update(const VECTOR& playerPosition, const VECTOR& aimDirection)
{
	Game::SuctionInput input{};
	const bool validAim = VSquareSize(aimDirection) > 0.000001f;
	input.forward = validAim ? VNorm(aimDirection) : VGet(0, 0, 1);
	input.grip = VAdd(playerPosition, VGet(0, GRIP_HEIGHT, 0));
	input.nozzle = VAdd(input.grip, VScale(input.forward, NOZZLE_LENGTH));

	const int buttons = GetMouseInput();
	const bool rightDown = (buttons & MOUSE_INPUT_RIGHT) != 0;
	const bool canOperate = validAim && GetWindowActiveFlag() != FALSE;
	input.active = canOperate && (buttons & MOUSE_INPUT_LEFT) != 0;
	input.firePressed = canOperate && rightDown && !m_RightWasDown;
	m_RightWasDown = rightDown;

	UpdateEffect(input);
	return input;
}

//*---------------------------------------------------------------------------------------
//*【?】指定位置がノズル前方の吸引範囲に入っているかを判定する
//*
//* [引数]
//* input : このフレームの吸引情報
//* position : 判定するワールド座標
//*
//* [返値]
//* true : 吸引中で、指定位置が範囲内
//* false : 吸引していないか、指定位置が範囲外
//*----------------------------------------------------------------------------------------
bool VacuumTool::IsInRange(const Game::SuctionInput& input, const VECTOR& position)
{
	if (!input.active)
	{
		return false;
	}
	const VECTOR offset = VSub(position, input.nozzle);
	const float distanceSq = VSquareSize(offset);
	const float front = VDot(offset, input.forward);
	return distanceSq <= SUCTION_RANGE * SUCTION_RANGE && front >= 0.0f
		&& front * front >= distanceSq * COS_HALF_ANGLE_SQ;
}

//*---------------------------------------------------------------------------------------
//*【?】吸引入力に合わせてエフェクトを再生・終了し、再生位置と向きを更新する
//*
//* [引数]
//* input : 吸引の状態とノズルの姿勢
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void VacuumTool::UpdateEffect(const Game::SuctionInput& input)
{
	auto* effects = Master::mpEffectManager;
	if (input.active)
	{
		// ボタンを押し直した場合は、終了演出中のインスタンスを片付ける。
		if (!m_WasSucking)
		{
			Stop();
		}
		if (m_EffectHandle < 0 || !effects->IsPlayingEffect3D(m_EffectHandle))
		{
			m_EffectHandle = effects->PlayEffect3D("Vacuum");
		}

		if (m_EffectHandle >= 0)
		{
			const VECTOR& dir = input.forward;
			const float yaw = std::atan2(dir.x, dir.z);
			const float pitch = std::atan2(-dir.y, std::sqrt(dir.x * dir.x + dir.z * dir.z));
			effects->SetPosEffect3D(m_EffectHandle, input.nozzle);
			effects->SetRotationEffect3D(m_EffectHandle, VGet(pitch, yaw, 0));
		}
	}
	else if (m_WasSucking && m_EffectHandle >= 0 && effects->IsPlayingEffect3D(m_EffectHandle))
	{
		effects->SendTrigger(m_EffectHandle, END_SUCTION_TRIGGER);
	}
	m_WasSucking = input.active;
}

//*---------------------------------------------------------------------------------------
//*【?】吸引エフェクトを停止し、再生状態をリセットする
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void VacuumTool::Stop()
{
	auto* effects = Master::mpEffectManager;
	if (effects && m_EffectHandle >= 0 && effects->IsPlayingEffect3D(m_EffectHandle))
	{
		effects->StopEffect(m_EffectHandle);
	}
	m_EffectHandle = -1;
	m_WasSucking = false;
}

//*---------------------------------------------------------------------------------------
//*【?】ノズルの先端で捕獲エフェクトを再生する
//*
//* [引数]
//* nozzle : ノズル先端のワールド座標
//* radius : エフェクトの大きさに使うスライムの半径
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void VacuumTool::PlayCaptureEffect(const VECTOR& nozzle, float radius)
{
	auto* effects = Master::mpEffectManager;
	const int handle = effects->PlayEffect3D("Capture");
	if (handle >= 0)
	{
		effects->SetPosEffect3D(handle, nozzle);
		effects->SetScaleEffect3D(handle, VGet(radius, radius, radius));
	}
}
