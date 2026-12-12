#pragma once
#include "GameDefinitions.h"

class SlimeManager;

// プレイヤーが持つ掃除機。入力・ノズルの姿勢と演出を管理する。
class VacuumTool
{
public:
	static constexpr float CAPTURE_RADIUS = 0.55f;
	static constexpr float LAUNCH_SPEED = 36.0f;

	void SetModelHandle(int modelHandle);
	Game::SuctionInput Update(bool omnidirectional = false, float effectScale = 1.0f);
	void Stop();
	const Game::SuctionSettings& GetSuctionSettings() const { return m_SuctionSettings; }
	bool SetSuctionSettings(const Game::SuctionSettings& settings);
	static void DrawLaunchGuide(const SlimeManager& slimes);

	static bool IsInRange(const Game::SuctionInput& input, const VECTOR& position,
		float targetRadius = 0.0f, float extraDepth = 0.0f);
	static void PlayCaptureEffect(const VECTOR& nozzle, float radius);

private:
	void UpdateEffect(const Game::SuctionInput& input, float effectScale);

	Game::SuctionSettings m_SuctionSettings{};
	int m_ModelHandle = -1; // モデルの所有者はPlayerObject
	int m_MuzzleFrameIndex = -1;
	int m_EffectHandle = -1;
	bool m_WasSucking = false;
	bool m_RightWasDown = false;
};
