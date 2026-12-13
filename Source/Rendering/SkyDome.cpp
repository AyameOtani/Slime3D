#include "SkyDome.h"
#include "Dxlib.h"
#include "../Utility.h"
#include "../Master.h"

//*---------------------------------------------------------------------------------------
//*【?】初期化
//*
//* [引数] 
//* modelPath : スカイドーム用のモデルパス
//* 
//* [返値] 
//* 初期化に成功したか 
//*----------------------------------------------------------------------------------------
bool SkyDome::Init(const char* modelPath)
{
	m_ModelHandle = MV1LoadModel(modelPath);
	if (m_ModelHandle == -1)
	{
		Helper::Debug::ErrorMessage(L"スカイドームのモデルが読み込めませんでした", L"SkyDome::Init");
		return false;
	}

	// 深度バッファへの書き込みを無効化
	MV1SetWriteZBuffer(m_ModelHandle, FALSE);

	// 球体の内側も描画できるようにするため、かリングをオフに
	const int meshCount = MV1GetMeshNum(m_ModelHandle);
	for (int i = 0; i < meshCount; ++i)
	{
		MV1SetMeshBackCulling(m_ModelHandle, i, DX_CULLING_NONE);
	}

	return true;
}


//*---------------------------------------------------------------------------------------
//*【?】びょうが
//*
//* [引数] なし
//* [返値] なし
//*----------------------------------------------------------------------------------------
void SkyDome::Draw() const
{
	if (m_ModelHandle == -1)return;

	// カメラの位置に追従
	MV1SetPosition(m_ModelHandle, GetCameraPosition());

	// 空にライトの影響を与えない
	SetUseLighting(FALSE);

	MV1DrawModel(m_ModelHandle);

	// 現在のゲームのライティング設定に戻す
	SetUseLighting(TRUE);
}

//*---------------------------------------------------------------------------------------
//*【?】モデルの解放
//*
//* [引数] なし
//* [返値] なし
//*----------------------------------------------------------------------------------------
void SkyDome::Finalize()
{
	if (m_ModelHandle >= 0)
	{
		MV1DeleteModel(m_ModelHandle);
		m_ModelHandle = -1;
	}
}


//*---------------------------------------------------------------------------------------
//*【?】テクスチャを設定する（モデルに設定されたテクスチャから変えたい場合）
//*
//* [引数] 
//* path : 設定するテクスチャのパス 
//* [返値] なし
//*----------------------------------------------------------------------------------------
void SkyDome::SetTexture(const char* path)
{
	int skyTexHandle = Master::mpGameManager->GetResourceManager()->LoadGraphics(path);
	if (skyTexHandle == -1)return;
	int texIndex = MV1GetMaterialDifMapTexture(m_ModelHandle, 0);
	MV1SetTextureGraphHandle(m_ModelHandle, texIndex, skyTexHandle, FALSE);
}