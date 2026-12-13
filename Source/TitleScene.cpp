#include "TitleScene.h"
#include "DxLib.h"
#include "Master.h"
#include "inputManager.h"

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

    // スライムの初期化と位置設定
    const VECTOR slimePosition = GetSlimePosition();
    mTitleModel.Initialize();
    mTitleModel.SetPosition(slimePosition);

    // タイトル用カメラを初期化する
    mTitleCamera.Initialize(slimePosition);
    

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

    Master::mpGameManager->GetSoundManager()->PlayBGM(SoundManager::BGM_TITLE);
}


void TitleScene::Update()
{
    UpdateHoverButton();

    // モデルのジャンプ演出を更新
    mTitleModel.Update();

    // カメラを水平方向に回転させる
    mTitleCamera.Update();

    // 基底クラスの更新処理を呼びだす
    Scene::Update();
}



// ホバーボタンの更新とシーン遷移
void TitleScene::UpdateHoverButton()
{
    m_GameStart.Update();
    m_ExplainGraph.Update();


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
    mTitleModel.Draw();


    // 基底クラスの更新処理を呼びだす
    Scene::Draw();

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

    // ステージを解放する
    mTitleStage.Finalize();

    // スカイドームの解放
    m_SkyDome.Finalize();

    // プールを解放
    Master::mpGameManager->GetSlimeManager()->DestroyPool();

    // BGM停止
    Master::mpGameManager->GetSoundManager()->StopBGM();
}