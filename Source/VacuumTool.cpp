#include "VacuumTool.h"
#include "SlimeManager.h"
#include "Master.h"
#include "Scene.h"
#include <cmath>

namespace
{
	constexpr char MUZZLE_FRAME[] = "Muzzle";
	constexpr float LAUNCH_GUIDE_LENGTH = 12.0f; // ワールド座標での表示長
	constexpr float LAUNCH_GUIDE_WIDTH = 4.0f; // ガイドの横幅
	constexpr int LAUNCH_GUIDE_ALPHA = 200;
	constexpr float LAUNCH_GUIDE_RADIUS = 4.0f;
	constexpr unsigned int END_SUCTION_TRIGGER = 0;
	constexpr float LAUNCH_EFFECT_SCALE = 1.0f;
	constexpr float LAUNCH_EFFECT_SPEED = 1.5f;
	constexpr float LAUNCH_CAMERA_SHAKE_DURATION = 0.3f;
	constexpr VECTOR LAUNCH_CAMERA_SHAKE_STRENGTH = { 0.1f, 0.2f, 0.1f };
}

//*---------------------------------------------------------------------------------------
//*【?】吸引口のフレーム番号をモデルの変更時に取得する
//*
//* [引数] modelHandle : プレイヤーが所有する掃除機モデル。解除時は -1
//* [返値] なし
//*----------------------------------------------------------------------------------------
void VacuumTool::SetModelHandle(int modelHandle)
{
	m_ModelHandle = modelHandle;
	m_MuzzleFrameIndex = modelHandle >= 0 ? MV1SearchFrame(modelHandle, MUZZLE_FRAME) : -1;
	if (modelHandle >= 0 && m_MuzzleFrameIndex < 0)
	{
		LogFileAdd("VacuumTool.mv1 に Muzzle フレームが見つかりませんでした。");
	}
}

//*---------------------------------------------------------------------------------------
//*【?】吸引口の位置とツールの向きから、そのフレームの吸引・射出入力を求める
//*
//* [引数]
//* omnidirectional : アイテムによる自動の全周吸引を行うか
//* effectScale : 前方吸引エフェクトの表示倍率（通常は1）
//*
//* [返値]
//* このフレームの吸引・射出入力とノズルの姿勢
//*----------------------------------------------------------------------------------------
Game::SuctionInput VacuumTool::Update(bool omnidirectional, float effectScale)
{
	Game::SuctionInput input{};
	input.settings = m_SuctionSettings;
	const bool hasMuzzle = m_MuzzleFrameIndex >= 0;
	if (hasMuzzle)
	{
		const MATRIX toolWorld = MV1GetMatrix(m_ModelHandle);
		input.grip = VTransform(VGet(0, 0, 0), toolWorld);
		input.nozzle = MV1GetFramePosition(m_ModelHandle, m_MuzzleFrameIndex);
		// モデルの +X が筒の前方。方向ベクトルからモデルの拡大率を除く。
		input.forward = VNorm(VTransformSR(VGet(1, 0, 0), toolWorld));
		if (!omnidirectional)
		{
			input.up = VNorm(VTransformSR(VGet(0, 1, 0), toolWorld));
		}
	}

	const int buttons = GetMouseInput();
	const bool rightDown = (buttons & MOUSE_INPUT_RIGHT) != 0;
	const bool canOperate = hasMuzzle && GetWindowActiveFlag() != FALSE;
	input.omnidirectional = omnidirectional;
	input.active = (omnidirectional && hasMuzzle) || (canOperate && (buttons & MOUSE_INPUT_LEFT) != 0);
	input.firePressed = canOperate && rightDown && !m_RightWasDown;
	if (input.firePressed)
	{
		input.launchVelocity = VScale(input.forward, LAUNCH_SPEED);
	}
	m_RightWasDown = rightDown;

	UpdateEffect(input, effectScale);
	UpdateSound(input);

	return input;
}

//*---------------------------------------------------------------------------------------
//*【?】指定された吸引範囲、引き寄せ速度、落書きの吸い取り量を設定する
//*
//* [引数]
//* settings : 変更後の吸引性能
//*
//* [返値]
//* true : 設定を反映した
//* false : 無効な値があり、設定を変更できなかった
//*----------------------------------------------------------------------------------------
bool VacuumTool::SetSuctionSettings(const Game::SuctionSettings& settings)
{
	if (!std::isfinite(settings.range) || settings.range <= 0.0f ||
		!std::isfinite(settings.halfHeight) || settings.halfHeight < 0.0f ||
		!std::isfinite(settings.paintExtraDepth) || settings.paintExtraDepth < 0.0f ||
		!std::isfinite(settings.pullSpeed) || settings.pullSpeed <= 0.0f ||
		!std::isfinite(settings.paintAreaPerSecond) || settings.paintAreaPerSecond <= 0.0f)
	{
		return false;
	}

	m_SuctionSettings = settings;
	return true;
}

//*---------------------------------------------------------------------------------------
//*【?】引き寄せ中・保持中のスライムの射出方向をガイド線で示す
//*
//* [引数]
//* slimes : 現在の吸引情報とノズルの対象を管理するスライムマネージャー
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void VacuumTool::DrawLaunchGuide(const SlimeManager& slimes)
{
	const SlimeObject* target = slimes.GetNozzleSlime();
	if (!target || !target->IsActive())
	{
		return;
	}

	const auto& input = slimes.GetSuction();
	const auto state = target->GetRuntime().state;
	const bool held = state == Game::Slime::SlimeState::Held;
	if (!held && !(input.active && state == Game::Slime::SlimeState::Sucked))
	{
		return;
	}

	int previousBlendMode = DX_BLENDMODE_NOBLEND;
	int previousBlendParam = 0;
	GetDrawBlendMode(&previousBlendMode, &previousBlendParam);

	const VECTOR start = held ? target->GetPosition() : input.nozzle;
	//const VECTOR end = VAdd(start, VScale(input.forward, LAUNCH_GUIDE_LENGTH));
	const VECTOR dir = VScale(input.forward, LAUNCH_GUIDE_LENGTH);
	const VECTOR right = VCross(input.forward, VGet(0.0f, 1.0f, 0.0f));
	const VECTOR pos1 = held ? target->GetPosition() : input.nozzle;;
	const VECTOR pos2 = VAdd(VAdd(start, dir), VScale(right, LAUNCH_GUIDE_WIDTH));
	const VECTOR pos3 = VAdd(VAdd(start, dir), VScale(right, -LAUNCH_GUIDE_WIDTH));
	//DrawLine3D(start, end, GetColor(255, 225, 60));

	SetDrawBlendMode(DX_BLENDMODE_ALPHA, LAUNCH_GUIDE_ALPHA);
	//DrawTriangle3D(pos1, pos2, pos3, GetColor(255, 225, 60), TRUE);
	const VECTOR top = start;
	const VECTOR bottom = VAdd(top, dir);
	DrawCone3D(top, bottom, LAUNCH_GUIDE_RADIUS, 12, GetColor(255, 225, 60), GetColor(0, 0, 0), TRUE);
	SetDrawBlendMode(previousBlendMode, previousBlendParam);
}

//*---------------------------------------------------------------------------------------
//*【?】対象がノズルの高さに届き、指定の扇形または全周の範囲に入るかを判定する
//*
//* [引数]
//* input : このフレームの吸引情報
//* position : 対象の中心座標
//* targetRadius : 対象の半径。点を判定するときは0
//* extraDepth : 下方向だけに追加する範囲
//*
//* [返値]
//* true : 吸引中で、指定位置が範囲内
//* false : 吸引していないか、指定位置が範囲外
//*----------------------------------------------------------------------------------------
bool VacuumTool::IsInRange(const Game::SuctionInput& input, const VECTOR& position,
	float targetRadius, float extraDepth)
{
	const VECTOR offset = VSub(position, input.nozzle);
	const float height = VDot(offset, input.up);
	const float halfHeight = input.settings.halfHeight + targetRadius;
	if (!input.active || height < -halfHeight - extraDepth || height > halfHeight)
	{
		return false;
	}
	const VECTOR planarOffset = VSub(offset, VScale(input.up, height));
	const float distanceSq = VSquareSize(planarOffset);
	if (distanceSq > input.settings.range * input.settings.range)
	{
		return false;
	}
	if (input.omnidirectional)
	{
		return true;
	}
	const float front = VDot(planarOffset, input.forward);
	return front >= 0.0f && front * front >= distanceSq * input.cosHalfAngleSq;
}

//*---------------------------------------------------------------------------------------
//*【?】吸引入力に合わせてエフェクトを再生・終了し、位置・向き・大きさを更新する
//*
//* [引数]
//* input : 吸引の状態とノズルの姿勢
//* effectScale : 再生中の前方吸引エフェクトに適用する表示倍率
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void VacuumTool::UpdateEffect(const Game::SuctionInput& input, float effectScale)
{
	auto* effects = Master::mpEffectManager;
	const bool forwardSuction = input.active && !input.omnidirectional;
	if (forwardSuction)
	{
		// ボタンを押し直した場合は、終了演出中のインスタンスを片付ける。
		if (!m_WasSucking)
		{
			StopEffect();
		}
		if (m_EffectHandle < 0 || !effects->IsPlayingEffect3D(m_EffectHandle))
		{
			m_EffectHandle = effects->PlayEffect3D("Vacuum");
		}

		if (m_EffectHandle >= 0)
		{
			const VECTOR& dir = input.forward;
			const float yaw = std::atan2(dir.x, dir.z);
			const float pitch = -std::atan2(dir.y, std::hypot(dir.x, dir.z));
			effects->SetPosEffect3D(m_EffectHandle, input.nozzle);
			effects->SetRotationEffect3D(m_EffectHandle, VGet(pitch, yaw, 0.0f));
			effects->SetScaleEffect3D(m_EffectHandle, VGet(effectScale, effectScale, effectScale));
		}
	}
	else if (m_WasSucking && m_EffectHandle >= 0 && effects->IsPlayingEffect3D(m_EffectHandle))
	{
		effects->SendTrigger(m_EffectHandle, END_SUCTION_TRIGGER);
	}
	m_WasSucking = forwardSuction;
}

//*---------------------------------------------------------------------------------------
//*【?】シーン終了時に、吸引エフェクトとループ中の吸引音を停止する
//*
//* [引数] なし
//* [返値] なし
//*----------------------------------------------------------------------------------------
void VacuumTool::Stop()
{
	StopEffect();
	UpdateSound(Game::SuctionInput{});
}

//*---------------------------------------------------------------------------------------
//*【?】前方吸引のエフェクトだけを停止し、吸引音の切り替えはUpdateSoundに任せる
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void VacuumTool::StopEffect()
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
//*【?】スライムを吐き出した瞬間のマズル位置で、射出方向に衝撃波を再生する
//*
//* [引数]
//* input : 射出時のノズルの位置と向きを含む吸引情報
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void VacuumTool::PlayLaunchEffect(const Game::SuctionInput& input)
{
	auto* effects = Master::mpEffectManager;
	const int handle = effects->TryPlayEffect3D("Eject");
	if (handle < 0)
	{
		return;
	}

	// 着地用リングの法線（素材の +Y 軸）をノズルの前方に合わせる。
	const VECTOR& dir = input.forward;
	const float yaw = std::atan2(dir.x, dir.z);
	const float pitch = 0.0;
	effects->SetPosEffect3D(handle, input.nozzle);
	effects->SetRotationEffect3D(handle, VGet(pitch, yaw, 0.0f));
	effects->SetScaleEffect3D(handle, LAUNCH_EFFECT_SCALE, LAUNCH_EFFECT_SCALE, LAUNCH_EFFECT_SCALE);
	effects->SetSpeedEffect3D(handle, LAUNCH_EFFECT_SPEED);

	//
	// 発射時、カメラシェイクを行う
	//
	Master::mpGameManager->GetSceneManager()
		->GetCurrentScene()
		->RequestCameraShake(LAUNCH_CAMERA_SHAKE_DURATION, LAUNCH_CAMERA_SHAKE_STRENGTH);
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


//*---------------------------------------------------------------------------------------
//*【?】吸引停止・通常吸引・全周吸引に合わせてループ音を切り替える
//*
//* [引数] input : 今回の吸引状態と全周バキュームの有無
//* [返値] なし
//*----------------------------------------------------------------------------------------
void VacuumTool::UpdateSound(const Game::SuctionInput& input)
{
	std::optional<SoundManager::SOUND_SE> nextSE;
	if (input.active)
	{
		// 専用音源がないときや読み込めなかったときは、通常の吸引音を継続する。
		const bool useOmniSound = input.omnidirectional &&
			Master::mpGameManager->GetSoundManager()->IsSELoaded(SoundManager::SE_VACUUM_OMNI);
		nextSE = useOmniSound ? SoundManager::SE_VACUUM_OMNI : SoundManager::SE_VACUUM;
	}

	// 吸引ボタンを押したままでも、実際に鳴らす音が変わったときだけ切り替える。
	if (nextSE == m_PlayingSuctionSE)
	{
		return;
	}

	auto* sound = Master::mpGameManager->GetSoundManager();
	if (m_PlayingSuctionSE)
	{
		sound->StopSE(*m_PlayingSuctionSE);
	}
	if (nextSE)
	{
		sound->PlayLoopSE(*nextSE);
	}
	m_PlayingSuctionSE = nextSE;
}