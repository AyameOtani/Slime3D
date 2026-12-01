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
	constexpr float SPLIT_LANDING_STUN_TIME = 0.45f;
	constexpr float GRAVITY = 30.0f;
	constexpr float MAX_FALL_SPEED = 10.0f;
	constexpr float JUMP_POWER = 10.0f;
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

	bool wasGrounded = m_Runtime.isGrounded;
	const float radius = m_Runtime.radius;

	// 移動方向の決定
	if (!m_Runtime.isMoveDir)
	{
		m_Runtime.isMoveDir = true;

		mTransform.direction = VGet(
			Math::RandRange(-1.0f, 1.0f),
			0.0f,
			Math::RandRange(-1.0f, 1.0f)
		);
	}
	
	VECTOR moveDir = mTransform.direction;
	const float moveSpeed = m_pSizeDefinition->moveSpeed;
	moveDir.y = 0.0f;	// 水平成分の移動にする
	if (VSquareSize(moveDir) > 0.000001f)
	{
		moveDir = VNorm(moveDir);
	}

	VECTOR velocity = VEC_AllZero();
	velocity.x = moveDir.x * moveSpeed;
	velocity.z = moveDir.z * moveSpeed;
	velocity.y = m_Runtime.velocity.y;

	// 有効チェック
	Stage* stage = Stage::Active();
	if (stage == nullptr || deltaTime <= 0.0f)
	{
		return;
	}

	m_Runtime.isGrounded = false;

	// 接地中も重力をかけ、床との接触を調べ続ける
	velocity.y = (std::max)(
		velocity.y - GRAVITY * deltaTime,
		-MAX_FALL_SPEED
		);
	VECTOR position = mTransform.position;


	// ★★★ 5本のRay判定を追加しました。　大谷 ★★
	if (Stage* stage = Stage::Active())
	{
		const float nextX = position.x + velocity.x * deltaTime;
		const float nextZ = position.z + velocity.z * deltaTime;
		const float checkRadius = radius * SlimeRaySettings::CheckRadiusRate;
		const float minY = position.y - radius * SlimeRaySettings::FloorCheckBelow;
		const float maxY = position.y + radius * SlimeRaySettings::FloorCheckAbove;

		// 中央、前後、左右
		const float offsets[5][2] =
		{
			{ 0.0f,  0.0f },
			{ 0.0f,  1.0f },
			{ 0.0f, -1.0f },
			{-1.0f,  0.0f },
			{ 1.0f,  0.0f }
		};
		bool canMove = true;

		for (int i = 0; i < 5; ++i)
		{
			float rayX = nextX + offsets[i][0] * checkRadius;
			float rayZ = nextZ + offsets[i][1] * checkRadius;
			float floorY = 0.0f;

			//DrawLine3D(position, VGet(rayX, 0.0f, rayZ), GetColor(255, 0, 0));

			if (!stage->FindFloor(rayX, rayZ, minY, maxY, floorY))
			{
				// 端まで来たら反転
				mTransform.direction = VScale(moveDir, -1.0f);
				velocity.x = 0.0f;
				velocity.z = 0.0f;
				break;
			}
		}

		// 5本のうち1本でも床がなければ水平移動を止める
		if (!canMove)
		{
			VECTOR inVec = VGet(moveDir.x, 0.0f, moveDir.z);
			VECTOR normVec = VScale(inVec, -1.0f);
			moveDir = VEC_Reflect(inVec, normVec);

			velocity.x = 0.0f;
			velocity.z = 0.0f;
		}
	}
	// ★★★ ここまで追加しました　大谷 ★★★
	
	constexpr Game::PAINT_COLOR paintColors[] = {
	Game::PAINT_COLOR::RAINBOW,
	Game::PAINT_COLOR::RED,
	Game::PAINT_COLOR::BLUE,
	Game::PAINT_COLOR::GREEN
	};

	const bool hasPaintColor = m_Runtime.color >= 0 && m_Runtime.color < 4;
	const float brushRadius = radius;				// ブラシサイズ
	const float stampSpacing = brushRadius * 0.5f;	// 塗る感覚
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

		if (!wasGrounded && m_Runtime.isGrounded)
		{
			landingImpact = (std::max)(landingImpact, impact);
		}
		wasGrounded = m_Runtime.isGrounded;

		if (groundHit.triangleId < 0)
		{
			// 空中に出た。次に着地した場所では最初の一跡を付ける
			m_HasPaintPoint = false;
		}
		else if (hasPaintColor)
		{
			// 塗るかどうか
			const bool shouldStamp =
				!m_HasPaintPoint ||
				VSquareSize(VSub(groundHit.point, m_LastPaintPoint)) >= stampSpacing * stampSpacing;

			if (shouldStamp)
			{
				stage->ApplyPaint(groundHit, brushRadius, paintColors[m_Runtime.color]);

				// 塗った位置を記録
				m_LastPaintPoint = groundHit.point;
				m_HasPaintPoint = true;
				paintedThisFrame = true;
			}
		}
	}

	// 落下で衝撃を受けていれば、プルンさせる
	if (landingImpact > 0.0f)
	{
		m_Visual.OnLand(landingImpact);
	}

	m_Runtime.velocity = velocity;

	if (position.y <= -30.0f)
	{
		m_HasPaintPoint = false;
		position = VGet(0.0f, 30.0f, 0.0f);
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

	//
	// 一定時間ごとに色を塗る
	//
	m_PaintCooldown -= deltaTime;
	if (paintedThisFrame && m_PaintCooldown <= 0.0f)
	{
		// 
		// 色塗りエフェクト
		//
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
	m_Runtime.isMoveDir = false;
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
	if (!stage || stage->BlocksSegment(suction.nozzle, position))
	{
		return false;
	}
	// ノズルから見える低い個体でも、水平に引く経路に段差があれば吸わない。
	const VECTOR arrival = VGet(suction.nozzle.x, position.y, suction.nozzle.z);
	return position.y == suction.nozzle.y || !stage->BlocksSegment(position, arrival);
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
	m_Runtime.velocity = VGet(0, 0, 0);
	m_Runtime.isMoveDir = false;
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
		}
		m_Visual.Update(*this, dt);
		return true;
	}

	m_Runtime.state = SlimeState::Sucked;
	m_Runtime.isGrounded = false;
	m_HasPaintPoint = false;
	VECTOR toNozzle = VSub(suction.nozzle, GetPosition());
	toNozzle.y = 0.0f;
	const float distance = VSize(toNozzle);
	const float speed = VacuumTool::PULL_SPEED;
	const float arrival = isFinalPhase ? VacuumTool::CAPTURE_RADIUS : m_Runtime.radius;
	if (distance <= arrival + speed * dt)
	{
		if (isFinalPhase)
		{
			m_Runtime.state = SlimeState::Captured;
			RequestReturn();
			VacuumTool::PlayCaptureEffect(suction.nozzle, m_Runtime.radius);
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
		stage->ResolveSphere(pos, velocity, radius, grounded, impact, wall, depth);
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
		if (!launched && grounded && incoming.y <= 0.0f)
		{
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
