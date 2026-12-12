#include "SoundManager.h"
#include "DxLib.h"

//*---------------------------------------------------------------------------------------
//*【?】BGMの再生状態を初期化する。SEの再生状態はハンドルごとに確認する
//*
//* [引数] なし
//* [返値] なし
//*----------------------------------------------------------------------------------------
SoundManager::SoundManager()
	: mnNowPlayingBgm((SOUND_BGM)-1)  // 初期は何も再生されていない状態
{

}

SoundManager::~SoundManager()
{

}

void SoundManager::Initialize()
{
	// BGM の読み込み
	//LoadBGM(SOUND_BGM::BGM_TITLE, "Resource/BGM/maou_14_shining_star.mp3");

	// SE の読み込み

}


//*---------------------------------------------------------------------------------------
//*【?】読み込んだBGMとSEのサウンドハンドルを解放する
//*
//* [引数] なし
//* [返値] なし
//*----------------------------------------------------------------------------------------
void SoundManager::Finalize()
{
	// BGMの破棄
	for (auto it = mnBgmHandleList.begin(); it != mnBgmHandleList.end(); it++)
	{
		DeleteSoundMem(it->second);
	}

	// SEの破棄
	for (auto it = mnSeHandleList.begin(); it != mnSeHandleList.end(); it++)
	{
		DeleteSoundMem(it->second);
	}

	// シーン終了時にStopSEが呼ばれても、解放済みのハンドルを参照しないようにする。
	mnSeHandleList.clear();
}

void SoundManager::PlayBGM(SOUND_BGM bgm, bool isTop)
{
	// 現在再生されているBGMと同じ、かつ、最初からの再生ではないのであれば return する
	if (mnNowPlayingBgm == bgm && !isTop)
	{
		return;
	}

	for (auto it = mnBgmHandleList.begin(); it != mnBgmHandleList.end(); it++)
	{
		// 一致した種類のBGMがあれば
		if (it->first == bgm)
		{
			// BGMをループ再生
			PlaySoundMem(it->second, DX_PLAYTYPE_LOOP, isTop); // ループしつつバックグラウンド再生する
			// 現在の再生種類を更新
			mnNowPlayingBgm = bgm;
		}
	}
}

//*---------------------------------------------------------------------------------------
//*【?】SEの種類に対応するDxLibのサウンドハンドルを探す
//*
//* [引数]
//* se : 検索するSEの種類
//* 
//* [返値]
//* 読み込み済みのハンドル。見つからない場合は -1
//*----------------------------------------------------------------------------------------
int SoundManager::FindSEHandle(SOUND_SE se) const
{
	for (const auto& [type, handle] : mnSeHandleList)
	{
		if (type == se)
		{
			return handle;
		}
	}
	return -1;
}

//*---------------------------------------------------------------------------------------
//*【?】ゲームの処理を止めずに、指定したSEを1回再生する
//*
//* [引数] se : 再生するSEの種類
//* [返値] なし
//*----------------------------------------------------------------------------------------
void SoundManager::PlaySE(SOUND_SE se)
{
	const int handle = FindSEHandle(se);
	if (handle >= 0)
	{
		PlaySoundMem(handle, DX_PLAYTYPE_BACK);
	}
}

//*---------------------------------------------------------------------------------------
//*【?】指定したSEを、StopSEで停止するまで繰り返し再生する
//*
//* [引数] 
//* se : ループ再生するSEの種類
//* 
//* [返値] なし
//*----------------------------------------------------------------------------------------
void SoundManager::PlayLoopSE(SOUND_SE se)
{
	const int handle = FindSEHandle(se);
	if (handle < 0)
	{
		return;
	}

	// 停止中（0）の場合だけ開始する。毎フレーム呼ばれても再生位置をリセットしない。
	if (CheckSoundMem(handle) == 0)
	{
		PlaySoundMem(handle, DX_PLAYTYPE_LOOP);
	}
}

//*---------------------------------------------------------------------------------------
//*【?】再生中のSEのうち、指定した種類だけを停止する
//*
//* [引数] 
//* se : 停止するSEの種類
//* 
//* [返値] なし
//*----------------------------------------------------------------------------------------
void SoundManager::StopSE(SOUND_SE se)
{
	const int handle = FindSEHandle(se);
	if (handle < 0)
	{
		return;
	}

	// 再生中（1）の場合だけ停止する。ハンドルは残すので、次回も読み込み直さずに使える。
	if (CheckSoundMem(handle) == 1)
	{
		StopSoundMem(handle);
	}
}

void SoundManager::LoadBGM(SOUND_BGM bgm, std::string filename)
{
	bool check = false; // 重複して読み込んでいるかどうか
	for (auto it = mnBgmHandleList.begin(); it != mnBgmHandleList.end(); it++)
	{
		if (it->first == bgm)
		{
			check = true;
			break;
		}
	}

	// 重複して読み込まれていたら何もしない
	if (check)
	{
		return;
	}

	// ファイル読み込み
	int handle = LoadSoundMem(filename.c_str());
	if (handle == -1) // -1だと失敗
	{
		return;   // 読み込み失敗したら何もしない
	}

	// 読み込んだハンドルをリストに追加
	// 読み込ん札ハンドルと、タイプ（種類）を一緒に追加

	// std::pair の一個めの変数（種類）がfirst とされている
	// pair の一つ目の要素を表していた

	// strust
	// {
	//  SOUND_BGM bgm;
	// int handle;
	// }
	// が、std::pair<SOUND_BGM, int>

	mnBgmHandleList.push_back(std::pair<SOUND_BGM, int>(bgm, handle));
}


//*---------------------------------------------------------------------------------------
//*【?】SEを読み込み、種類とサウンドハンドルをセットで登録する
//*
//* [引数]
//* se       : 登録するSEの種類
//* filename : 音声ファイルのパス
//* 
//* [返値] なし
//*----------------------------------------------------------------------------------------
void SoundManager::LoadSE(SOUND_SE se, std::string filename)
{
	// 再生・停止するハンドルを1つに決められるよう、同じ種類の重複登録を防ぐ。
	if (FindSEHandle(se) >= 0)
	{
		return;
	}

	// ファイル読み込み
	int handle = LoadSoundMem(filename.c_str());
	if (handle == -1) // -1だと失敗
	{
		return;   // 読み込み失敗したら何もしない
	}

	mnSeHandleList.push_back(std::pair<SOUND_SE, int>(se, handle));
}

void SoundManager::StopBGM()
{
	for (auto it = mnBgmHandleList.begin(); it != mnBgmHandleList.end(); it++)
	{
		// 今現在再生しているBGMと比較させる
		if (it->first == mnNowPlayingBgm)
		{
			// BGMが再生されているかのif文
			//          もし再生されていたら
			if (CheckSoundMem(it->second))
			{
				StopSoundMem(it->second); // BGMの停止
				break;
			}

		}

	}
}