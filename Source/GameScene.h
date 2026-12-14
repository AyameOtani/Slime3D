#pragma once
#include "Scene.h" // シーン継承したいからインクルード
#include "SlimeModel.h"
#include "Stage.h"
#include "Camera.h"
#include "PlayerObject.h"
#include "GameDefinitions.h"
#include "Rendering/ShadowMap.h"
#include "GameUI/GameUI_Countdown.h"
#include "GameUI/GameUI_MiniMap.h"
#include "GameUI/GameUI_SlimeCount.h"
#include "GameUI/GameUI_GraffitiRate.h"
#include "ItemSettings.h"
#include "Rendering/SkyDome.h"
#include <optional>

class GameScene : public Scene
{
public:
	GameScene();

	virtual ~GameScene();

	// スライムのモデルが読み込まれたか
	bool SlimeInitialize();

	// 初期化
	virtual void Initialize() override;
	// 更新
	virtual void Update() override;
	// 描画
	virtual void Draw() override;
	// 終了処理
	virtual void Finalize() override;

	// カメラシェイクの要求をする
	void RequestCameraShake(float duration, const VECTOR& strength) override
	{
		m_Camera.StartShake(duration, strength);
	}

private:
	void InitializeItems(const char* modelPath);
	void ClearItems();
	void SetActiveItem(std::optional<Game::Item::Type> type);
	void UpdatePlayerItemEffect();
	void AdvanceItemTimer(float deltaTime);
	void UpdateWorldItems(float deltaTime);
	void DrawItems() const;

	struct WorldItem
	{
		Game::Item::Placement placement;
		int effectHandle = -1;
		int graphHandle = -1; 
		std::optional<double> respawnTimeLeft; // 取得後の待ち時間（秒）。値がなければ配置中
	};

	std::vector<WorldItem> m_Items;
	int m_PlayerItemEffectHandle = -1;
	std::optional<Game::Item::Type> m_ActiveItem;
	double m_ItemTimeLeft = 0.0;

	// スライムを管理するオブジェクトを作る
	//SlimeModel slime;

	// プレイヤー
	PlayerObject *m_pPlayer;

	// ステージ  山本
	Stage m_Stage;

	// カメラ  山本
	Camera m_Camera;

	// シャドウマップ
	ShadowMap m_ShadowMap;
	//スカイドーム
	SkyDome m_SkyDome;

	// 地面や壁などに使う箱の一覧
   // 描画に加え、スライム側の処理にもこの一覧を渡す
	std::vector<Game::BoxCollider> boxes;


	GameUI_Countdown* m_pCountdown = nullptr;	// カウントダウンUI
	GameUI_MiniMap* m_pMiniMap = nullptr;		// ミニマップUI
	GameUI_SlimeCount* m_pSlimeCountUI = nullptr;		// 残りスライムUI
	GameUI_GraffitiRate* m_pGraffitiRateUI = nullptr;	// 落書き率UI
	std::vector<VECTOR> m_MiniMapItemPositions;		// ミニマップに表示するためのアイテムの座標群
	std::vector<VECTOR> m_MiniMapSlimePositions;	// ミニマップに表示するためのスライムの座標群
};
