#include "GameScene.h"
#include "Master.h"
#include <algorithm>
#include <filesystem>

using namespace Game;

namespace
{
    constexpr unsigned int ITEM_EFFECT_STOP_TRIGGER = 0;
    constexpr int RING_SEGMENTS = 48;
    constexpr float ITEMGET_SOUND_RADIUS = 30.0f;
    constexpr int FONT_SIZE = 26;
    constexpr int SHADOW_OFFSET = 3;

    //*---------------------------------------------------------------------------------------
    //*【?】アイテムに指定された演出を対象の位置で一度再生する
    //*
    //* [引数] key : 登録名。空欄で無効、position : 再生位置
    //* [返値] 再生ハンドル。未指定または再生失敗時は -1
    //*----------------------------------------------------------------------------------------
    int PlayItemEffectAt(const char* key, const VECTOR& position)
    {
        if (!key || !key[0])
        {
            return -1;
        }
        auto* effects = Master::mpEffectManager;
        const int handle = effects->TryPlayEffect3D(key);
        if (handle >= 0)
        {
            effects->SetPosEffect3D(handle, position);
        }
        return handle;
    }

    //*---------------------------------------------------------------------------------------
    //*【?】配置中またはプレイヤーに追従中の演出に、終了用のトリガー0を送る
    //*
    //* [引数] handle : 再生ハンドル
    //* [返値] なし
    //*----------------------------------------------------------------------------------------
    void EndItemEffect(int handle)
    {
        if (handle >= 0 && Master::mpEffectManager->IsPlayingEffect3D(handle))
        {
            Master::mpEffectManager->SendTrigger(handle, ITEM_EFFECT_STOP_TRIGGER);
        }
    }
}

//*---------------------------------------------------------------------------------------
//*【?】ステージの配置表から未取得アイテムを生成し、前の効果を解除する
//*
//* [引数] modelPath : 読み込んだモデルのパス
//* [返値] なし
//*----------------------------------------------------------------------------------------
void GameScene::InitializeItems(const char* modelPath)
{
    ClearItems();

    const auto path = std::filesystem::path(modelPath).lexically_normal();
    for (const auto& layout : Item::STAGE_LAYOUTS)
    {
        if (path == layout.modelPath)
        {
            auto* resources = Master::mpGameManager->GetResourceManager();
            m_Items.reserve(layout.placements.size());
            for (const auto& placement : layout.placements)
            {
                const auto& definition = Item::DEFINITIONS[static_cast<size_t>(placement.type)];
                WorldItem item{ placement };
                if (definition.billboardImagePath && definition.billboardImagePath[0])
                {
                    item.graphHandle = resources->LoadGraphics(definition.billboardImagePath);
                }
                item.effectHandle = PlayItemEffectAt(definition.worldEffectKey, placement.position);
                m_Items.push_back(item);
            }
            break;
        }
    }
}

//*---------------------------------------------------------------------------------------
//*【?】アイテムを片付け、配置中と効果中の演出をすべて停止する
//*
//* [引数] なし
//* [返値] なし
//*----------------------------------------------------------------------------------------
void GameScene::ClearItems()
{
    for (const WorldItem& item : m_Items)
    {
        EndItemEffect(item.effectHandle);
    }
    m_Items.clear();
    SetActiveItem(std::nullopt);
}

//*---------------------------------------------------------------------------------------
//*【?】効果時間を設定し、種類が変わったときだけプレイヤー用のループ演出を切り替える
//*
//* [引数] type : 取得した種類。効果終了時は std::nullopt
//* [返値] なし
//*----------------------------------------------------------------------------------------
void GameScene::SetActiveItem(std::optional<Item::Type> type)
{
    const auto* definition = type ? &Item::DEFINITIONS[static_cast<size_t>(*type)] : nullptr;
    m_ItemTimeLeft = definition ? definition->seconds : 0.0;
    if (type == m_ActiveItem)
    {
        return;
    }

    EndItemEffect(m_PlayerItemEffectHandle);
    m_PlayerItemEffectHandle = -1;
    m_ActiveItem = type;
    if (definition)
    {
        m_PlayerItemEffectHandle = PlayItemEffectAt(definition->playerEffectKey, m_pPlayer->GetFootPosition());
    }
}

//*---------------------------------------------------------------------------------------
//*【?】取得時に開始した演出を、プレイヤーの足元に追従させる
//*
//* [引数] なし
//* [返値] なし
//*----------------------------------------------------------------------------------------
void GameScene::UpdatePlayerItemEffect()
{
    if (m_PlayerItemEffectHandle < 0)
    {
        return;
    }
    auto* effects = Master::mpEffectManager;
    if (!effects->IsPlayingEffect3D(m_PlayerItemEffectHandle))
    {
        m_PlayerItemEffectHandle = -1;
        return;
    }
    effects->SetPosEffect3D(m_PlayerItemEffectHandle, m_pPlayer->GetFootPosition());
}

//*---------------------------------------------------------------------------------------
//*【?】ゲーム内の経過時間だけ効果時間を進め、終了時に通常状態へ戻す
//*
//* [引数] deltaTime : 経過秒数
//* [返値] なし
//*----------------------------------------------------------------------------------------
void GameScene::AdvanceItemTimer(float deltaTime)
{
    if (m_ActiveItem)
    {
        m_ItemTimeLeft = (std::max)(0.0, m_ItemTimeLeft - deltaTime);
        if (m_ItemTimeLeft == 0.0f)
        {
            SetActiveItem(std::nullopt);
        }
    }
}

//*---------------------------------------------------------------------------------------
//*【?】配置ごとの再出現時間を進め、プレイヤーが触れたアイテムを取得する
//*
//* [引数] deltaTime : ゲーム内の経過秒数
//* [返値] なし
//*----------------------------------------------------------------------------------------
void GameScene::UpdateWorldItems(float deltaTime)
{
    const VECTOR playerPosition = m_pPlayer->GetPosition();
    const bool canCollect = m_pPlayer->IsActive();
    const float radius = PlayerObject::BODY_RADIUS + Item::PICKUP_RADIUS;
    std::optional<Item::Type> collectedType;

    for (WorldItem& item : m_Items)
    {
        if (item.respawnTimeLeft)
        {
            *item.respawnTimeLeft -= deltaTime;
            if (*item.respawnTimeLeft > 0.0)
            {
                continue;
            }
        }

        const auto& placement = item.placement;
        VECTOR nearest = playerPosition;
        nearest.y = std::clamp(placement.position.y, playerPosition.y, playerPosition.y + PlayerObject::BODY_HEIGHT);
        if (canCollect && VSquareSize(VSub(placement.position, nearest)) <= radius * radius)
        {
            EndItemEffect(item.effectHandle);
            item.effectHandle = -1;
            item.respawnTimeLeft = Item::RESPAWN_SECONDS;
            collectedType = placement.type;
        }
        else if (item.respawnTimeLeft)
        {
            // 復活と同時に取得された場合は、配置中の演出を重ねて再生しない。
            item.respawnTimeLeft.reset();
            const auto& definition = Item::DEFINITIONS[static_cast<size_t>(placement.type)];
            item.effectHandle = PlayItemEffectAt(definition.worldEffectKey, placement.position);
        }
    }

    // 同時に複数拾った場合は、配置順で最後のアイテムの効果と演出を開始する。
    if (collectedType)
    {
        //
        // アイテム取得時のサウンド再生
        //
        Master::mpGameManager->GetSoundManager()->PlaySE3D(
            SoundManager::SOUND_SE::SE_ITEM_GET, playerPosition, ITEMGET_SOUND_RADIUS);

        SetActiveItem(collectedType);
    }
}

//*---------------------------------------------------------------------------------------
//*【?】配置アイテムの画像・名前、全周吸引の輪、効果名と残り時間を描く
//*
//* [引数] なし
//* [返値] なし
//*----------------------------------------------------------------------------------------
void GameScene::DrawItems() const
{
    for (const WorldItem& worldItem : m_Items)
    {
        if (worldItem.respawnTimeLeft)
        {
            continue;
        }
        const auto& item = worldItem.placement;
        const auto& definition = Item::DEFINITIONS[static_cast<size_t>(item.type)];
        if (worldItem.graphHandle >= 0)
        {
            DrawBillboard3D(item.position, 0.5f, 0.5f, definition.billboardSize, 0.0f, worldItem.graphHandle, TRUE);
        }

        const VECTOR label = VAdd(item.position, VGet(0, definition.billboardSize * 0.65f, 0));
        if (!CheckCameraViewClip(label) && !m_Stage.BlocksSegment(m_Camera.GetPosition(), label))
        {
            FontManager* fontManager = Master::mpGameManager->GetFontManager();
            if (!fontManager)
            {
                return;
            }


            const char* name = definition.shortName;
            const VECTOR screen = ConvWorldPosToScreenPos(label);
            const int x = static_cast<int>(screen.x) - GetDrawStringWidth(name, -1) / 2;
            const int y = static_cast<int>(screen.y) - GetFontSize();
            //DrawString(x, static_cast<int>(screen.y) - GetFontSize(), name, GetColor(255, 255, 255));
            
            //影
            fontManager->DrawDotString(
                x + SHADOW_OFFSET,
                y + SHADOW_OFFSET,
                FONT_SIZE,
                GetColor(0, 0, 0),
                name
            );

            // アイテム名
            fontManager->DrawDotString(
                x,
                y,
                FONT_SIZE,
                GetColor(255,255,255),
                name
            );
        }
    }

    if (!m_ActiveItem)
    {
        return;
    }
    const auto& effect = Item::DEFINITIONS[static_cast<size_t>(*m_ActiveItem)];
    if (*m_ActiveItem == Item::Type::OmniVacuum)
    {
        const auto& suction = Master::mpGameManager->GetSlimeManager()->GetSuction();
        const float radius = suction.settings.range * static_cast<float>(m_ItemTimeLeft / effect.seconds);
        const unsigned int color = GetColor(120, 240, 255);
        VECTOR previous = VAdd(suction.nozzle, VGet(radius, 0, 0));
        for (int i = 1; i <= RING_SEGMENTS; ++i)
        {
            const float angle = DX_TWO_PI_F * i / RING_SEGMENTS;
            const VECTOR next = VAdd(suction.nozzle, VGet(radius * std::cos(angle), 0, radius * std::sin(angle)));
            DrawLine3D(previous, next, color);
            previous = next;
        }
    }

    DrawFormatString(24, Utility::SCREEN_HEIGHT - 60, GetColor(255, 255, 255),
        "%s  残り %.1f 秒", effect.name, std::ceil(m_ItemTimeLeft * 10.0) / 10.0);
}
