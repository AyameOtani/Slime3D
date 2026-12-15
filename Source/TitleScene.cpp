#include "TitleScene.h"
#include "DxLib.h"
#include "Master.h"
#include "inputManager.h"
#include "PlayerObject.h"

namespace
{
    constexpr float PLAYER_CAMERA_POS_Z = -8.0f;
    constexpr float PLAYER_CAMERA_FOV = 30.0f;
    constexpr int PLAYER_SCREEN_GRAPH_X = 1450;
    constexpr int PLAYER_SCREEN_GRAPH_Y = 540;
    constexpr float PLAYER_SCREEN_GRAPH_SCALE = 1.0f;
    constexpr float SLIME_SCALE = 0.6f;
}

TitleScene::TitleScene()
    : Scene()     // 基底クラスのコンストラクタを呼び出しておく

    // メンバ変数として実体化されたボタンを初期化リストで初期化する
    , m_GameStart(
        HOVER_BUTTON_X,
        HOVER_BUTTON_Y,
        0.0f,
        HoverImagePath::GameStartButton,
        ButtonNormalScale,
        ButtonHoverScale
    )
    , m_ExplainGraph(
        HOVER_BUTTON_X,
        HOVER_BUTTON_Y + BUTTON_DIST_Y,
        0.0f,
        HoverImagePath::ExplainButton,
        ButtonNormalScale,
        ButtonHoverScale
    )
{

}


TitleScene::~TitleScene()
{
}


void TitleScene::Initialize()
{
    if (logoHandle >= 0)
    {
        DeleteGraph(logoHandle);
    }
    logoHandle = LoadGraph(HoverImagePath::GameLogo.c_str());


    // ステージを先に読み込む
    mTitleStage.Initialize();

    // タイトル用カメラを初期化する
    mTitleCamera.Initialize(GetSlimePosition());

    // スライムの初期化と位置設定
    // ※ スライムもプレイヤーと同様、専用スクリーンに描画するようにしたため、位置等を変更
    const VECTOR slimePosition = GetSlimePosition();
    mTitleModel.Initialize();
    mTitleModel.SetPosition(VGet(1.0f, -0.5f, 0.0f));
    mTitleModel.SetScale(SLIME_SCALE);


    // ============================================
    // プレイヤーのセットアップ
    // ============================================
    // プレイヤー専用の透明スクリーンをつくる
    m_PlayerScreen = MakeScreen(1200, 1000, TRUE);
    m_pPlayer = new PlayerObject();
    m_pPlayer->SetPosition(VGet(-1.0f, 0.0f, 0.0f));
    m_pPlayer->SetDirection(VGet(1.0f, 0.0f, -1.0f));
    m_pPlayer->Init();
    m_pPlayer->SetActive(false);    // 自動更新をさせない
    
    // ============================================
    // スカイドームのセットアップ
    // ============================================
    if (!m_SkyDome.Init("Resource/Sky/SkyDome.mv1"))
    {
        LogFileAdd("スカイドームの初期化失敗");
        assert(false);
    }
    //m_SkyDome.SetTexture("Resource/Sky/sky_35_2k.png");
    m_SkyDome.SetTexture("Resource/Sky/sky_10_2k.png");
    //m_SkyDome.SetTexture("Resource/Sky/sky_36_2k.png");
    
    
    Master::mpGameManager->GetSlimeManager()->Setup();
    Master::mpGameManager->GetSlimeManager()->ResetCaptureStats();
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
                spawn.position = VGet(0.0f, 30.0f, 300.0f);
                spawn.position = VAdd(spawn.position, randPos);

                spawn.type = SlimeDef::SLIME_TYPE::NORMAL;
                if (i % 2 == 0)
                {
                    spawn.type = SlimeDef::SLIME_TYPE::JUMP;
                }
                if (i % 4 == 0)
                {
                    spawn.type = SlimeDef::SLIME_TYPE::SHOOTING;
                }
                Master::mpGameManager->GetSlimeManager()->SpawnSlime(spawn);
            }
        };
    spawnGroup(SlimeDef::SLIME_SPLIT_PHASE::PHASE_3, 60);
    spawnGroup(SlimeDef::SLIME_SPLIT_PHASE::PHASE_2, 10);
    spawnGroup(SlimeDef::SLIME_SPLIT_PHASE::PHASE_1, 5);
    spawnGroup(SlimeDef::SLIME_SPLIT_PHASE::PHASE_0, 3);

    //Master::mpGameManager->GetSoundManager()->PlayBGM(SoundManager::BGM_TITLE);
}


void TitleScene::Update()
{
    UpdateHoverButton();

    // モデルのジャンプ演出を更新
    mTitleModel.Update();

    // カメラを水平方向に回転させる
    mTitleCamera.Update();

    // プレイヤーのタイトル用更新
    float deltaTime =  Master::mpGameManager->GetTimeManager()->get_DeltaTime();
    m_pPlayer->UpdateTitle(deltaTime);

    // 基底クラスの更新処理を呼びだす
    Scene::Update();
}



// ホバーボタンの更新とシーン遷移
void TitleScene::UpdateHoverButton()
{
    m_GameStart.Update();
    m_ExplainGraph.Update();

    const bool isClicked = m_GameStart.IsClicked() || m_ExplainGraph.IsClicked();
    if (isClicked)
    {
        //
        // クリックサウンドの再生
        //
        Master::mpGameManager->GetSoundManager()->PlaySE(SoundManager::SE_DECISION);
    }
    const bool isHover = m_GameStart.GetIsHover() || m_ExplainGraph.GetIsHover();
    if (isHover && !m_IsPrevHover)
    {
        //
        // クリックサウンドの再生
        //
        Master::mpGameManager->GetSoundManager()->PlaySE(SoundManager::SE_CURSOR_MOVE);
    }
    m_IsPrevHover = isHover;

    // ゲーム開始ボタン
    if (m_GameStart.IsClicked())
    {
        Master::mpGameManager->GetSceneManager()
            ->SetNextScene(SceneManager::SCENE_TYPE::SCENE_GAME);
    }
    // 説明ボタン
    else if (m_ExplainGraph.IsClicked())
    {
        Master::mpGameManager->GetSceneManager()
            ->SetNextScene(SceneManager::SCENE_TYPE::SCENE_EXPLAIN);
    }
}

void TitleScene::DrawLogo()
{
    // 2D描画はZバッファを使わずに手前へ描画しています
    SetUseZBufferFlag(FALSE);
    SetWriteZBufferFlag(FALSE);

    // プレイヤーを画面右側に表示
    if (m_PlayerScreen >= 0)
    {
        DrawRotaGraph(PLAYER_SCREEN_GRAPH_X, PLAYER_SCREEN_GRAPH_Y, PLAYER_SCREEN_GRAPH_SCALE, 0.0f, m_PlayerScreen, TRUE);
    }

    if (logoHandle >= 0)
    {
        DrawRotaGraph(LOGO_X, LOGO_Y, logoScale, 0.0f, logoHandle, TRUE);
    }

    // ボタン描画
    m_GameStart.Draw();
    m_ExplainGraph.Draw();

    SetUseZBuffer3D(TRUE);
    SetWriteZBuffer3D(TRUE);
}


void TitleScene::Draw()
{
    // 3D描画用にZバッファを有効化する
    SetUseZBuffer3D(TRUE);
    SetWriteZBuffer3D(TRUE);


    // スカイドームの描画
    m_SkyDome.Draw();

    // ステージを先に描画し、その上にスライムを描画する
    mTitleStage.Draw();

    // タイトル用モデルの描画
    // 専用のスクリーンに描画するため、ここではDrawを行わないように
    //mTitleModel.Draw();


    // 基底クラスの更新処理を呼びだす
    Scene::Draw();

    // プレイヤーとスライム専用のスクリーンに描画
    DrawTitlePlayerAndSlime();

    DrawLogo(); //UI系統を描画
}


// タイトルのスライムの表示位置
VECTOR TitleScene::GetSlimePosition() const
{
    return VGet(0.0f, 0.0f, SLIME_POS_Z);
}


void TitleScene::Finalize()
{
    if (logoHandle >= 0)
    {
        DeleteGraph(logoHandle);
        logoHandle = -1;
    }

    if (m_pPlayer)
    {
        m_pPlayer->GetVacuumTool().Stop();
        m_pPlayer->SetDeleteFlag(true);
        m_pPlayer = nullptr;
    }

    if (m_PlayerScreen >= 0)
    {
        DeleteGraph(m_PlayerScreen);
        m_PlayerScreen = -1;
    }

    // ステージを解放する
    mTitleStage.Finalize();

    // スカイドームの解放
    m_SkyDome.Finalize();

    // プールを解放
    Master::mpGameManager->GetSlimeManager()->DestroyPool();

    // BGM停止
    Master::mpGameManager->GetSoundManager()->StopBGM();
}

// プレイヤーの描画（ロゴの横あたりに）
void TitleScene::DrawTitlePlayerAndSlime()
{
    if (!m_pPlayer || m_PlayerScreen < 0) return;

    // 現在の描画先を保存
    int oldScreen = GetDrawScreen();

    // プレイヤー専用スクリーンに切り替え
    SetDrawScreen(m_PlayerScreen);
    ClearDrawScreen();

    SetUseZBuffer3D(TRUE);
    SetWriteZBuffer3D(TRUE);

    // プレイヤー専用のカメラを設定
    SetupCamera_Perspective(PLAYER_CAMERA_FOV * DX_PI_F / 180.0f);
    SetCameraNearFar(0.1f, 100.0f);

    SetCameraPositionAndTarget_UpVecY(
        VGet(0.0f, 1.0f, PLAYER_CAMERA_POS_Z), // カメラ位置（ちょっと離す）
        VGet(0.0f, 1.0f, 0.0f)   // 注視点
    );

    // 現在の光の方向を保存
    const VECTOR oldLightDirection = GetLightDirection();

    // タイトルキャラクター専用の光の方向
    SetLightDirection(VGet(-0.4f, -0.4f, 1.0f));

    // ぷれいやー
    m_pPlayer->Draw();

    // スライムの描画
    mTitleModel.Draw();


    // 元の光の方向に戻す
    SetLightDirection(oldLightDirection);


    // 描画先を元に戻す
    SetDrawScreen(oldScreen);

    // タイトルカメラに戻すあ
    mTitleCamera.Apply();
}