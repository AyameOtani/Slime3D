#include "PlayerObject.h"
#include "Stage.h"
#include "Master.h"

using namespace Game::Slime;
using namespace Helper::DxLib_Math;
using namespace Helper::Math;

namespace
{
	constexpr bool IS_HIDE = false;
	constexpr float GROUNDED_FRICTION_COEFFICIENT	= 0.86f;	// 接地時の摩擦係数
	constexpr float AIRBORNE_FRICTION_COEFFICIENT	= 0.985;	// 空中時の摩擦係数
	constexpr float GRAVITY							= 30.0f;
	constexpr float MAX_FALL_SPEED					= 10.0f;
	constexpr float JUMP_POWER						= 10.0f;
	// PlayerModel.mv1 の直立時の高さ。ゲーム内では従来のカプセルの全高に合わせる。
	constexpr float PLAYER_MODEL_HEIGHT = 160.69f;
	constexpr char RIGHT_HAND_FRAME[] = "mixamorig6:RightHand";
	constexpr float VACUUM_MODEL_SCALE = 65.0f;	// 存在感があるよう、結構でかめに
	// 掃除機の前方(+X)を手の指先方向(+Y)、上方(+Y)を親指側(+X)に合わせる。原点はグリップ。
	constexpr MATRIX VACUUM_AXES_TO_HAND = {{
		{ 0.0f, VACUUM_MODEL_SCALE, 0.0f, 0.0f },
		{ VACUUM_MODEL_SCALE, 0.0f, 0.0f, 0.0f },
		{ 0.0f, 0.0f, -VACUUM_MODEL_SCALE, 0.0f },
		{ 0.0f, 0.0f, 0.0f, 1.0f }
	}};
	// 待機時の指先は約18.5度上向き。グリップを軸にノズルを下げて正面に合わせる。
	constexpr float VACUUM_PITCH_DEGREES = -18.5f;
	const MATRIX VACUUM_GRIP_TO_HAND = MMult(MGetRotZ(DegToRad(VACUUM_PITCH_DEGREES)), VACUUM_AXES_TO_HAND);

	constexpr float RUN_SPEED_THRESHOLD = 0.25f;
	constexpr float MOTION_BLEND_SECONDS = 0.12f;
	constexpr char IDLE[] = "Idle";
	constexpr char RUN[] = "RunForward";
	constexpr char JUMP_UP[] = "JumpUp";
	constexpr char JUMP_LOOP[] = "JumpLoop";
	constexpr char JUMP_DOWN[] = "JumpDown";

	struct PlayerMotion
	{
		const char* name;
		float speed;
		bool loop;
	};
	constexpr PlayerMotion PLAYER_MOTIONS[] =
	{
		{ IDLE,      1.0f, true  },
		{ RUN,       1.0f, true  },
		{ JUMP_UP,   1.6f, false }, // 約0.33秒で踏み切り、現在のジャンプの頂点につなぐ
		{ JUMP_LOOP, 1.0f, true  },
		{ JUMP_DOWN, 1.0f, false }
	};
}

//*---------------------------------------------------------------------------------------
//*【?】コンストラクタ
//*----------------------------------------------------------------------------------------
PlayerObject::PlayerObject()
	: Object3D()
	, m_IsCameraRelativeMove(true)
	, m_IsGrounded(true)
	, m_MoveMaxSpeed(10.0f)
	, m_DeltaTime(0.0f)
	, m_ImpactUponLandingEffectCoolDown(0.0f)
	, m_Acceleration(120.0f)
	, m_Velocity(VEC_AllZero())
	, m_CameraForward(VEC_AllZero())
	, m_OldSpace(false)
{

}

//*---------------------------------------------------------------------------------------
//*【?】プレイヤーが所有するモデルを解放する
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
PlayerObject::~PlayerObject()
{
	ReleaseModel();
}

//*---------------------------------------------------------------------------------------
//*【?】プレイヤーにペイント弾が命中したことを受け取る
//*
//* [引数] color : 発射したスライムの塗装色
//* [返値] なし
//*----------------------------------------------------------------------------------------
void PlayerObject::OnPaintShotHit(Game::PAINT_COLOR /*color*/)
{
	// スタンなどの命中効果はここに追加する。
}

//*---------------------------------------------------------------------------------------
//*【?】プレイヤーのモデルと動作を読み込み、右手に装着する掃除機を準備する
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void PlayerObject::Init()
{
	ReleaseModel();
	auto* resources = Master::mpGameManager->GetResourceManager();

	// プレイヤーモデルの読み込み
	m_ModelHandle = resources->LoadModel("Resource/Player/MV1/PlayerModel.mv1");
	if (m_ModelHandle < 0)
	{
		LogFileAdd("PlayerModel.mv1 の読み込みに失敗しました。");
		return;
	}
	// アニメーターに設定
	m_Animator.SetModelHandle(m_ModelHandle);
	// アニメーションの読み込み
	for (const auto& motion : PLAYER_MOTIONS)
	{
		const std::string path = std::string("Resource/Player/MV1/ANIM_") + motion.name + ".mv1";
		const int source = resources->LoadModel(path);
		if (source >= 0)
		{
			m_MotionHandles.push_back(source);
		}
		if (source < 0 || !m_Animator.AddClip(motion.name, {0, source, motion.speed, motion.loop}))
		{
			LogFileAdd(("プレイヤーのアニメーションを登録できませんでした: " + path).c_str());
			ReleaseModel();
			return;
		}
	}

	if (!m_Animator.Play(IDLE))
	{
		LogFileAdd("プレイヤーの待機アニメーションを開始できませんでした。");
		ReleaseModel();
		return;
	}
	const float scale = (BODY_HEIGHT + 2.0f * BODY_RADIUS) / PLAYER_MODEL_HEIGHT;
	MV1SetScale(m_ModelHandle, VGet(scale, scale, scale));

	// 右手のフレーム番号を探す
	m_RightHandFrameIndex = MV1SearchFrame(m_ModelHandle, RIGHT_HAND_FRAME);
	if (m_RightHandFrameIndex < 0)
	{
		LogFileAdd("PlayerModel.mv1 に右手フレームが見つかりませんでした。");
	}
	else
	{
		m_VacuumModelHandle = resources->LoadModel("Resource/Player/MV1/VacuumTool.mv1");
		if (m_VacuumModelHandle < 0)
		{
			LogFileAdd("VacuumTool.mv1 の読み込みに失敗しました。");
		}
	}
	m_VacuumTool.SetModelHandle(m_VacuumModelHandle);
	UpdateModelPose();
}

//*---------------------------------------------------------------------------------------
//*【?】取り付けを解除し、ResourceManagerから受け取った複製モデルを返す
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void PlayerObject::ReleaseModel()
{
	m_Animator.SetModelHandle(-1);
	m_VacuumTool.SetModelHandle(-1);
	for (int handle : m_MotionHandles)
	{
		MV1DeleteModel(handle);
	}
	m_MotionHandles.clear();
	m_RightHandFrameIndex = -1;
	if (m_VacuumModelHandle >= 0)
	{
		MV1DeleteModel(m_VacuumModelHandle);
		m_VacuumModelHandle = -1;
	}
	if (m_ModelHandle >= 0)
	{
		MV1DeleteModel(m_ModelHandle);
		m_ModelHandle = -1;
	}
}

//*---------------------------------------------------------------------------------------
//*【?】更新処理
//*
//* [引数]なし
//* [返値]なし
//*----------------------------------------------------------------------------------------
void PlayerObject::Update()
{
	Stage* stage = Stage::Active();
	if (stage == nullptr || m_DeltaTime <= 0.0f)
	{
		return;
	}
	const bool wasGrounded = m_IsGrounded;

	// 移動入力
	VECTOR input = VGet(0.0f, 0.0f, 0.0f);
	if (CheckHitKey(KEY_INPUT_W))
	{
		input.z += 1.0f;
	}
	if (CheckHitKey(KEY_INPUT_S))
	{
		input.z -= 1.0f;
	}
	if (CheckHitKey(KEY_INPUT_A))
	{
		input.x -= 1.0f;
	}
	if (CheckHitKey(KEY_INPUT_D))
	{
		input.x += 1.0f;
	}

	// 移動入力がない
	if (VSize(input) > 0.001f)
	{
		// 斜め入力は矢印が長くなるので、長さを1にそろえ、斜めだけ加速が強くなるのを防ぐ。
		input = VNorm(input);
	}

	// 移動の基準の前方向
	VECTOR forward = VGet(0.0f, 0.0f, 1.0f);

	//
	// カメラの向きに合わせる場合
	//
	if (m_IsCameraRelativeMove)
	{
		VECTOR cameraforward = m_CameraForward;

		// カメラの上下の向きは移動に使用しない
		cameraforward.y = 0.0f;

		// 正規化して前方向に
		if (VSquareSize(cameraforward) > 0.000001f)
		{
			forward = VNorm(cameraforward);
		}
	}

	// 右ベクトル
	const VECTOR right = VGet(forward.z, 0.0f, -forward.x);

	// 移動入力を合わせる
	VECTOR moveDirection = VAdd(
		VScale(forward, input.z),
		VScale(right, input.x)
	);

	const float moveScale = m_IsGrounded ? m_GroundMoveScale : 1.0f;
	if (VSquareSize(moveDirection) > 0.000001f)
	{
		moveDirection = VNorm(moveDirection);

		const float acceleration = m_Acceleration * moveScale;
		m_Velocity.x += moveDirection.x * acceleration * m_DeltaTime;
		m_Velocity.z += moveDirection.z * acceleration * m_DeltaTime;
	}

	// 摩擦力
	// 速度に1未満を掛けて減速。地上は止まりやすく、空中は勢いを残す設定。
	const float friction = m_IsGrounded ? 
		GROUNDED_FRICTION_COEFFICIENT : AIRBORNE_FRICTION_COEFFICIENT;

	// 減衰率
	const float damping = std::pow(friction, m_DeltaTime * 60.0f);
	m_Velocity.x *= damping;
	m_Velocity.z *= damping;

	// 最大速度
	float horizontalSpeed = sqrtf(
		m_Velocity.x * m_Velocity.x +
		m_Velocity.z * m_Velocity.z);

	const float maxSpeed = m_MoveMaxSpeed * moveScale;
	if (horizontalSpeed > maxSpeed)
	{
		// 速度の方向を保ち、長さだけを上限にそろえるための倍率。
		float rate = maxSpeed / horizontalSpeed;

		m_Velocity.x *= rate;
		m_Velocity.z *= rate;
	}


	// ジャンプ
	bool space = CheckHitKey(KEY_INPUT_SPACE) != 0;

	// Spaceを押した瞬間、かつ前回地面にいた場合だけジャンプ。
	const bool jumped = space && !m_OldSpace && wasGrounded;
	if (jumped)
	{
		m_Velocity.y = JUMP_POWER;

		//
		// ジャンプ時のサウンド再生
		//
		Master::mpGameManager->GetSoundManager()->PlaySE(SoundManager::SOUND_SE::SE_PLAYER_JUMP);
	}

	m_OldSpace = space;

	// トランスフォームに反映
	//mTransform.position = VAdd(mTransform.position, m_Velocity);

	m_IsGrounded = false;

	// SlimeModelの値を60fps基準で秒単位へ換算した仮値


	// 接地中も重力をかけ、床との接触を調べ続ける
	m_Velocity.y = (std::max)(
		m_Velocity.y - GRAVITY * m_DeltaTime,
		-MAX_FALL_SPEED
		);

	VECTOR position = mTransform.position;

	// 一度の移動距離が大きい場合は、小分けにして衝突を調べる
	const float travelDistance = VSize(m_Velocity) * m_DeltaTime;
	const float maxStepDistance = BODY_RADIUS * 0.5f;

	const int stepCount = (std::max)(
		1,
		static_cast<int>(
			std::ceil(travelDistance / maxStepDistance)
			)
		);

	const float stepTime = m_DeltaTime / static_cast<float>(1);

	for (int i = 0; i < 1; ++i)
	{
		position = VAdd(
			position,
			VScale(m_Velocity, stepTime)
		);

		// 今回の位置で接地しているか、改めて調べる
		m_IsGrounded = false;

		float impact = 0.0f;
		float wallDepth = 0.0f;
		VECTOR wall = VGet(0.0f, 0.0f, 0.0f);

		stage->ResolveSphere(
			position,
			m_Velocity,
			BODY_RADIUS,
			m_IsGrounded,
			impact,
			wall,
			wallDepth
		);

		if (!wasGrounded && m_IsGrounded && m_ImpactUponLandingEffectCoolDown <= 0.0f)
		{
			//
			// 着地時のサウンド再生
			//
			Master::mpGameManager->GetSoundManager()->PlaySE(SoundManager::SOUND_SE::SE_PLAYER_LAND);

			// 
			// 着地エフェクト
			//
			//int handle = Master::mpEffectManager->PlayEffect3D("ImpactUponLanding_Player");
			//Master::mpEffectManager->SetPosEffect3D(handle, position);
			//Master::mpEffectManager->SetScaleEffect3D(handle, VEC_GetScalar(1.0f));

			// 連続でエフェクトが出ないようにクールダウンを設定
			m_ImpactUponLandingEffectCoolDown = 0.5f;	
		}
	}

	m_ImpactUponLandingEffectCoolDown =
		(std::max)(0.0f, m_ImpactUponLandingEffectCoolDown - m_DeltaTime);


	// 押し戻し後の座標を、本体へ反映する
	mTransform.position = position;
	UpdateAnimation(wasGrounded, jumped);
	UpdateModelPose();
}

//*---------------------------------------------------------------------------------------
//*【?】接地状態と実際の移動速度から、モデルの向きと再生する動きを決める
//*
//* [引数]
//* wasGrounded : 移動前に接地していたか
//* jumped      : 今回の更新でジャンプ入力を受け付けたか
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void PlayerObject::UpdateAnimation(bool wasGrounded, bool jumped)
{
	if (m_ModelHandle < 0)
	{
		return;
	}
	const VECTOR horizontal = VGet(m_Velocity.x, 0.0f, m_Velocity.z);
	const bool moving = VSquareSize(horizontal) > RUN_SPEED_THRESHOLD * RUN_SPEED_THRESHOLD;
	if (moving)
	{
		SetDirection(VNorm(horizontal));
	}

	const char* nextMotion = moving ? RUN : IDLE;
	if (!m_IsGrounded)
	{
		const bool takingOff = m_Animator.IsCurrentClip(JUMP_UP) && !m_Animator.IsFinished();
		nextMotion = (jumped || takingOff) ? JUMP_UP : JUMP_LOOP;
	}
	else if (!wasGrounded || (!moving && m_Animator.IsCurrentClip(JUMP_DOWN) && !m_Animator.IsFinished()))
	{
		nextMotion = JUMP_DOWN;
	}

	m_Animator.CrossFade(nextMotion, MOTION_BLEND_SECONDS);
	m_Animator.Update(m_DeltaTime);
}

//*---------------------------------------------------------------------------------------
//*【?】吸引判定と描画が同じ姿勢を使えるよう、移動・アニメーション後にモデルを配置する
//*
//* [引数]なし
//* [返値]なし
//*----------------------------------------------------------------------------------------
void PlayerObject::UpdateModelPose()
{
	if (m_ModelHandle < 0)
	{
		return;
	}
	// 素材は -Z 向き。モデルの足元を物理判定の底に合わせる。
	const float yaw = std::atan2(-mTransform.direction.x, -mTransform.direction.z);
	MV1SetRotationXYZ(m_ModelHandle, VGet(0.0f, yaw, 0.0f));
	MV1SetPosition(m_ModelHandle, GetFootPosition());

	if (m_VacuumModelHandle >= 0)
	{
		const MATRIX handWorld = MV1GetFrameLocalWorldMatrix(m_ModelHandle, m_RightHandFrameIndex);
		MV1SetMatrix(m_VacuumModelHandle, MMult(VACUUM_GRIP_TO_HAND, handWorld));
	}
}

//*---------------------------------------------------------------------------------------
//*【?】プレイヤーと、現在の右手の姿勢に合わせた掃除機を描画する
//*
//* [引数]なし
//* [返値]なし
//*----------------------------------------------------------------------------------------
void PlayerObject::Draw()
{
	if (IS_HIDE)return;

	if (m_ModelHandle >= 0)
	{
		// プレイヤーモデルの描画
		MV1DrawModel(m_ModelHandle);

		// 捕獲ツールの描画
		if (m_VacuumModelHandle >= 0)
		{
			MV1DrawModel(m_VacuumModelHandle);
		}
		return;
	}

	const VECTOR bottom = mTransform.position;
	const VECTOR top = VAdd(bottom, VGet(0.0f, BODY_HEIGHT, 0.0f));
	//DrawCapsule3D(bottom, top, BODY_RADIUS, 32, GetColor(255, 64, 64), GetColor(255, 255, 255), true);
}


//*---------------------------------------------------------------------------------------
//*【?】シャドウ用描画処理
//*
//* [引数]なし
//* [返値]なし
//*----------------------------------------------------------------------------------------
void PlayerObject::DrawShadow()
{
	Draw();
}


//*---------------------------------------------------------------------------------------
//*【?】移動に必要なパラメータの設定
//*
//* [引数]
//* camerafoward : カメラの向き
//* dt           : デルタタイム
//* groundMoveScale : 地上での加速・水平速度上限の倍率
//* 
//* [返値]なし
//*----------------------------------------------------------------------------------------
void PlayerObject::SetMoveParameters(const VECTOR& camerafoward, float dt, float groundMoveScale)
{
	m_GroundMoveScale = groundMoveScale;
	m_CameraForward = camerafoward;
	m_DeltaTime = dt;
}

// タイトル用
void PlayerObject::UpdateTitle(float dt)
{
	m_Animator.Update(dt);
	UpdateModelPose();
}