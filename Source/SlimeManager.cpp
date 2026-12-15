#include "SlimeManager.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include "Stage.h"
#include "PlayerObject.h"
#include "Master.h"
#include "Scene.h"
#include "ObjectManager.h"

using namespace Game::Slime;

namespace
{
    constexpr float SPLIT_OUTWARD_SPEED = 4.0f;
    constexpr float SPLIT_UP_SPEED = 4.0f;
    constexpr float SPLIT_SIDE_SPEED = 3.0f;
    constexpr float SPLIT_SOUND_RADIUS = 60.0f;
    constexpr float SHOT_SOUND_RADIUS = 60.0f;

    //*---------------------------------------------------------------------------------------
    //*【?】スライム1匹を最小サイズまで分裂させたときの匹数を求める
    //*
    //* [引数] phase : 現在の分裂段階
    //* [返値] 最小サイズに換算した匹数（PHASE_0 から順に 8、4、2、1）
    //*----------------------------------------------------------------------------------------
    constexpr int GetCaptureValue(SLIME_SPLIT_PHASE phase)
    {
        const int remainingSplits = INT_CAST(SLIME_SPLIT_PHASE::PHASE_3) - INT_CAST(phase);
        return 1 << remainingSplits; // 1段階ごとに2匹に分裂する
    }
}

//*---------------------------------------------------------------------------------------
//*【?】コンストラクタ
//*----------------------------------------------------------------------------------------
SlimeManager::SlimeManager()
    : m_pSlimePool()
    , m_SlimeDefinition()
    , m_Suction()
    , m_CapturedCount(0)
{

}

//*---------------------------------------------------------------------------------------
//*【?】デストラクタ
//*----------------------------------------------------------------------------------------
SlimeManager::~SlimeManager()
{

}

//*---------------------------------------------------------------------------------------
//*【?】初期化処理
//*
//* [引数] なし
//*
//* [返値]
//* true : 成功
//* false : 失敗
//*----------------------------------------------------------------------------------------
bool SlimeManager::Setup()
{
    // 二重にセットアップしない
    if (m_pSlimePool)
    {
        return true;
    }

    //
    // スライムの固定定義データ
    //
    m_SlimeDefinition[UINT_CAST(SLIME_TYPE::NORMAL)] =
    {
        // NORMAL
        {
            // 1.半径 2.移動速度 3.合体時間
             
            // 未分裂状態
            { 1.8f, 3.0f, 10.0f },
            
            // １段階目
            { 1.5f, 4.0f, 7.0f },
            
            // ２段階目
            { 1.0f, 5.0f, 7.0f },
            
            // ３段階目
            { 0.5f, 7.0f, 6.0f },
        },
    };

    auto& shooter = m_SlimeDefinition[UINT_CAST(SLIME_TYPE::SHOOTING)];
    shooter = m_SlimeDefinition[UINT_CAST(SLIME_TYPE::NORMAL)];
    for (auto& size : shooter.sizes)
    {
        size.moveSpeed *= Shooter::MOVE_SPEED_SCALE;
    }

    // 半径・移動速度・合体時間は通常型と共通。着地後の待ち時間を分裂段階ごとに設定する。
    auto& jump = m_SlimeDefinition[UINT_CAST(SLIME_TYPE::JUMP)];
    jump = m_SlimeDefinition[UINT_CAST(SLIME_TYPE::NORMAL)];
    jump.sizes[UINT_CAST(SLIME_SPLIT_PHASE::PHASE_0)].jumpInterval = 1.5f;
    jump.sizes[UINT_CAST(SLIME_SPLIT_PHASE::PHASE_1)].jumpInterval = 1.1f;
    jump.sizes[UINT_CAST(SLIME_SPLIT_PHASE::PHASE_2)].jumpInterval = 0.75f;
    jump.sizes[UINT_CAST(SLIME_SPLIT_PHASE::PHASE_3)].jumpInterval = 0.45f;

    //////////////////////////////////////////////////////////////////////////////////////////
    //
    // スライムプールのセットアップ
    // 
    //////////////////////////////////////////////////////////////////////////////////////////
    m_pSlimePool = std::make_unique<ObjectPool<SlimeObject>>(
        // 取得時に実行 ******************************************************************************************
        [&](SlimeObject* obj) 
        {
            // 状態の初期化
            obj->ResetForReuse();       

            obj->SetDeleteFlag(false);
            obj->SetActive(true);
        },
        // 返却時に実行 ******************************************************************************************
        [](SlimeObject* obj)
        {
            obj->SetActive(false);
        },
        // 生成時に実行 ******************************************************************************************
        [&]()->SlimeObject*
        {
            SlimeObject* obj = new SlimeObject();
            obj->SetActive(false);
            obj->SetIsWriteShadow(true);
            return obj;
        },
        SLIME_POOL_DEFAULT_CAPACITY,    // 初期生成数
        SLIME_POOL_CAPACITY             // 最大生成数
    );

    m_SpawnedSlimes.clear();

	return true;
}

//*---------------------------------------------------------------------------------------
//*【?】スライムのプールと管理中の個体・分裂予約への参照をクリアする
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void SlimeManager::Finalize()
{
    m_ShooterTarget.reset();
    m_PaintShots.clear();
    m_NozzleSlime = nullptr;
    m_PendingSplits.clear();
    // プールの開放
    if (m_pSlimePool)
    {
        m_pSlimePool->clear();
    }
    m_SpawnedSlimes.clear();
    m_RemainingCaptureCount = 0;
}

//*---------------------------------------------------------------------------------------
//*【?】返却を要求した個体をプールに戻し、捕獲された個体を集計する
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void SlimeManager::ProcessReturnRequests()
{
    // プールが生成されているか
    if (!m_pSlimePool)
    {
        return;
    }

    //Master::mpDebugger->BeginDebugWindow(u8"スライムプール",0);
    //Master::mpDebugger->DG_BulletTextValue(u8"現在出現しているスライム数：", INT_CAST(m_SpawnedSlimes.size()));
    //Master::mpDebugger->DG_BulletTextValue(u8"現在のプール内の生成数：", INT_CAST(m_pSlimePool->get_CrntCreateNum()));
    //Master::mpDebugger->DG_BulletTextValue(u8"捕獲数：", m_CapturedCount);
    //Master::mpDebugger->EndDebugWindow();


    //
    // プールへの返却フラグの確認
    //
    for (auto it = m_SpawnedSlimes.begin();
        it != m_SpawnedSlimes.end();)
    {
        SlimeObject* obj = *it;

        // フラグが立ってないなら、次へ
        if (!obj->IsReturnRequested())
        {
            ++it;
            continue;
        }

        // 捕獲状態なら、捕獲カウントを追加
        ReleaseNozzle(obj);
        const auto& runtime = obj->GetRuntime();
        m_RemainingCaptureCount -= GetCaptureValue(runtime.splitPhase);
        if (runtime.state == SlimeDef::SlimeState::Captured)
        {
            m_CapturedCount++;
        }

        // プールへ返却する
        m_pSlimePool->release(obj);

        // 配列からも削除
        it = m_SpawnedSlimes.erase(it);
    }
}

//*---------------------------------------------------------------------------------------
//*【?】プールから個体を取得し、指定された条件で出現させる
//*
//* [引数]
//* spawnParams : スライムの種類・分裂段階・色・出現位置・向き
//*
//* [返値]
//* true : 個体を出現させた
//* false : 出現条件が無効、またはプールから個体を取得できなかった
//*----------------------------------------------------------------------------------------
bool SlimeManager::SpawnSlime(const SlimeDef::SlimeSpawnParams& spawnParams)
{
    // プールが生成されているか
    if (!m_pSlimePool)
    {
        Helper::Debug::ErrorMessage(L"スライムプールが生成されていませんです", L"SlimeManager::SpawnSlime");
        return false;
    }

    const auto typeIndex = UINT_CAST(spawnParams.type);
    const auto phaseIndex = UINT_CAST(spawnParams.splitPhase);
    
    // 存在するスライムか
    if (typeIndex >= UINT_CAST(SLIME_TYPE::NUM) ||
        phaseIndex >= UINT_CAST(SLIME_SPLIT_PHASE::NUM))
    {
        Helper::Debug::ErrorMessage(L"存在しないスライムです", L"SlimeManager::SpawnSlime");
        return false;
    }

    // プールからスライムオブジェクトを取得する
    SlimeObject* obj = m_pSlimePool->get();

    // 取得できなかった
    if (!obj)
    {
        Helper::Debug::ErrorMessage(L"スライムのインスタンスが取得できませんでした",L"SlimeManager::SpawnSlime");
        return false;
    }

    InitializeSpawn(obj, spawnParams);
    m_SpawnedSlimes.push_back(obj);

    // 通常の出現時だけ加算する。分裂では親と子2匹の換算数が等しい。
    m_RemainingCaptureCount += GetCaptureValue(spawnParams.splitPhase);

    return true;
}


//*---------------------------------------------------------------------------------------
//*【?】通常出現と分裂で共通の個体データと見た目を設定し、有効化する
//*
//* [引数]
//* obj : 初期化する個体
//* spawn : サイズ・位置・向きなどの出現条件
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void SlimeManager::InitializeSpawn(SlimeObject* obj, const SlimeSpawnParams& spawn)
{
    const auto& def = m_SlimeDefinition[UINT_CAST(spawn.type)].sizes[UINT_CAST(spawn.splitPhase)];
    obj->Init(&def, spawn.splitPhase, spawn.type, spawn.color);
    obj->SetPosition(spawn.position);
    obj->SetDirection(spawn.direction);
    obj->RefreshVisual();
    obj->SetActive(true);
}

//*---------------------------------------------------------------------------------------
//*【?】フレームの吸引情報を更新し、ノズルで保持する候補を1体選ぶ
//*
//* [引数]
//* suction : ノズルの遮蔽を判定済みの吸引・射出入力とノズルの姿勢
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void SlimeManager::SetSuction(const Game::SuctionInput& suction)
{
    m_Suction = suction;
    if (m_NozzleSlime && m_NozzleSlime->IsActive())
    {
        if (m_NozzleSlime->GetRuntime().state == SlimeState::Held ||
            (!suction.omnidirectional && m_NozzleSlime->CanPull(m_Suction)))
        {
            return;
        }
    }

    m_NozzleSlime = nullptr;
    if (!m_Suction.active || suction.omnidirectional)
    {
        return;
    }
    float best = (std::numeric_limits<float>::max)();
    for (SlimeObject* slime : m_SpawnedSlimes)
    {
        if (!slime->IsActive() || slime->GetRuntime().splitPhase == SLIME_SPLIT_PHASE::PHASE_3)
        {
            continue;
        }
        const float d2 = VSquareSize(VSub(slime->GetPosition(), suction.nozzle));
        if (d2 < best && slime->CanPull(m_Suction))
        {
            best = d2;
            m_NozzleSlime = slime;
        }
    }
}

//*---------------------------------------------------------------------------------------
//*【?】射出した球の移動区間で最初に触れるスライムを探し、両方の分裂を予約する
//*
//* [引数]
//* projectile : 射出中のスライム
//* from, to : この移動区間の始点と終点
//* stage : 地形による遮蔽を調べるステージ
//*
//* [返値]
//* true : スライムに命中して分裂を予約した
//* false : この区間では命中しなかった
//*----------------------------------------------------------------------------------------
bool SlimeManager::TrySplitOnSlimeHit(SlimeObject& projectile, const VECTOR& from, const VECTOR& to, const Stage& stage)
{
    const VECTOR travel = VSub(to, from);
    const float length = VSize(travel);
    if (length <= 0.0f)
    {
        return false;
    }

    const VECTOR direction = VScale(travel, 1.0f / length);
    float nearest = length;
    SlimeObject* target = nullptr;
    VECTOR impactPosition{};
    for (SlimeObject* candidate : m_SpawnedSlimes)
    {
        if (candidate == &projectile || !candidate->CanSplitOnImpact())
        {
            continue;
        }

        // 両個体の半径を足すと、射出側の中心を線分として交点を求められる。
        const float radius = projectile.GetRuntime().radius + candidate->GetRuntime().radius;
        const VECTOR offset = VSub(candidate->GetPosition(), from);
        const float along = VDot(offset, direction);
        if (along < 0.0f || along > nearest + radius)
        {
            continue;
        }
        const float perpendicularSq = VSquareSize(VSub(offset, VScale(direction, along)));
        const float chordSq = radius * radius - perpendicularSq;
        if (chordSq < 0.0f)
        {
            continue;
        }
        const float entry = (std::max)(0.0f, along - std::sqrt(chordSq));
        if (entry > nearest || (target && entry == nearest))
        {
            continue;
        }
        const VECTOR point = VAdd(from, VScale(direction, entry));
        if (stage.BlocksSegment(point, candidate->GetPosition()))
        {
            continue;
        }
        nearest = entry;
        impactPosition = point;
        target = candidate;
    }

    if (!target)
    {
        return false;
    }
    VECTOR away = VSub(impactPosition, target->GetPosition());
    away.y = 0.0f;
    // 中心が上下に重なった場合も、射出方向を基準に左右の飛散軸を作れるようにする。
    away = VSquareSize(away) > 0.000001f ? VNorm(away) : VScale(VNorm(projectile.GetRuntime().velocity), -1.0f);
    if (!QueueSplit(projectile, away, target))
    {
        return false;
    }
    projectile.SetPosition(impactPosition);
    return true;
}

//*---------------------------------------------------------------------------------------
//*【?】衝突した個体を分裂待ちにし、衝突1回分をまとめて予約する
//*
//* [引数]
//* projectile : 射出されたスライム
//* away : 射出側の子が衝突相手から離れる方向
//* target : 命中したスライム。壁の場合は nullptr
//*
//* [返値]
//* true : 衝突した個体を分裂待ちにした
//* false : 射出中でない、または分裂できない個体がある
//*----------------------------------------------------------------------------------------
bool SlimeManager::QueueSplit(SlimeObject& projectile, const VECTOR& away, SlimeObject* target)
{
    if (projectile.GetRuntime().state != SlimeState::Launched || !projectile.CanSplitOnImpact()
        || target == &projectile || (target && !target->CanSplitOnImpact()))
    {
        return false;
    }
    projectile.BeginSplit(away);
    if (target)
    {
        ReleaseNozzle(target);
        target->BeginSplit(VScale(away, -1.0f));
    }
    m_PendingSplits.push_back({ &projectile, target });
    return true;
}

//*---------------------------------------------------------------------------------------
//*【?】個体の更新後、分裂待ちのスライムを分裂させて予約をクリアする
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void SlimeManager::ProcessSplits()
{
    const auto isPending = [](const SlimeObject* slime)
    {
        return slime && slime->IsActive() && slime->GetRuntime().state == SlimeState::SplitPending;
    };
    for (const SplitRequest& request : m_PendingSplits)
    {
        const bool projectilePending = isPending(request.projectile);
        const bool targetPending = isPending(request.target);
        const bool valid = projectilePending && (!request.target || targetPending);

        // 双方の子の枠を先に確保し、プール不足で片方だけ分裂するのを防ぐ。
        SlimeObject* sibling = valid ? m_pSlimePool->get() : nullptr;
        SlimeObject* targetSibling = sibling && request.target ? m_pSlimePool->get() : nullptr;
        if (sibling && (!request.target || targetSibling))
        {
            // 分裂前のスライムの座標を取得
            const VECTOR splitPosition = request.projectile->GetPosition();

            SplitPair(*request.projectile, *sibling);
            if (targetSibling)
            {
                SplitPair(*request.target, *targetSibling);
            }


            //
            // スライム分列時のサウンド再生
            //
            Master::mpGameManager->GetSoundManager()->PlaySE3D(
                SoundManager::SOUND_SE::SE_SLIME_SPLIT, splitPosition, SPLIT_SOUND_RADIUS);

            // 分裂時のカメラシェイク
            Master::mpGameManager->GetSceneManager()
                ->GetCurrentScene()
                ->RequestCameraShake(0.25f, VGet(0.2f, 0.3f, 0.1f));

            continue;
        }

        if (sibling)
        {
            m_pSlimePool->release(sibling);
        }
        if (projectilePending)
        {
            request.projectile->ResumeWalking();
        }
        if (targetPending)
        {
            request.target->ResumeWalking();
        }
    }
    m_PendingSplits.clear();
}

//*---------------------------------------------------------------------------------------
//*【?】親の枠を再利用し、次の分裂段階の子スライム2体を生成する
//*
//* [引数]
//* parent : 分裂待ちの親スライム
//* sibling : 2体目の子として確保したプール枠
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void SlimeManager::SplitPair(SlimeObject& parent, SlimeObject& sibling)
{
    const auto& runtime = parent.GetRuntime();
    SlimeSpawnParams child{};
    child.type = runtime.type;
    child.color = runtime.color; // 虹色（0）の親なら子ごとに初期化時に抽選し、単色なら引き継ぐ。
    child.position = parent.GetPosition();
    child.splitPhase = static_cast<SLIME_SPLIT_PHASE>(UINT_CAST(runtime.splitPhase) + 1);

    const VECTOR normal = parent.GetSplitNormal(); // 衝突相手から離れる方向
    const VECTOR tangent = VNorm(VCross(VGet(0, 1, 0), normal));
    const VECTOR away = VAdd(VScale(normal, SPLIT_OUTWARD_SPEED), VGet(0, SPLIT_UP_SPEED, 0));
    const VECTOR side = VScale(tangent, SPLIT_SIDE_SPEED);

    // 分裂エフェクト再生
    SlimeVisual::PlaySplitEffect(child.position, runtime.radius);

    parent.ResetForReuse();
    InitializeSpawn(&parent, child);
    InitializeSpawn(&sibling, child);
    parent.BeginScatter(VAdd(away, side));
    sibling.BeginScatter(VSub(away, side));
    m_SpawnedSlimes.push_back(&sibling);
}

//*---------------------------------------------------------------------------------------
//*【?】発射時の色と半径を保持するペイント弾を生成する
//*
//* [引数] from : 個体の中心、target : 狙い位置、radius : 個体の半径、color : 塗装色
//* [返値] なし
//*----------------------------------------------------------------------------------------
void SlimeManager::FirePaintShot(VECTOR from, VECTOR target, float radius, Game::PAINT_COLOR color)
{
    m_PaintShots.emplace_back(from, target, radius, color);

    //
    // 発射サウンド再生
    //
    Master::mpGameManager->GetSoundManager()->PlaySE3D(
        SoundManager::SE_SLIME_SHOT, from, SHOT_SOUND_RADIUS
    );
}

//*---------------------------------------------------------------------------------------
//*【?】飛行中の弾を進め、プレイヤーへの命中を通知し、消えた弾をまとめて取り除く
//*
//* [引数] stage : 地形、player : プレイヤー、dt : ゲーム時間（秒）
//* [返値] なし
//*----------------------------------------------------------------------------------------
void SlimeManager::UpdatePaintShots(Stage& stage, PlayerObject& player, float dt)
{
    if (!m_ShooterTarget || dt <= 0.0f)
    {
        return;
    }
    const VECTOR current = player.GetPaintAimPoint();
    const auto finished = [&](SlimePaintShot& shot)
    {
        const auto result = shot.Update(dt, stage, *m_ShooterTarget, current);
        if (result == SlimePaintShot::Result::HitPlayer)
        {
            player.OnPaintShotHit(shot.GetColor());
        }
        return result != SlimePaintShot::Result::Flying;
    };
    m_PaintShots.erase(std::remove_if(m_PaintShots.begin(), m_PaintShots.end(), finished), m_PaintShots.end());
}

//*---------------------------------------------------------------------------------------
//*【?】ステージ内を飛行中のペイント弾を描画する
//*
//* [引数] なし
//* [返値] なし
//*----------------------------------------------------------------------------------------
void SlimeManager::DrawPaintShots() const
{
    for (const auto& shot : m_PaintShots)
    {
        shot.Draw();
    }
}

//*---------------------------------------------------------------------------------------
//*【?】スライムの合体処理（未実装）
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void SlimeManager::MergerSlime()
{

}

//*---------------------------------------------------------------------------------------
//*【?】スライムプールを破棄する
//*     シーンごとにObjectManagerを破棄しているため、
//*     スライムを再度登録しなおさないといけない。それは面倒くさいのでプールごと作り直す
//*     再度Setupを呼び出すことで、プールを作れる
//* 
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void SlimeManager::DestroyPool()
{
    // 削除する個体への参照や、シーン固有の状態を消す。
    ResetCaptureStats();
    m_RemainingCaptureCount = 0;

    if (!m_pSlimePool)
    {
        m_SpawnedSlimes.clear();
        return;
    }

    // 出現中の個体も返し、全個体をプール内にそろえる。
    for (SlimeObject* obj : m_SpawnedSlimes)
    {
        m_pSlimePool->release(obj);
    }
    m_SpawnedSlimes.clear();

    // 一度も出現していない待機中の個体も、削除対象にする。
    m_pSlimePool->ForEachPooled([](SlimeObject* obj)
        {
            obj->SetActive(false);
            obj->SetDeleteFlag(true);
        });

    // プール内の参照を破棄する。
    // 現在のObjectPoolのデストラクタは個体をdeleteしない。
    m_pSlimePool.reset();

    // ObjectManagerのリストから除去し、実体をdeleteする。
    auto* objects = Master::mpGameManager
        ->GetSceneManager()
        ->GetCurrentScene()
        ->GetObjectManager();

    objects->DeleteAllIfNeeded();
}

//*---------------------------------------------------------------------------------------
//*【?】吸着対象・分裂予約・吸引情報・捕獲数をステージ開始時の状態に戻す
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void SlimeManager::ResetCaptureStats()
{
    m_ShooterTarget.reset();
    m_PaintShots.clear();
    m_NozzleSlime = nullptr;
    m_PendingSplits.clear();
    m_Suction = {};
    m_CapturedCount = 0;
}

void SlimeManager::CollectActivePositions(std::vector<VECTOR>& positions) const
{
    positions.clear();

    for (const SlimeObject* slime : m_SpawnedSlimes)
    {
        if (slime->IsActive())
        {
            positions.push_back(slime->GetPosition());
        }
    }
}