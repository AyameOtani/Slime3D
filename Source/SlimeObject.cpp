#include "SlimeObject.h"
#include "VacuumTool.h"
#include "Master.h"
#include "Stage.h"

using namespace Game::Slime;
using namespace Game;
using namespace Helper::DxLib_Math;
using namespace Helper;


namespace
{
	constexpr float GROUNDED_FRICTION_COEFFICIENT = 0.86f;	// 接地時の摩擦係数
	constexpr float AIRBORNE_FRICTION_COEFFICIENT = 0.985;	// 空中時の摩擦係数
	constexpr Game::PAINT_COLOR SLIME_PAINT_COLORS[] = {
		Game::PAINT_COLOR::RAINBOW, Game::PAINT_COLOR::RED, Game::PAINT_COLOR::BLUE, Game::PAINT_COLOR::GREEN
	};
	constexpr float SPLIT_LANDING_STUN_TIME = 0.45f;
	constexpr float MIN_WANDER_TURN_INTERVAL = 1.5f;
	constexpr float MAX_WANDER_TURN_INTERVAL = 3.0f;
	constexpr float GRAVITY = 30.0f;
	constexpr float MAX_FALL_SPEED = 10.0f;
	constexpr float JUMP_POWER = 20.0f;
	constexpr float JUMP_PAINT_RADIUS_SCALE = 1.41421356f; // √2倍の半径で、着地跡の面積を2倍にする
	constexpr float JUMP_SOUND_RADIUS = 30.0f;	// ジャンプ時
	constexpr float LAND_SOUND_RADIUS = 20.0f;	// 着地時
	constexpr float LAUNCHED_SOUND_RADIUS = 60.0f;	// 発射時
	constexpr float CAPTURE_SOUND_RADIUS = 20.0f;	// 捕獲時
}


// 床判定の追加　大谷
namespace SlimeRaySettings
{
	// 床判定する位置の広さ
	constexpr float CheckRadiusRate = 0.75f;

	// 床判定の下限・上限
	constexpr float FloorCheckBelow = 1.65f;
	constexpr float FloorCheckAbove = 0.25f;
}




//*---------------------------------------------------------------------------------------
//*【?】コンストラクタ
//*----------------------------------------------------------------------------------------
SlimeObject::SlimeObject()
	: Object3D()
	, m_Runtime()
	, m_pSizeDefinition(nullptr)
	, m_ReturnRequested(false)
	, m_LastPaintPoint(VEC_AllZero())
{

}

//*---------------------------------------------------------------------------------------
//*【?】デストラクタ
//*----------------------------------------------------------------------------------------
SlimeObject::~SlimeObject()
{

}

//*---------------------------------------------------------------------------------------
//*【?】サイズに応じて体と落書きの共通色を決め、個体を初期化する
//*
//* [引数]
//* definition : サイズごとの固定データ
//* splitPhase : 現在の分裂段階
//* type : スライムの種別
//* color : 子の指定色（1＝赤、2＝青、3＝緑）。0なら抽選する
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void SlimeObject::Init(const SlimeSizeDefinition* definition, const SLIME_SPLIT_PHASE splitPhase, const SlimeDef::SLIME_TYPE type, int color)
{
	m_pSizeDefinition = definition;
	m_Runtime.type = type;
	ResetShooting();
	m_Runtime.splitPhase = splitPhase;
	m_Runtime.radius = m_pSizeDefinition->radius;
	constexpr int firstChildColor = 1; // 赤
	constexpr int lastChildColor = 3;  // 緑
	if (splitPhase == SLIME_SPLIT_PHASE::PHASE_0)
	{
		color = 0; // 最大サイズは常に虹色
	}
	else if (color < firstChildColor || color > lastChildColor)
	{
		color = firstChildColor + GetRand(lastChildColor - firstChildColor);
	}
	m_Runtime.color = color;

	// 見た目の初期化
	m_Visual.Setup();
	m_Visual.Reset();

}

//*---------------------------------------------------------------------------------------
//*【?】連射を終了し、シューター型の次の射撃までの待ち時間を抽選する
//*
//* [引数] なし
//* [返値] なし
//*----------------------------------------------------------------------------------------
void SlimeObject::ResetShooting()
{
	m_ShotsRemaining = 0;
	m_ShotTimer = m_Runtime.type == SLIME_TYPE::SHOOTING
		? Math::RandRange(Shooter::MIN_COOLDOWN, Shooter::MAX_COOLDOWN) : 0.0f;
}

//*---------------------------------------------------------------------------------------
//*【?】射程内のプレイヤーに向けて立ち止まり、一定間隔でバースト射撃する
//*
//* [引数] manager : 狙い位置と弾の管理先、dt : ゲーム時間（秒）
//* [返値] true : 射撃中のため足を止める、false : 通常の移動を続ける
//*----------------------------------------------------------------------------------------
bool SlimeObject::UpdateShooting(SlimeManager& manager, float dt)
{
	m_ShotTimer -= dt;
	if (!m_Runtime.isGrounded || (m_ShotsRemaining == 0 && m_ShotTimer > 0.0f))
	{
		return false;
	}

	const auto& target = manager.GetShooterTarget();
	if (!target || VSquareSize(VSub(*target, GetPosition())) > Shooter::RANGE * Shooter::RANGE)
	{
		if (m_ShotsRemaining > 0)
		{
			ResetShooting();
		}
		else
		{
			m_ShotTimer = 0.0f; // 射程に入ったら撃てる状態で待つ。
		}
		return false;
	}

	VECTOR facing = VSub(*target, GetPosition());
	facing.y = 0.0f;
	if (VSquareSize(facing) > 0.000001f)
	{
		mTransform.direction = VNorm(facing);
	}
	m_Runtime.velocity = VEC_AllZero();
	if (m_ShotTimer > 0.0f)
	{
		return true;
	}
	if (m_ShotsRemaining == 0)
	{
		m_ShotsRemaining = Shooter::BURST_COUNT;
		m_ShotTimer = 0.0f;
	}
	manager.FirePaintShot(GetPosition(), *target, m_Runtime.radius, SLIME_PAINT_COLORS[m_Runtime.color]);
	if (--m_ShotsRemaining == 0)
	{
		ResetShooting();
	}
	else
	{
		m_ShotTimer += Shooter::SHOT_INTERVAL;
	}
	return true;
}

//*---------------------------------------------------------------------------------------
//*【?】自由行動中の歩く向きと、次に向きを選ぶまでの時間を個体ごとに決める
//*
//* [引数]
//* dt : 前フレームからの経過時間（秒）
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void SlimeObject::UpdateWanderDirection(float dt)
{
	m_Runtime.wanderTurnRemaining -= dt;
	if (m_Runtime.wanderTurnRemaining > 0.0f)
	{
		return;
	}

	const float angle = Math::RandRange(0.0f, 2.0f * DX_PI_F);
	mTransform.direction = VGet(std::cos(angle), 0.0f, std::sin(angle));
	m_Runtime.wanderTurnRemaining = Math::RandRange(MIN_WANDER_TURN_INTERVAL, MAX_WANDER_TURN_INTERVAL);
}

//*---------------------------------------------------------------------------------------
//*【?】移動先を中心とした5点に足場があるか調べる
//*
//* [引数]
//* stage : 判定するステージ
//* center : 移動先の水平座標と、移動前の中心の高さ
//* radius : 個体の半径
//*
//* [返値]
//* true : 5点すべてに足場がある
//* false : いずれかに足場がない
//*----------------------------------------------------------------------------------------
static bool HasFloorAt(const Stage& stage, const VECTOR& center, float radius)
{
	const float checkRadius = radius * SlimeRaySettings::CheckRadiusRate;
	const float minY = center.y - radius * SlimeRaySettings::FloorCheckBelow;
	const float maxY = center.y + radius * SlimeRaySettings::FloorCheckAbove;
	constexpr float offsets[][2] = {
		{ 0.0f, 0.0f }, { 0.0f, 1.0f }, { 0.0f, -1.0f },
		{-1.0f, 0.0f }, { 1.0f, 0.0f }
	};
	for (const auto& offset : offsets)
	{
		float floorY = 0.0f;
		if (!stage.FindFloor(center.x + offset[0] * checkRadius, center.z + offset[1] * checkRadius, minY, maxY, floorY))
		{
			return false;
		}
	}
	return true;
}

//*---------------------------------------------------------------------------------------
//*【?】種類に応じて歩行・踏み切り・空中移動の速度を決める
//*
//* [引数]
//* stage : 足場を調べるステージ
//* dt : このフレームのゲーム時間（秒）
//* velocity : 移動に使用する速度の出力先
//*
//* [返値]
//* true : 速度を決定し、このフレームの地形判定を行う
//* false : ジャンプ型が地上で次の踏み切りを待っている
//*----------------------------------------------------------------------------------------
bool SlimeObject::PrepareFreeMovement(const Stage& stage, float dt, VECTOR& velocity)
{
	const bool jumpType = m_Runtime.type == SLIME_TYPE::JUMP;
	if (jumpType && !m_Runtime.isGrounded)
	{
		velocity = m_Runtime.velocity; // 空中では踏み切ったときの水平速度を保つ。
		return true;
	}

	UpdateWanderDirection(dt);
	const float speed = m_pSizeDefinition->moveSpeed;
	float lookAheadTime = dt;
	float verticalSpeed = m_Runtime.velocity.y;

	// ジャンプタイプのスライム処理
	if (jumpType)
	{
		m_Runtime.actionElapsed += dt;
		if (m_Runtime.actionElapsed < m_pSizeDefinition->jumpInterval)
		{
			return false;
		}
		m_Runtime.actionElapsed = 0.0f;
		m_Runtime.isGrounded = false;
		verticalSpeed = JUMP_POWER;

		//
		// ジャンプ時のサウンド再生
		//
		Master::mpGameManager->GetSoundManager()->PlaySE3D(
			SoundManager::SOUND_SE::SE_SLIME_JUMP, mTransform.position, JUMP_SOUND_RADIUS);


		// 着地先の予測にも実際の落下速度上限を使う。上限に達した後は等速で降りる。
		constexpr float riseTime = JUMP_POWER / GRAVITY;
		constexpr float peakHeight = 0.5f * JUMP_POWER * riseTime;
		constexpr float acceleratingFallTime = (std::min)(JUMP_POWER, MAX_FALL_SPEED) / GRAVITY;
		constexpr float remainingHeight = peakHeight - 0.5f * GRAVITY * acceleratingFallTime * acceleratingFallTime;
		lookAheadTime = riseTime + acceleratingFallTime + remainingHeight / MAX_FALL_SPEED;
	}

	VECTOR direction = VGet(mTransform.direction.x, 0.0f, mTransform.direction.z);
	if (VSquareSize(direction) > 0.000001f)
	{
		direction = VNorm(direction);
	}
	velocity = VScale(direction, speed);
	const VECTOR travel = VScale(velocity, lookAheadTime);
	if (!HasFloorAt(stage, VAdd(GetPosition(), travel), m_Runtime.radius))
	{
		mTransform.direction = VScale(direction, -1.0f);
		velocity = VEC_AllZero();
		// 着地先が端なら逆向きに跳び、両方向とも足場がなければその場で跳ぶ。
		if (jumpType && HasFloorAt(stage, VSub(GetPosition(), travel), m_Runtime.radius))
		{
			velocity = VScale(mTransform.direction, speed);
		}
	}
	velocity.y = verticalSpeed;
	return true;
}

//*---------------------------------------------------------------------------------------
//*【?】通常型の移動跡、またはジャンプ型の着地跡を接地面に塗る
//*
//* [引数]
//* stage : 塗装するステージ
//* hit : スライムが触れた床の情報
//* landed : この移動で空中から着地したか
//*
//* [返値]
//* true : この接地点に落書きをした
//* false : 塗装できる面がない、または新しい跡が不要
//*----------------------------------------------------------------------------------------
bool SlimeObject::TryPaintGround(Stage& stage, const Game::SurfaceHit& hit, bool landed)
{
	if (m_Runtime.type == SLIME_TYPE::SHOOTING)
	{
		return false; // シューター型は弾の着弾地点だけを塗る。
	}
	if (hit.triangleId < 0)
	{
		m_HasPaintPoint = false;
		return false;
	}
	if (m_Runtime.color < 0 || m_Runtime.color >= static_cast<int>(std::size(SLIME_PAINT_COLORS)))
	{
		return false;
	}

	float brushRadius = m_Runtime.radius;
	if (m_Runtime.type == SLIME_TYPE::JUMP)
	{
		if (!landed)
		{
			return false;
		}
		brushRadius *= JUMP_PAINT_RADIUS_SCALE;
	}
	else
	{
		const float spacing = brushRadius * 0.5f;
		if (m_HasPaintPoint && VSquareSize(VSub(hit.point, m_LastPaintPoint)) < spacing * spacing)
		{
			return false;
		}
	}
	stage.ApplyPaint(hit, brushRadius, SLIME_PAINT_COLORS[m_Runtime.color]);
	m_LastPaintPoint = hit.point;
	m_HasPaintPoint = true;
	return true;
}

//*---------------------------------------------------------------------------------------
//*【?】塗装した個体の大きさと色に合わせて泡を再生する
//*
//* [引数]
//* position : 泡を出すワールド座標
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void SlimeObject::PlayPaintEffect(const VECTOR& position)
{
	int handle = Master::mpEffectManager->PlayEffect3D("Bubble");
	Master::mpEffectManager->SetPosEffect3D(handle, position);
	Master::mpEffectManager->SetScaleEffect3D(handle, VEC_GetScalar(m_Runtime.radius * 2.5f));
	float r = 0, g = 0, b = 0;
	if (m_Runtime.color == 0)
	{
		r = 255;
	}
	else if (m_Runtime.color == 1)
	{
		r = 255;
	}
	else if (m_Runtime.color == 2)
	{
		b = 255;
	}
	else if (m_Runtime.color == 3)
	{
		g = 255;
	}
	Master::mpEffectManager->SetColorEffect3D(handle, r, g, b, 255);
	m_PaintCooldown = 0.1f;
}

//*---------------------------------------------------------------------------------------
//*【?】吸引・射出などの状態を更新し、自由に動けるときは移動と塗装を行う
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void SlimeObject::Update()
{
	float deltaTime = Master::mpGameManager->GetTimeManager()->get_DeltaTime();

	auto* slimes = Master::mpGameManager->GetSlimeManager();

	//**********************************************************************
	// 
	// 吸引中の処理を行う
	// 吸引中なら、通常の移動処理や、重力は反映させずreturn する
	// 
	//**********************************************************************
	if (UpdateVacuum(slimes->GetSuction(), deltaTime))
	{
		return;
	}


	//**********************************************************************
	// 
	// ↓通常移動の処理↓
	// 
	//**********************************************************************

	Stage* stage = Stage::Active();
	if (stage == nullptr || deltaTime <= 0.0f)
	{
		return;
	}

	m_PaintCooldown -= deltaTime;
	VECTOR velocity{};
	const bool shooting = m_Runtime.type == SLIME_TYPE::SHOOTING && UpdateShooting(*slimes, deltaTime);
	if (shooting || !PrepareFreeMovement(*stage, deltaTime, velocity))
	{
		m_Visual.Update(*this, deltaTime);
		return;
	}
	const bool jumpType = m_Runtime.type == SLIME_TYPE::JUMP;
	const VECTOR horizontalVelocity = VGet(velocity.x, 0.0f, velocity.z);
	bool wasGrounded = m_Runtime.isGrounded;
	const float radius = m_Runtime.radius;

	// 接地中も重力をかけ、床との接触を調べ続ける
	velocity.y = (std::max)(
		velocity.y - GRAVITY * deltaTime,
		-MAX_FALL_SPEED
		);
	VECTOR position = mTransform.position;


	bool paintedThisFrame = false;	// 色を塗ったか

	// 一度の移動距離が大きい場合は、小分けにして衝突を調べる
	const float travelDistance = VSize(velocity) * deltaTime;
	const float maxStepDistance = radius * 0.5f;

	const int stepCount = (std::max)(
		1,
		static_cast<int>(
			std::ceil(travelDistance / maxStepDistance)
			)
		);

	const float stepTime = deltaTime / static_cast<float>(stepCount);
	
	// 落下衝撃
	float landingImpact = 0.0f;

	for (int i = 0; i < stepCount; ++i)
	{
		position = VAdd(
			position,
			VScale(velocity, stepTime)
		);

		const float incomingY = velocity.y;
		// 今回の位置で接地しているか、改めて調べる
		m_Runtime.isGrounded = false;

		float impact = 0.0f;
		float wallDepth = 0.0f;
		VECTOR wall = VGet(0.0f, 0.0f, 0.0f);

		// 格納先
		Game::SurfaceHit groundHit{};

		stage->ResolveSphere(
			position,
			velocity,
			radius,
			m_Runtime.isGrounded,
			impact,
			wall,
			wallDepth,
			&groundHit
		);

		// 壁へ進んだときだけ反転する。ジャンプ型は壁際に降りて次の跳躍で離れる。
		if (wallDepth > 0.0f && VDot(horizontalVelocity, wall) > 0.0f)
		{
			mTransform.direction = VScale(VNorm(horizontalVelocity), -1.0f);
			velocity.x = 0.0f;
			velocity.z = 0.0f;
		}
		if (jumpType)
		{
			// 踏み切り直後の微小な床接触や壁の縁を着地として扱わない。
			m_Runtime.isGrounded = groundHit.triangleId >= 0 && (incomingY <= 0.0f || impact > 0.0f);
		}

		const bool landed = !wasGrounded && m_Runtime.isGrounded;
		if (landed)
		{
			landingImpact = (std::max)(landingImpact, impact);
		}
		wasGrounded = m_Runtime.isGrounded;
		if (TryPaintGround(*stage, groundHit, landed))
		{
			paintedThisFrame = true;
		}
		if (jumpType && m_Runtime.isGrounded)
		{
			velocity = VEC_AllZero();
			break;
		}
	}

	// 落下で衝撃を受けていれば、プルンさせる
	if (landingImpact > 0.0f)
	{
		m_Visual.OnLand(landingImpact);

		//
		// 着地時のサウンド再生
		//
		Master::mpGameManager->GetSoundManager()->PlaySE3D(
			SoundManager::SOUND_SE::SE_SLIME_LAND, mTransform.position, LAND_SOUND_RADIUS);

	}

	m_Runtime.velocity = velocity;

	if (position.y <= -30.0f)
	{
		m_HasPaintPoint = false;
		position = VGet(0.0f, 30.0f, 0.0f);
		if (jumpType)
		{
			ResumeWalking(); // 場外へ飛んだ速度を消し、復帰地点の真下に着地する。
		}
	}

	// 押し戻し後の座標を、本体へ反映する
	mTransform.position = position;

	// 接地中に、見た目へ渡す床の法線を取得する。
	if (m_Runtime.isGrounded)
	{
		const float radius = m_Runtime.radius;
		constexpr float FLOOR_MARGIN = 0.02f;

		float floorY = 0.0f;
		VECTOR floorNormal = VGet(0.0f, 1.0f, 0.0f);

		const bool found = stage->FindFloor(
			position.x,
			position.z,
			position.y - radius * 2.0f - FLOOR_MARGIN,
			position.y - radius + FLOOR_MARGIN,
			floorY,
			&floorNormal);

		if (found)
		{
			m_Runtime.groundNormal = VNorm(floorNormal);
		}
	}

	if (paintedThisFrame && m_PaintCooldown <= 0.0f)
	{
		PlayPaintEffect(position);
	}

	// 見た目更新
	m_Visual.Update(*this, deltaTime);

	//
	//if (elapsed >= 3.0f)
	//{
	//	int handle = Master::mpEffectManager->PlayEffect3D("SlimeExplosion");
	//	Master::mpEffectManager->SetPosEffect3D(handle, position);

	//	m_ReturnRequested = true;

	//	SlimeDef::SlimeSpawnParams spawn;
	//	spawn.position = position;
	//	spawn.type = SlimeDef::SLIME_TYPE::NORMAL;
	//	
	//	SLIME_SPLIT_PHASE newPhase = m_Runtime.splitPhase;
	//	if (newPhase == SLIME_SPLIT_PHASE::PHASE_0)newPhase = SLIME_SPLIT_PHASE::PHASE_1;
	//	else if (newPhase == SLIME_SPLIT_PHASE::PHASE_1)newPhase = SLIME_SPLIT_PHASE::PHASE_2;
	//	else if (newPhase == SLIME_SPLIT_PHASE::PHASE_2)newPhase = SLIME_SPLIT_PHASE::PHASE_3;
	//	else if (newPhase == SLIME_SPLIT_PHASE::PHASE_3)newPhase = SLIME_SPLIT_PHASE::PHASE_0;

	//	spawn.splitPhase = newPhase;
	//	spawn.color = INT_CAST(Helper::Math::RandRange(0, 4));
	//	Master::mpGameManager->GetSlimeManager()->SpawnSlime(spawn);

	//	elapsed = 0.0f;
	//	return;
	//}
	//elapsed += deltaTime;
}

//*---------------------------------------------------------------------------------------
//*【?】描画処理
//*
//* [引数]なし
//* [返値]なし
//*----------------------------------------------------------------------------------------
void SlimeObject::Draw()
{
	VECTOR crntPos = mTransform.position;
	//DrawSphere3D(crntPos, m_Runtime.radius, 32, GetColor(255, 128, 128), GetColor(255, 255, 255), true);

	m_Visual.Draw(*this);
}


//*---------------------------------------------------------------------------------------
//*【?】シャドウ用描画処理
//*
//* [引数]なし
//* [返値]なし
//*----------------------------------------------------------------------------------------
void SlimeObject::DrawShadow()
{
	m_Visual.DrawShadow();
}



//*---------------------------------------------------------------------------------------
//*【?】見た目情報の更新
//*
//* [引数]なし
//* [返値]なし
//*----------------------------------------------------------------------------------------
void SlimeObject::RefreshVisual()
{
	m_Visual.RefreshMesh(*this);
}

//*---------------------------------------------------------------------------------------
//*【?】プールから再利用する個体の移動・吸引・塗装・見た目の状態を初期化する
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void SlimeObject::ResetForReuse()
{
	// トランスフォームリセット
	mTransform.Reset();	

	// 状態リセット
	m_Runtime.velocity = VEC_AllZero();
	m_Runtime.radius = 0.0f;
	m_Runtime.mergeCooldown = 0.0f;
	m_Runtime.isGrounded = false;
	m_Runtime.type = SLIME_TYPE::NORMAL;
	m_Runtime.splitPhase = SLIME_SPLIT_PHASE::PHASE_0;
	m_Runtime.wanderTurnRemaining = 0.0f;
	m_Runtime.state = SlimeDef::SlimeState::Free;
	m_Runtime.groundNormal = VGet(0, 1, 0);
	m_Runtime.actionElapsed = 0.0f;
	m_StunTime = 0.0f;
	m_SplitNormal = VGet(0, 0, 0);
	m_PaintCooldown = 0.0f;


	// 見た目リセット
	m_Visual.Reset();

	m_HasPaintPoint = false;
	m_ReturnRequested = false;
}

//*---------------------------------------------------------------------------------------
//*【?】プールへの返却をリクエスト
//*
//* [引数]なし
//* [返値]なし
//*----------------------------------------------------------------------------------------
void SlimeObject::RequestReturn()
{
	m_ReturnRequested = true;
	SetActive(false);
}


//*---------------------------------------------------------------------------------------
//*【?】表情の設定
//*
//* [引数]
//* face : 表情番号
//* 
//* [返値]なし
//*---------------------------------------------------------------------------------------
void SlimeObject::SetFace(int face)
{
	m_Visual.SetFace(face);
}


//*---------------------------------------------------------------------------------------
//*【?】個体の状態、吸引範囲、地形の遮蔽から引き寄せられるかを判定する
//*
//* [引数]
//* suction : このフレームの吸引情報
//*
//* [返値]
//* true : 引き寄せ可能
//* false : 引き寄せ不可
//*----------------------------------------------------------------------------------------
bool SlimeObject::CanPull(const Game::SuctionInput& suction) const
{
	const auto state = m_Runtime.state;
	if (state != SlimeState::Free && state != SlimeState::Sucked && state != SlimeState::Stunned)
	{
		return false;
	}
	const VECTOR position = GetPosition();
	if (!VacuumTool::IsInRange(suction, position, m_Runtime.radius))
	{
		return false;
	}
	const Stage* stage = Stage::Active();
	return stage && !stage->BlocksSegment(suction.nozzle, position);
}

//*---------------------------------------------------------------------------------------
//*【?】吸引や飛行で使った速度と硬直時間をリセットし、通常移動に戻す
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void SlimeObject::ResumeWalking()
{
	m_Runtime.state = SlimeState::Free;
	ResetShooting();
	m_Runtime.velocity = VGet(0, 0, 0);
	m_Runtime.wanderTurnRemaining = 0.0f;
	m_Runtime.actionElapsed = 0.0f;
	m_Runtime.isGrounded = false;
	m_HasPaintPoint = false;
	m_StunTime = 0.0f;
}

//*---------------------------------------------------------------------------------------
//*【?】衝突によって、現在の段階からさらに分裂できるかを判定する
//*
//* [引数]
//* なし
//*
//* [返値]
//* true : 有効な個体で、次の分裂段階がある
//* false : 最小・分裂待ち・捕獲済み、または無効な個体
//*----------------------------------------------------------------------------------------
bool SlimeObject::CanSplitOnImpact() const
{
	return IsActive() && m_Runtime.splitPhase != SLIME_SPLIT_PHASE::PHASE_3
		&& m_Runtime.state != SlimeState::SplitPending && m_Runtime.state != SlimeState::Captured;
}

//*---------------------------------------------------------------------------------------
//*【?】子が飛び散る方向を記録し、このフレームの分裂処理を待つ
//*
//* [引数]
//* away : 衝突相手から離れる単位ベクトル
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void SlimeObject::BeginSplit(const VECTOR& away)
{
	m_SplitNormal = away;
	m_Runtime.state = SlimeState::SplitPending;
}

//*---------------------------------------------------------------------------------------
//*【?】分裂した子スライムに初速を与え、飛散状態にする
//*
//* [引数]
//* velocity : 飛び散る方向と速さを表す初速度
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void SlimeObject::BeginScatter(VECTOR velocity)
{
	m_Runtime.state = SlimeState::Scattered;
	m_Runtime.velocity = velocity;
	m_Runtime.isGrounded = false;
	m_HasPaintPoint = false;
}

//*---------------------------------------------------------------------------------------
//*【?】保持中のスライムを、地形との衝突を考慮してノズルの先端に配置する
//*
//* [引数]
//* suction : ノズルの付け根・先端の座標と向き
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void SlimeObject::FollowNozzle(const Game::SuctionInput& suction)
{
	const float radius = m_Runtime.radius;
	const VECTOR target = VAdd(suction.nozzle, VScale(suction.forward, radius));
	VECTOR pos = suction.grip;
	const VECTOR offset = VSub(target, pos);
	const int steps = (std::max)(1, static_cast<int>(std::ceil(VSize(offset) / (radius * 0.5f))));
	const VECTOR step = VScale(offset, 1.0f / steps);
	Stage* stage = Stage::Active();
	if (!stage)
	{
		return;
	}
	for (int i = 0; i < steps; ++i)
	{
		pos = VAdd(pos, step);
		VECTOR velocity = step, wall{};
		float impact = 0.0f, depth = 0.0f;
		bool grounded = false;
		stage->ResolveSphere(pos, velocity, radius, grounded, impact, wall, depth);
		if (depth > 0.0f)
		{
			break;
		}
	}
	SetPosition(pos);
}

//*---------------------------------------------------------------------------------------
//*【?】吸引・保持・射出・捕獲など、状態に応じた個体の処理を行う
//*
//* [引数]
//* suction : このフレームの吸引・射出入力とノズルの姿勢
//* dt : 前フレームからの経過時間（秒）
//*
//* [返値]
//* true : このフレームの通常移動をスキップする
//* false : 続けて通常移動を行う
//*----------------------------------------------------------------------------------------
bool SlimeObject::UpdateVacuum(const Game::SuctionInput& suction, float dt)
{
	auto* manager = Master::mpGameManager->GetSlimeManager();
	switch (m_Runtime.state)
	{
	case SlimeState::Held:
		FollowNozzle(suction);
		if (suction.firePressed)
		{
			manager->ReleaseNozzle(this);
			m_Runtime.state = SlimeState::Launched;
			m_Runtime.velocity = suction.launchVelocity;
			VacuumTool::PlayLaunchEffect(suction);

			//
			// スライム発射時のサウンド再生
			//
			Master::mpGameManager->GetSoundManager()->PlaySE3D(
				SoundManager::SOUND_SE::SE_VACUUM_LAUNCH, mTransform.position, LAUNCHED_SOUND_RADIUS);


			UpdateFlight(dt);
		}
		else
		{
			m_Visual.Update(*this, dt);
		}
		return true;
	case SlimeState::Launched:
	case SlimeState::Scattered:
		UpdateFlight(dt);
		return true;
	case SlimeState::SplitPending:
	case SlimeState::Captured:
		return true;
	default:
		break;
	}

	const bool isFinalPhase = m_Runtime.splitPhase == SLIME_SPLIT_PHASE::PHASE_3;
	const bool pull = isFinalPhase ? CanPull(suction) : manager->OwnsNozzle(this);
	if (!pull)
	{
		if (m_Runtime.state == SlimeState::Sucked)
		{
			ResumeWalking();
		}
		if (m_Runtime.state != SlimeState::Stunned)
		{
			return false; // 既存の通常歩行へ
		}
		m_StunTime -= dt;
		if (m_StunTime <= 0.0f)
		{
			ResumeWalking();
			m_Runtime.isGrounded = true; // 飛散後は着地済みの位置で硬直していた。
		}
		m_Visual.Update(*this, dt);
		return true;
	}

	m_Runtime.state = SlimeState::Sucked;
	m_Runtime.isGrounded = false;
	m_HasPaintPoint = false;
	const VECTOR toNozzle = VSub(suction.nozzle, GetPosition());
	const float distance = VSize(toNozzle);
	const float speed = suction.settings.pullSpeed;
	const float arrival = isFinalPhase ? VacuumTool::CAPTURE_RADIUS : m_Runtime.radius;
	if (distance <= arrival + speed * dt)
	{
		if (isFinalPhase)
		{
			m_Runtime.state = SlimeState::Captured;
			RequestReturn();
			VacuumTool::PlayCaptureEffect(suction.nozzle, m_Runtime.radius);

			//
			// スライム捕獲時のサウンド再生
			//
			Master::mpGameManager->GetSoundManager()->PlaySE3D(
				SoundManager::SOUND_SE::SE_VACUUM_CAPTURE,
				suction.nozzle,
				CAPTURE_SOUND_RADIUS
			);
		}
		else
		{
			m_Runtime.state = SlimeState::Held;
			m_Runtime.velocity = VGet(0, 0, 0);
			FollowNozzle(suction);
			m_Visual.Update(*this, dt);
		}
		return true;
	}

	m_Runtime.velocity = VScale(toNozzle, speed / distance);
	SetPosition(VAdd(GetPosition(), VScale(m_Runtime.velocity, dt)));
	m_Visual.Update(*this, dt);
	return true;
}

//*---------------------------------------------------------------------------------------
//*【?】射出・飛散中の個体を移動させ、スライムや壁への衝突と着地を処理する
//*
//* [引数]
//* dt : 前フレームからの経過時間（秒）
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void SlimeObject::UpdateFlight(float dt)
{
	Stage* stage = Stage::Active();
	if (!stage || dt <= 0.0f)
	{
		return;
	}

	VECTOR pos = GetPosition();
	VECTOR& velocity = m_Runtime.velocity;
	const float radius = m_Runtime.radius;
	const bool launched = m_Runtime.state == SlimeState::Launched;
	const float gravity = launched ? 0.0f : GRAVITY;
	const float maxTravel = (VSize(velocity) + gravity * dt) * dt;
	const int count = (std::max)(1, static_cast<int>(std::ceil(maxTravel / (radius * 0.5f))));
	const float time = dt / count;
	for (int i = 0; i < count; ++i)
	{
		velocity.y -= gravity * time;
		const VECTOR incoming = velocity;
		const VECTOR stepStart = pos;
		pos = VAdd(pos, VScale(velocity, time));
		bool grounded = false;
		float impact = 0.0f, depth = 0.0f;
		VECTOR wall{};
		Game::SurfaceHit groundHit{};
		const bool paintOnLanding = !launched && m_Runtime.type == SLIME_TYPE::JUMP;
		stage->ResolveSphere(pos, velocity, radius, grounded, impact, wall, depth, paintOnLanding ? &groundHit : nullptr);
		SetPosition(pos);
		const float wallSpeed = VDot(incoming, wall);
		const bool hitWall = depth > 0.0f && wallSpeed > 0.0f;
		if (launched)
		{
			velocity = incoming; // 床の押し戻しで射出速度を変えない。
			VECTOR sweepEnd = pos;
			if (hitWall)
			{
				// 壁に達する時点で線分を切り、壁の手前にいる個体だけを調べる。
				const float timeToWall = (std::max)(0.0f, time - depth / wallSpeed);
				sweepEnd = VAdd(stepStart, VScale(incoming, timeToWall));
			}
			auto* manager = Master::mpGameManager->GetSlimeManager();
			if (manager->TrySplitOnSlimeHit(*this, stepStart, sweepEnd, *stage))
			{
				break;
			}
			if (hitWall)
			{
				manager->QueueSplit(*this, VScale(wall, -1.0f));
				break;
			}
		}
		else if (hitWall)
		{
			// 飛び散った子は壁に沿って滑る。
			velocity = VSub(velocity, VScale(wall, VDot(velocity, wall)));
		}
		if (!launched && grounded && incoming.y <= 0.0f && (!paintOnLanding || groundHit.triangleId >= 0))
		{
			if (paintOnLanding && TryPaintGround(*stage, groundHit, true))
			{
				PlayPaintEffect(pos);
			}
			ResumeWalking();
			m_Runtime.isGrounded = true;
			m_Runtime.state = SlimeState::Stunned;
			m_StunTime = SPLIT_LANDING_STUN_TIME;
			m_Visual.OnLand(impact);
			break;
		}
		if (pos.y < -30.0f || (launched && !stage->OverlapsHorizontalBounds(pos, radius)))
		{
			SetPosition(VGet(0, 30, 0)); // 通常移動と同じ場外復帰位置
			ResumeWalking();
			break;
		}
	}
	m_Visual.Update(*this, dt);
}
