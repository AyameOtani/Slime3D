#include "SlimeManager.h"
#include <limits>
#include "Stage.h"
#include "Master.h"

using namespace Game::Slime;

namespace
{
    constexpr float SPLIT_OUTWARD_SPEED = 4.0f;
    constexpr float SPLIT_UP_SPEED = 4.0f;
    constexpr float SPLIT_SIDE_SPEED = 3.0f;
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
            { 1.0f, 5.0f, 10.0f },
            
            // １段階目
            { 0.75f, 5.5f, 7.0f },
            
            // ２段階目
            { 0.5f, 7.5f, 7.0f },
            
            // ３段階目
            { 0.3f, 10.0f, 6.0f },
        },
    };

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
    m_NozzleSlime = nullptr;
    m_PendingSplits.clear();
    // プールの開放
    if (m_pSlimePool)
    {
        m_pSlimePool->clear();
    }
    m_SpawnedSlimes.clear();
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

    Master::mpDebugger->BeginDebugWindow(u8"スライムプール",0);
    Master::mpDebugger->DG_BulletTextValue(u8"現在出現しているスライム数：", INT_CAST(m_SpawnedSlimes.size()));
    Master::mpDebugger->DG_BulletTextValue(u8"現在のプール内の生成数：", INT_CAST(m_pSlimePool->get_CrntCreateNum()));
    Master::mpDebugger->DG_BulletTextValue(u8"捕獲数：", m_CapturedCount);
    Master::mpDebugger->EndDebugWindow();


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
        if (obj->GetRuntime().state == SlimeDef::SlimeState::Captured)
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
//* suction : ツールから受け取った吸引・射出入力とノズルの姿勢
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void SlimeManager::SetSuction(const Game::SuctionInput& suction)
{
    m_Suction = suction;
    // 付け根から先端までの遮蔽は全個体に共通なので、1回だけ調べる。
    if (m_Suction.active)
    {
        const Stage* stage = Stage::Active();
        m_Suction.active = stage && !stage->BlocksSegment(suction.grip, suction.nozzle);
    }
    if (m_NozzleSlime && m_NozzleSlime->IsActive())
    {
        if (m_NozzleSlime->GetRuntime().state == SlimeState::Held ||
            m_NozzleSlime->CanPull(m_Suction))
        {
            return;
        }
    }

    m_NozzleSlime = nullptr;
    if (!m_Suction.active)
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
    for (SlimeObject* parent : m_PendingSplits)
    {
        if (parent->IsActive() && parent->GetRuntime().state == SlimeState::SplitPending)
        {
            SplitPair(*parent);
        }
    }
    m_PendingSplits.clear();
}

//*---------------------------------------------------------------------------------------
//*【?】親の枠を再利用し、次の分裂段階の子スライム2体を生成する
//*
//* [引数]
//* parent : 壁に衝突して分裂を待っている親スライム
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void SlimeManager::SplitPair(SlimeObject& parent)
{
    if (parent.GetRuntime().splitPhase == SLIME_SPLIT_PHASE::PHASE_3)
    {
        parent.ResumeWalking();
        return;
    }
    // 親のプール枠を1体目として再利用。もう1枠を確保してから親を変更する。
    SlimeObject* sibling = m_pSlimePool->get();
    if (!sibling)
    {
        parent.ResumeWalking();
        return;
    }

    const auto& runtime = parent.GetRuntime();
    SlimeSpawnParams child{};
    child.type = runtime.type;
    child.color = runtime.color;
    child.position = parent.GetPosition();
    child.splitPhase = static_cast<SLIME_SPLIT_PHASE>(UINT_CAST(runtime.splitPhase) + 1);

    const VECTOR normal = parent.GetSplitNormal(); // 壁から離れる方向
    const VECTOR tangent = VNorm(VCross(VGet(0, 1, 0), normal));
    const VECTOR away = VAdd(VScale(normal, SPLIT_OUTWARD_SPEED), VGet(0, SPLIT_UP_SPEED, 0));
    const VECTOR side = VScale(tangent, SPLIT_SIDE_SPEED);

    parent.ResetForReuse();
    InitializeSpawn(&parent, child);
    InitializeSpawn(sibling, child);
    parent.BeginScatter(VAdd(away, side));
    sibling->BeginScatter(VSub(away, side));
    m_SpawnedSlimes.push_back(sibling);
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
    m_NozzleSlime = nullptr;
    m_PendingSplits.clear();
    m_Suction = {};
    m_CapturedCount = 0;
}
