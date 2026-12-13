#pragma once
#include <memory>
#include <optional>
#include "Paint/SlimePaintShot.h"
#include "SlimeObject.h"
#include "ObjectPool.h"

class Stage;
class PlayerObject;

// ***************************************************************************************
// ---------------------------------------------------------------------------------------
/* --- @:SlimeManager Class --- */
//
// 【?】スライムの管理を行う
//      生成や破棄は、ObjectManager側で行い、ここでその窓口になるようにする
//
// ***************************************************************************************
class SlimeManager
{
private:
    static constexpr int SLIME_POOL_CAPACITY = 2048;        // プールの最大容量
    static constexpr int SLIME_POOL_DEFAULT_CAPACITY = 512; // デフォルトで生成している数 

    // 固定データ定義
    // スライムの種類増加に対応できるよう配列で保持
    SlimeDef::SlimeDefinition 
        m_SlimeDefinition[UINT_CAST(SlimeDef::SLIME_TYPE::NUM)];

    // スライムプール
    std::unique_ptr<ObjectPool<SlimeObject>> m_pSlimePool;

    // 生成したスライムたち
    std::vector<SlimeObject*> m_SpawnedSlimes;     


    std::optional<VECTOR> m_ShooterTarget; // このフレーム開始時のプレイヤーの中心
    std::vector<SlimePaintShot> m_PaintShots;

    SlimeObject* m_NozzleSlime = nullptr; // 大きい個体用の吸着枠
    struct SplitRequest
    {
        SlimeObject* projectile;
        SlimeObject* target; // 壁に当たった場合は nullptr
    };
    std::vector<SplitRequest> m_PendingSplits;
    void InitializeSpawn(SlimeObject* obj, const SlimeDef::SlimeSpawnParams& spawn);
    void SplitPair(SlimeObject& parent, SlimeObject& sibling);
    Game::SuctionInput m_Suction;   // 吸引データ
    int m_CapturedCount;            // 捕まえた数
    int m_RemainingCaptureCount = 0; // 出現中の個体を最小サイズに換算した残り捕獲数


private:
    // コピー禁止
    SlimeManager(const SlimeManager&) = delete;
    SlimeManager& operator=(const SlimeManager&) = delete;
    // ------------------------------------------------------


public:
    SlimeManager();
    ~SlimeManager();

    bool Setup();                   // 初期化
    void Finalize();                // 終了
    void ProcessReturnRequests();   // プールへの返却状態をチェックする

    bool SpawnSlime(const SlimeDef::SlimeSpawnParams& spawnParams); // スライムの生成
    void SetShooterTarget(VECTOR target) { m_ShooterTarget = target; }
    const std::optional<VECTOR>& GetShooterTarget() const { return m_ShooterTarget; }
    void FirePaintShot(VECTOR from, VECTOR target, float radius, Game::PAINT_COLOR color);
    void UpdatePaintShots(Stage& stage, PlayerObject& player, float dt);
    void DrawPaintShots() const;
    void MergerSlime();// スライムの合体

    // スライムプールを破棄する
    // シーンごとにObjectManagerを破棄しているため、
    // スライムを再度登録しなおさないといけない。それは面倒くさいのでプールごと作り直す
    // 再度Setupを呼び出すことで、プールを作れる
    void DestroyPool();
    
    void ResetCaptureStats();       // 捕獲統計をリセットする
    void SetSuction(const Game::SuctionInput& suction);
    const SlimeObject* GetNozzleSlime() const { return m_NozzleSlime; }
    bool OwnsNozzle(const SlimeObject* obj) const { return m_NozzleSlime == obj; }
    void ReleaseNozzle(const SlimeObject* obj)
    {
        if (m_NozzleSlime == obj)
        {
            m_NozzleSlime = nullptr;
        }
    }
    bool TrySplitOnSlimeHit(SlimeObject& projectile, const VECTOR& from, const VECTOR& to, const Stage& stage);
    bool QueueSplit(SlimeObject& projectile, const VECTOR& away, SlimeObject* target = nullptr);
    void ProcessSplits();
    const Game::SuctionInput& GetSuction() const { return m_Suction; }
    int GetCapturedCount() const { return m_CapturedCount; }
    int GetRemainingCaptureCount() const { return m_RemainingCaptureCount; }
    void CollectActivePositions(std::vector<VECTOR>& positions) const;
};

