#pragma once
#include "GameDefinitions.h"
#include "SoundManager.h"
#include <optional>

class SlimeManager;

// ***************************************************************************************
// ---------------------------------------------------------------------------------------
/* --- @:VacuumTool Class --- */
//
// 【?】プレイヤーが持つ吸引ツール。入力・ノズルの姿勢と演出を管理する
//
// ***************************************************************************************
class VacuumTool
{
private:
	Game::SuctionSettings m_SuctionSettings{};
	int m_ModelHandle = -1; // モデルの所有者はPlayerObject
	int m_MuzzleFrameIndex = -1;
	int m_EffectHandle = -1;
	bool m_WasSucking = false;
	bool m_RightWasDown = false;
	std::optional<SoundManager::SOUND_SE> m_PlayingSuctionSE; // 吸引音の種類。停止中は空
public:
	static constexpr float CAPTURE_RADIUS = 0.55f;
	static constexpr float LAUNCH_SPEED = 36.0f;

	void SetModelHandle(int modelHandle);	// モデルハンドルの設定
	Game::SuctionInput Update(bool omnidirectional = false, float effectScale = 1.0f);	// 更新
	void Stop();
	const Game::SuctionSettings& GetSuctionSettings() const { return m_SuctionSettings; }	//
	bool SetSuctionSettings(const Game::SuctionSettings& settings);	
	static void DrawLaunchGuide(const SlimeManager& slimes);	// 発射方向のガイド線を描画

	static bool IsInRange(const Game::SuctionInput& input, const VECTOR& position,
		float targetRadius = 0.0f, float extraDepth = 0.0f);
	static void PlayLaunchEffect(const Game::SuctionInput& input);		// 発射時のエフェクト
	static void PlayCaptureEffect(const VECTOR& nozzle, float radius);	// 吸い込み時のエフェクト

private:
	void UpdateEffect(const Game::SuctionInput& input, float effectScale);
	void StopEffect();
	void UpdateSound(const Game::SuctionInput& input);
};
