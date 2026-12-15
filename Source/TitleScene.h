#pragma once
#include "Scene.h" // シーン継承したいからインクルード
#include "HoverImageButton.h"
#include "Utility.h"

// タイトルで表示するモデル関係のインクルード
#include "TitleSlimeModel.h"

// タイトルで表示するステージ
#include "TitleStageModel.h"

// タイトル用カメラ（注視点を固定して回転させる）
#include "TitleCamera.h"

// スカイドーム
#include "Rendering/SkyDome.h"


// ホバーボタンのリソースパスを定義する名前空間
namespace  HoverImagePath
{
	static const std::string GameStartButton = "Resource/Button/game_start.png"; // ゲームスタートボタンの画像パス
	static const std::string ExplainButton = "Resource/Button/game_end.png";		 // 操作説明ボタンの画像パス

	static const std::string GameLogo = "Resource/UI/TitleLogo.png"; // ゲームのロゴ
}



class TitleScene : public Scene
{

public:

	TitleScene();
	virtual ~TitleScene();

	virtual void Initialize() override;
	virtual void Update() override;
	virtual void Draw() override;
	virtual void Finalize() override;

	// ホバーボタンの更新
	void UpdateHoverButton();
	void DrawLogo();


private:
	// タイトルで表示するオブジェクト関係
	TitleStageModel mTitleStage;

	TitleSlimeModel mTitleModel;

	// タイトル用カメラ（スライムの位置を注視し、水平に回転させる）
	TitleCamera mTitleCamera;
	//スカイドーム
	SkyDome m_SkyDome;

	// ホバーボタン関係 大谷
	HoverImageButton m_GameStart;
	HoverImageButton m_ExplainGraph;

	// タイトルのスライムの表示位置（奥行き）
	static constexpr float SLIME_POS_Z = 300.0f;

	// タイトルのスライムの表示位置を返す
	VECTOR GetSlimePosition() const;

	// ボタン位置の定数
	static constexpr int HOVER_BUTTON_X = Utility::SCREEN_WIDTH / 2 -400; // ボタン位置X
	static constexpr int HOVER_BUTTON_Y = 700; // ボタン位置Y
	static constexpr int BUTTON_DIST_Y = 150;  // ボタン同士の縦の距離

	static constexpr int LOGO_X = HOVER_BUTTON_X; // ロゴX
	static constexpr int LOGO_Y = 300;  // ロゴY


	// ---ホバーのサイズ ---
	// ボタンの通常時の拡大率を定義
	static constexpr float ButtonNormalScale = 0.3f;
	// ボタンのマウスホバー時の拡大率を定義
	static constexpr float ButtonHoverScale = 0.35f;


	// ロゴ関係
	int logoHandle = -1;
	float logoScale = 0.6f;



	// プレイヤー
	class PlayerObject* m_pPlayer;
	int m_PlayerScreen = -1;	// プレイヤーを表示するためのスクリーンのハンドル

	bool m_IsPrevHover = false;

	// プレイヤーの描画
	void DrawTitlePlayerAndSlime();
};
