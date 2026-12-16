#include "GameScene.h"
#include "Utility.h" // 呼び出すと、SCREEN_WIDTHとかを使える
#include "DxLib.h"
#include "Camera.h"
#include "Stage.h"
#include "Master.h"
#include "inputManager.h"
#include "SlimeModel.h"
#include <cassert>
#include <vector>

using namespace Game;

namespace
{
    constexpr VECTOR VACUUM_SHAKE_STRENGTH = { 0.015f, 0.02f, 0.015f };    // 吸引時に継続的にカメラを揺らす際の強さ
    constexpr VECTOR PLAYER_START_POS = { 00.0f,10.0f,0.0f };
    constexpr VECTOR PLAYER_START_DIR = { 0.0f,0.0f, -1.0f };
    constexpr const char* STAGE_FAILE = "Resource\\Stage\\stage1men.mqo";
}

// ============================================
// 地面や壁など、ステージを構成する箱を描画する
// ============================================
// boxes：箱の位置や色が登録されている一覧
// const：この関数では一覧の内容を変更しない
// &    ：一覧をコピーせず、元のデータを参照する
void DrawWorld(const std::vector<BoxCollider>& boxes)
{
	// 一覧から箱を1個ずつ取り出して描画する
	for (const BoxCollider& box : boxes)
	{
		// minPosとmaxPos：箱の範囲を決める、向かい合った2つの角の座標
		// box.color     ：箱の基本色
		// GetColor(...) ：光の反射に使う色
		// TRUE          ：線だけでなく、面を塗りつぶして描画する
		DrawCube3D(box.minPos, box.maxPos, box.color, GetColor(180, 180, 180), TRUE);
	}
}

void DrawSlimeDescription(SlimeModel& slime)
{
    // --------------------------------------------
    // 操作説明を画面に表示する
    // --------------------------------------------
    // DrawStringの最初の2つの値は、画面上の表示位置
    // 画面左上が(0, 0)で、右へ行くほどX、下へ行くほどYが増える
    // GetColorは、赤・緑・青を0～255で指定して色を作る

    // 移動とジャンプの操作説明
    DrawString(20, 20, "WASD : 移動 / SPACE : ジャンプ", GetColor(255, 255, 255));

    // 操作説明
    DrawString(20, 60, "A / D : 左右移動   W / S : 奥・手前   SPACE : ジャンプ", GetColor(255, 255, 255));
    DrawString(20, 85, "Kを押しながら移動 : 通った部分を虹色に塗る   ESC : 終了", GetColor(255, 190, 220));
    DrawString(20, 115, "1 : 赤色を選ぶ", GetColor(255, 110, 110));
    DrawString(20, 140, "2 : 青色を選ぶ", GetColor(100, 180, 255));
    DrawString(20, 165, "3 : 緑色を選ぶ", GetColor(120, 255, 150));
    DrawString(20, 195, "Z長押し : 連続生成  X : 120体まで追加", GetColor(255, 235, 130));

    // 現在選択中の色を表示する。
    // この関数は前回のSlimeModel.hに定義している。
    const int color = slime.GetSelectedColor();
    const char* colorText = "選択中 : 赤";
    unsigned int textColor = GetColor(255, 110, 110);
    if (color == 2)
    {
        colorText = "選択中 : 青";
        textColor = GetColor(100, 180, 255);
    }
    else if (color == 3)
    {
        colorText = "選択中 : 緑";
        textColor = GetColor(120, 255, 150);
    }
    DrawString(20, 225, colorText, textColor);
    DrawString(20, 255, "子供スライムが出ないときは、床のある空いた場所へ移動してください。", GetColor(210, 210, 210));
    DrawString(20, 285, "表情 Y : a   U : b   I : c   O : d   P : e", GetColor(255, 190, 220));

}


//*---------------------------------------------------------------------------------------
//*【?】コンストラクタ
//*----------------------------------------------------------------------------------------
GameScene::GameScene()
	: Scene()     // 基底クラスのコンストラクタを呼び出しておく
    , m_ShadowMap(Game::SHADOW_SIZE_X, Game::SHADOW_SIZE_Y)
    , m_pPlayer(nullptr)
{
}

//*---------------------------------------------------------------------------------------
//*【?】デストラクタ
//*----------------------------------------------------------------------------------------
GameScene::~GameScene()
{

}

bool GameScene::SlimeInitialize()
{
    // 形状変化（モーフィング）に使用する3つのモデルを読み込む
   // Resourceフォルダ内のMQOファイルを指定している
   // 戻り値をloadedに保存し、読み込みに成功したかを確認する
    //bool loaded = slime.LoadMorphModels(
    //    "Resource\\Slime\\ibitu1.mqo",
    //    "Resource\\Slime\\ibitu2.mqo",
    //    "Resource\\Slime\\slime.mqo");

    // !loadedは「loadedがfalseの場合」という意味
    //if (!loaded)
    //{
    //    // 読み込みに失敗した場合、確認すべき内容を表示する
    //    // \nは、メッセージ内で改行するための記号
    //    // この部分には終了処理がないので、表示後も処理は続く
    //    MessageBox(nullptr,
    //        "MQOファイルの一部を読み込めませんでした。\n"
    //        "Resourceフォルダと、各モデルの頂点数713個を確認してください。",
    //        "MQO読み込みエラー", MB_OK);

    //    return false;
    //}

    return true;
}


//*---------------------------------------------------------------------------------------
//*【?】ステージ、プレイヤー、初期配置のスライムを準備する
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void GameScene::Initialize()
{
    // スライムを初期状態にする
    // 具体的な初期化処理はSlimeModel側に書かれている
    //slime.Initialize();

    SlimeInitialize();

    // ============================================
    // スライム管理クラスの初期化  山本
    // ============================================
    Master::mpGameManager->GetSlimeManager()->Setup();
    
    // 捕獲情報リセット
    Master::mpGameManager->GetSlimeManager()->ResetCaptureStats();


    // ============================================
    // プレイヤーのセットアップ
    // ============================================
    m_pPlayer = new PlayerObject();
    m_pPlayer->SetPosition(PLAYER_START_POS);
    m_pPlayer->SetDirection(PLAYER_START_DIR);
    m_pPlayer->Init();
    m_pPlayer->SetIsWriteShadow(true);  // シャドウ書き込みON

    // ============================================
    // カメラのセットアップ  山本
    // ============================================

    // 横スクロールカメラ
    m_Camera.Initialize(m_pPlayer->GetPosition());
    m_Camera.SetFollowRate(0.045f);
    m_Camera.SetControlMode(Camera::CONTROL_MODE::TPS); //TPSモードに
    m_Camera.SetTPSDistance(10.0f);
    m_Camera.SetCameraClip(0.1f, 250.0f);
    m_Camera.SetYaw(230.0f);

    // ============================================
    // シャドウのセットアップ
    // ============================================
    ChangeLightTypeDir(VGet(-0.8f, -1.0f, 0.6f));
    m_ShadowMap.Setup();
    m_ShadowMap.SetLightDirection(GetLightDirection()); // 影を落とす方向
    m_ShadowMap.SetAdjustDepth(0.003f); // 深度補正
    const float DrawAreaSize = 50.0f;
    VECTOR DrawAreaMinPos = VGet(-DrawAreaSize, -6.0f, -DrawAreaSize);
    VECTOR DrawAreaMaxPos = VGet(DrawAreaSize, 6.0f, DrawAreaSize);
    m_ShadowMap.SetDrawArea(DrawAreaMinPos, DrawAreaMaxPos); // 影の範囲

    // ============================================
    // スカイドームのセットアップ
    // ============================================
    if (!m_SkyDome.Init("Resource/Sky/SkyDome.mv1"))
    {
        LogFileAdd("スカイドームの初期化失敗");
        assert(false);
    }
    //m_SkyDome.SetTexture("Resource/Sky/sky_35_2k.png");
    //m_SkyDome.SetTexture("Resource/Sky/sky_10_2k.png");
    m_SkyDome.SetTexture("Resource/Sky/sky_36_2k.png");

    // ============================================
    // ステージの作成  山本
    // ============================================
    //
    // ステージの読み込み。見た目・当たり判定・塗装をStageで管理する。
    //
    const float STAGE_SCALE = 1.0f;
    const char* stagePath = STAGE_FAILE;
    if (!m_Stage.Initialize(stagePath, STAGE_SCALE))
    {
        // 真っ黒な画面で終了しないよう、読み込み失敗の理由を表示する。
        while (ProcessMessage() == 0 && !CheckHitKey(KEY_INPUT_ESCAPE))
        {
            ClearDrawScreen();
            DrawString(20, 90, m_Stage.GetError().c_str(), GetColor(255, 255, 255));
            ScreenFlip();
        }
        m_Stage.Finalize();
        DxLib_End();
        assert(false);
        return ;
    }
    InitializeItems(stagePath);
    boxes = m_Stage.GetBoxes();

    if (!Game::HIDE_UI)
    {
        // カウントダウンUIの生成
        m_pCountdown = new GameUI_Countdown(GameUI_Countdown::DEFAULT_MAX_TIME_SECONDS);
        m_pCountdown->Init(); // 残り時間をセットする

        // ミニマップUIの生成
        m_pMiniMap = new GameUI_MiniMap(m_MiniMapSlimePositions, m_MiniMapItemPositions);

        // 残りスライムUIの生成
        m_pSlimeCountUI = new GameUI_SlimeCount();
        m_pSlimeCountUI->Init();

        // 落書き率UIの生成
        m_pGraffitiRateUI = new GameUI_GraffitiRate();
        m_pGraffitiRateUI->Init();
    }

    // 大・小それぞれにジャンプ型とシューター型を1体ずつ混ぜる。
    const auto spawnGroup = [&](SlimeDef::SLIME_SPLIT_PHASE phase, int count)
        {
            SlimeDef::SlimeSpawnParams spawn;
            spawn.splitPhase = phase;
            spawn.color = 0;
            const float RandPosMax = 15.0f;
            const float RandPosMin = -15.0f;
            for (int i = 0; i < count; ++i)
            {
                VECTOR randPos = VGet(Helper::Math::RandRange(RandPosMin, RandPosMax), Helper::Math::RandRange(RandPosMin, RandPosMax), Helper::Math::RandRange(RandPosMin, RandPosMax));
                //randPos.y = 0.0f;
                spawn.position = VGet(0.0f, 20.0f, 0.0f);
                spawn.position = VAdd(spawn.position, randPos);
                spawn.type = SlimeDef::SLIME_TYPE::NORMAL;
                if (i == 0)
                {
                    spawn.type = SlimeDef::SLIME_TYPE::JUMP;
                }
                else if (i == 1)
                {
                    spawn.type = SlimeDef::SLIME_TYPE::SHOOTING;
                }
                Master::mpGameManager->GetSlimeManager()->SpawnSlime(spawn);
            }
        };
    spawnGroup(SlimeDef::SLIME_SPLIT_PHASE::PHASE_3, 100);
    spawnGroup(SlimeDef::SLIME_SPLIT_PHASE::PHASE_0, 6);

    //
    // BGM再生
    //
    //Master::mpGameManager->GetSoundManager()->PlayBGM(SoundManager::BGM_STAGE01, true);
}


//*---------------------------------------------------------------------------------------
//*【?】カメラとリスナー、吸引入力、シーン内の個体、落書きの吸引を更新する
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void GameScene::Update()
{
    // --------------------------------------------
    // スライムの状態を更新する
    // --------------------------------------------

    // ステージの箱の一覧を渡して、スライムの状態を更新する
    // 移動や衝突などの具体的な処理はSlimeModel::Update側にある
    //slime.Update(boxes);
    auto coverage = m_Stage.GetPaintCoverage();
    double dirtyArea = coverage.dirtyArea;
    double paintableArea = coverage.paintableArea;


    //Master::mpDebugger->BeginDebugWindow(u8"ペイント", 0);
    //Master::mpDebugger->DG_BulletTextValue(u8"塗ることが可能な範囲：", paintableArea);
    //Master::mpDebugger->DG_BulletTextValue(u8"塗った範囲：", dirtyArea);
    //Master::mpDebugger->EndDebugWindow();


    //Master::mpDebugger->BeginDebugWindow(u8"プレイヤー", 0);
    //Master::mpDebugger->DG_BulletTextValue(u8"位置：", m_pPlayer->GetPosition());
    //Master::mpDebugger->EndDebugWindow();

    //
    // --------------------------------------------
    // ステージを更新する  山本
    // --------------------------------------------
    m_Stage.Update({});

    // --------------------------------------------
    // カメラの位置と向きを決める
    // --------------------------------------------
    const float deltaTime = Master::mpGameManager->GetTimeManager()->get_DeltaTime();
    m_Camera.Update(m_pPlayer->GetPosition(), deltaTime);
    VECTOR cameraForward = m_Camera.GetLookForward();   // カメラの向き

    auto* slimes = Master::mpGameManager->GetSlimeManager();
    slimes->SetShooterTarget(m_pPlayer->GetPaintAimPoint()); // ペイント弾の判定に使う移動前の位置
    AdvanceItemTimer(deltaTime);
    const float moveScale = m_ActiveItem == Item::Type::SpeedBoots ? Item::GROUND_SPEED_SCALE : 1.0f;
    m_pPlayer->SetMoveParameters(cameraForward, deltaTime, moveScale);
    if (m_pPlayer->IsActive())
    {
        m_pPlayer->Update();
    }

    //
    // サウンドにリスナー位置を設定する
    // TPSカメラとの距離で音量が変わらないよう、耳の位置は移動後のプレイヤーに合わせる
    Master::mpGameManager->GetSoundManager()->UpdateListener(m_pPlayer->GetPosition(), cameraForward);

    UpdateWorldItems(deltaTime);
    UpdatePlayerItemEffect();


    // --------------------------------------------
    // 全個体が同じ入力で更新されるよう、先にツールの状態を渡す。
    // --------------------------------------------
    const bool omni = m_ActiveItem == Item::Type::OmniVacuum;
    const bool wide = m_ActiveItem == Item::Type::WideNozzle;
    const float effectScale = wide ? Item::WIDE_EFFECT_SCALE : 1.0f;
    auto suction = m_pPlayer->GetVacuumTool().Update(omni, effectScale);

    // 対象の有無やノズルの遮蔽に関係なく、掃除機の作動中は揺らす
    m_Camera.SetContinuousShake(suction.active, VACUUM_SHAKE_STRENGTH);

    if (wide)
    {
        suction.cosHalfAngleSq = Item::WIDE_HALF_ANGLE_COS * Item::WIDE_HALF_ANGLE_COS;
        suction.settings.range *= Item::WIDE_RANGE_SCALE;
        suction.settings.pullSpeed *= Item::WIDE_PULL_SCALE;
        suction.settings.paintAreaPerSecond *= Item::WIDE_CLEAN_SCALE;
    }
    else if (omni)
    {
        suction.settings.pullSpeed *= Item::OMNI_PULL_SCALE;
        suction.settings.paintAreaPerSecond *= Item::OMNI_CLEAN_SCALE;
        suction.settings.range *= Item::OMNI_RANGE_SCALE; 
    }
    // 付け根から先端までの遮蔽はスライムと落書きに共通なので、1回だけ調べる。
    if (suction.active)
    {
        suction.active = Stage::Active() == &m_Stage && !m_Stage.BlocksSegment(suction.grip, suction.nozzle);
    }
    slimes->SetSuction(suction);
    GetObjectManager()->Update(m_pPlayer);
    slimes->UpdatePaintShots(m_Stage, *m_pPlayer, deltaTime);

    m_Stage.UpdatePaintSuction(suction, deltaTime);

    // カメラの位置を新しいプレイヤーの座標で設定しなおす
    m_Camera.RefreshFollowPosition(m_pPlayer->GetPosition());

}


//*---------------------------------------------------------------------------------------
//*【?】ステージとオブジェクトを描画し、通常描画で射出方向のガイドを重ねる
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void GameScene::Draw()
{
    // --------------------------------------------
    // シャドウマップへの書き込みON
    // --------------------------------------------
    // 影に書き込む対象を描画
    m_ShadowMap.ShadowMapWriteBegin();

    // スライムを描画する
    // 描画処理にもステージの箱の一覧を渡している
    //slime.Draw(boxes);

    // ステージの描画 山本
    m_Stage.Draw();

    // シャドウに書き込むオブジェクトの描画
    this->GetObjectManager()->DrawShadow();


    // --------------------------------------------
    // シャドウマップへの書き込みOFF
    // --------------------------------------------
    m_ShadowMap.ShadowMapWriteEnd();

    // スカイドームの描画
    m_SkyDome.Draw();

    // --------------------------------------------
    // シャドウマップのバインド
    // --------------------------------------------
    m_ShadowMap.ShadowMapBind();
    //slime.Draw(boxes);
    m_Stage.Draw();

    // ObjectManager がミニマップを描く前に、このフレームの表示内容をそろえる。
    m_MiniMapItemPositions.clear();
    for (const WorldItem& item : m_Items)
    {
        if (!item.respawnTimeLeft)
        {
            m_MiniMapItemPositions.push_back(item.placement.position);
        }
    }
    if (!Game::HIDE_UI)
    {
        const auto* slimes = Master::mpGameManager->GetSlimeManager();
        slimes->CollectActivePositions(m_MiniMapSlimePositions);
        m_pMiniMap->SetCenterPos(m_pPlayer->GetPosition());
        m_pMiniMap->SetHorizontalAngle(m_Camera.GetYaw());
        m_pMiniMap->PreparePaintAreas(m_Stage.GetPaintMapRuns());
    }

    // --------------------------------------------
    // シャドウマップのバインド解除
    // --------------------------------------------
    m_ShadowMap.ShadowMapUnbind();

    m_Stage.DrawPaint();    // 落書きが影で見えづらくなってしまうので、影の影響を受けないようにする

    // --------------------------------------------
    // シャドウマップのバインド
    // --------------------------------------------
    m_ShadowMap.ShadowMapBind();
    Scene::Draw();

    // --------------------------------------------
    // シャドウマップのバインド解除
    // --------------------------------------------
    m_ShadowMap.ShadowMapUnbind();



    Master::mpGameManager->GetSlimeManager()->DrawPaintShots();
    VacuumTool::DrawLaunchGuide(*Master::mpGameManager->GetSlimeManager());
    DrawItems();
}

//*---------------------------------------------------------------------------------------
//*【?】プレイヤーと演出を終了し、シーンのリソースを解放する
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void GameScene::Finalize()
{
	// BGM停止
	//Master::mpSoundManager->StopBGM();

    if (m_pPlayer)
    {
        m_pPlayer->GetVacuumTool().Stop();
        m_pPlayer->SetDeleteFlag(true);
        m_pPlayer = nullptr;
    }
    if (m_pCountdown)
    {
        m_pCountdown->SetDeleteFlag(true);
        m_pCountdown = nullptr;
    }
    if (m_pMiniMap)
    {
        m_pMiniMap->SetDeleteFlag(true);
        m_pMiniMap = nullptr;
    }
    if (m_pSlimeCountUI)
    {
        m_pSlimeCountUI->SetDeleteFlag(true);
        m_pSlimeCountUI = nullptr;
    }    
    if (m_pGraffitiRateUI)
    {
        m_pGraffitiRateUI->SetDeleteFlag(true);
        m_pGraffitiRateUI = nullptr;
    }
    GetObjectManager()->DeleteAllIfNeeded();

    m_SkyDome.Finalize();

    // スライムプールを破棄
    Master::mpGameManager->GetSlimeManager()->DestroyPool();

    ClearItems();
    m_ShadowMap.Finalize();
}
