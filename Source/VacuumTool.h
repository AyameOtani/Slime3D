#pragma once
#include "GameDefinitions.h"

// プレイヤーが持つ掃除機。入力・ノズルの姿勢と演出を管理する。
class VacuumTool
{
public:
	static constexpr float PULL_SPEED = 14.0f;
	static constexpr float CAPTURE_RADIUS = 0.55f;
	static constexpr float LAUNCH_SPEED = 24.0f;

	Game::SuctionInput Update(const VECTOR& playerPosition, const VECTOR& aimDirection);
	void Stop();

	static bool IsInRange(const Game::SuctionInput& input, const VECTOR& position);
	static void PlayCaptureEffect(const VECTOR& nozzle, float radius);

private:
	void UpdateEffect(const Game::SuctionInput& input);

	int m_EffectHandle = -1;
	bool m_WasSucking = false;
	bool m_RightWasDown = false;
};
