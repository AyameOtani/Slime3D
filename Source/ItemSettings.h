#pragma once
#include "DxLib.h"
#include <cmath>
#include <vector>

namespace Game::Item
{
    enum class Type { SpeedBoots, WideNozzle, OmniVacuum };

    struct Definition
    {
        const char* name;
        const char* shortName;
        float seconds;
        const char* worldEffectKey = "";  // 配置中にアイテムにまとうエフェクトの登録名。空欄で無効
        const char* playerEffectKey = ""; // 取得時に一度再生するループ素材の登録名。トリガー0で終了、空欄で無効
        const char* billboardImagePath;   // ビルボードに表示する画像のパス
        float billboardSize;              // ワールド座標での表示サイズ
    };

    // Type と同じ順序。時間はゲーム内の秒数。
    inline constexpr Definition DEFINITIONS[] = {
        { "スピードブーツ",    "【移動速度UP】",   6.0f, "Item_C", "PlayerBuffAura_C", "Resource/Item/Item_SpeedUPAbility.png", 2.0f },
        { "ワイド吸引ノズル",  "【吸引力UP】", 6.0f, "Item_R", "PlayerBuffAura_R", "Resource/Item/Item_WidthVacuumUPAbility.png", 4.0f },
        { "全周バキューム",    "【周囲吸い込み】", 3.0f, "Item_SR","PlayerBuffAura_SR","Resource/Item/Item_UltimateAbility.png", 5.0f },
    };

    inline constexpr float GROUND_SPEED_SCALE = 1.5f;
    inline constexpr float WIDE_HALF_ANGLE_DEGREES = 65.0f;
    inline const float WIDE_HALF_ANGLE_COS = std::cos(WIDE_HALF_ANGLE_DEGREES * DX_PI_F / 180.0f);
    inline constexpr float WIDE_RANGE_SCALE = 1.5f; // 通常の吸引射程に掛ける倍率
    inline constexpr float WIDE_EFFECT_SCALE = 1.5f + WIDE_RANGE_SCALE; // ノズルの吸引エフェクトの表示倍率
    inline constexpr float WIDE_PULL_SCALE = 2.0f;  // スライムと落書きの破片を引き寄せる速度倍率
    inline constexpr float WIDE_CLEAN_SCALE = 2.0f; // 1秒間に吸い取る落書きの面積倍率
    inline constexpr float OMNI_RANGE_SCALE = 2.0f;
    inline constexpr float OMNI_PULL_SCALE = 3.0f;
    inline constexpr float OMNI_CLEAN_SCALE = 2.2f;
    inline constexpr float PICKUP_RADIUS = 1.5f;
    inline constexpr float RESPAWN_SECONDS = 35.0f; // 取得してから同じ配置に戻るまでのゲーム内秒数

    struct Placement
    {
        Type type;
        VECTOR position; // ビルボードと接触球の中心（ワールド座標）
    };

    struct StageLayout
    {
        const char* modelPath;
        std::vector<Placement> placements;
    };

    inline const StageLayout STAGE_LAYOUTS[] = {
        { "Resource\\Stage\\stage1men.mqo", {
            { Type::SpeedBoots, {  12.0f, -1.0f, -10.0f } },
            { Type::SpeedBoots, { -16.0f, -1.0f, -6.3f } },
            { Type::WideNozzle, { -20.0f,  0.0f,  13.0f } },
            { Type::WideNozzle, { -2.0f,   0.0f, 28.0f } },
            { Type::OmniVacuum, {  14.0f,  5.0f,  18.0f  } },
        } },
        { "Resource\\Stage\\stage2men.mqo", {
            { Type::SpeedBoots, {  20.0f, -1.0f, -23.0f } },
            { Type::SpeedBoots, { -23.0f, -1.0f,  49.0f } },
            { Type::SpeedBoots, {  42.0f, -1.0f,  24.0f } },
            { Type::WideNozzle, { -6.0f,  -1.0f,  10.0f } },
            { Type::WideNozzle, {  40.0f, -1.0f,  41.0f } },
            { Type::WideNozzle, { -23.0f, -1.0f, -23.0f } },
            { Type::OmniVacuum, {  0.0f,  -1.0f,  35.0f } },
            { Type::OmniVacuum, {  21.0f, -1.0f, -7.0f  } },
        } },
    };
}
