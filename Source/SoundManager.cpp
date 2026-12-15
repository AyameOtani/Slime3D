#include "SoundManager.h"
#include <cmath>

//*---------------------------------------------------------------------------------------
//*【?】BGMの再生状態を初期化する。SEの再生状態はハンドルごとに確認する
//*
//* [引数] なし
//* [返値] なし
//*----------------------------------------------------------------------------------------
SoundManager::SoundManager()
	: mnNowPlayingBgm((SOUND_BGM)-1)  // 初期は何も再生されていない状態
	, m_SEDataList()
	, m_ListenerPosition({})
{

}

SoundManager::~SoundManager()
{

}

//*---------------------------------------------------------------------------------------
//*【?】ゲームで使用するBGMとSEを起動時に読み込む
//*
//* [引数] なし
//* [返値] なし
//*----------------------------------------------------------------------------------------
void SoundManager::Initialize()
{
	// BGM の読み込み
	//LoadBGM(SOUND_BGM::BGM_TITLE, "Resource/BGM/maou_14_shining_star.mp3");
	LoadBGM(SOUND_BGM::BGM_STAGE01, "Resource/Sound/BGM/Stage1-1.mp3");
	LoadBGM(SOUND_BGM::BGM_TITLE,"Resource/Sound/BGM/Title3.mp3");

	// SE の読み込み
	//LoadSE(SOUND_SE::SE_PLAYER_JUMP, "Resource/Sound/Player/jump.mp3");
	//LoadSE(SOUND_SE::SE_PLAYER_LAND, "Resource/Sound/Player/tyakuti.mp3");
	LoadSE3D(SOUND_SE::SE_SLIME_JUMP, "Resource/Sound/Slime/haneru.mp3");
	LoadSE3D(SOUND_SE::SE_SLIME_LAND, "Resource/Sound/Slime/tyakuti.mp3");
	LoadSE3D(SOUND_SE::SE_SLIME_SHOT, "Resource/Sound/Slime/shot.wav");
	LoadSE3D(SOUND_SE::SE_SLIME_SHOT_HIT, "Resource/Sound/Slime/shotHit.mp3");
	LoadSE3D(SOUND_SE::SE_SLIME_SPLIT, "Resource/Sound/Player/split.wav");
	LoadSE(SOUND_SE::SE_VACUUM, "Resource/Sound/Player/suction.wav");
	LoadSE(SOUND_SE::SE_VACUUM_OMNI, "Resource/Sound/Player/omniSuction.wav");

	LoadSE3D(SOUND_SE::SE_VACUUM_LAUNCH, "Resource/Sound/Player/eject.wav");
	LoadSE3D(SOUND_SE::SE_VACUUM_CAPTURE, "Resource/Sound/Slime/capture.wav");
	LoadSE3D(SOUND_SE::SE_ITEM_GET, "Resource/Sound/Item/itemGet.wav");

	LoadSE(SOUND_SE::SE_DECISION, "Resource/Sound/System/ketei.mp3");
	LoadSE(SOUND_SE::SE_CURSOR_MOVE, "Resource/Sound/System/ka-soru.mp3");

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

	// 2D・3Dともに同じ配列で管理し、読み込んだハンドルだけを解放する。
	for (auto& data : m_SEDataList)
	{
		if (data.handle >= 0)
		{
			DeleteSoundMem(data.handle);
			data = {};
		}
	}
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
//*【?】SE番号が配列の範囲内か確認し、対応する登録先を取得する
//*
//* [引数] 
//* se : 検索するSEの種類
//* [返値] 登録先のアドレス。無効な番号の場合は nullptr
//*----------------------------------------------------------------------------------------
SoundManager::SEData* SoundManager::GetSEData(SOUND_SE se)
{
	const auto index = static_cast<std::size_t>(se);
	if (index >= m_SEDataList.size())
	{
		return nullptr;
	}
	return &m_SEDataList[index];
}

//*---------------------------------------------------------------------------------------
//*【?】指定したSEの読み込みが成功しているか調べる
//*
//* [引数] se : 確認するSEの種類
//* [返値]
//* true  : 有効なハンドルがある
//* false : 無効な番号、未登録、または読み込み失敗
//*----------------------------------------------------------------------------------------
bool SoundManager::IsSELoaded(SOUND_SE se) const
{
	const auto index = static_cast<std::size_t>(se);
	return index < m_SEDataList.size() && m_SEDataList[index].handle >= 0;
}

//*---------------------------------------------------------------------------------------
//*【?】SEの再生
//*
//* [引数] 
//* se : 再生するSEの種類
//* [返値] なし
//*----------------------------------------------------------------------------------------
void SoundManager::PlaySE(SOUND_SE se)
{
	const auto* data = GetSEData(se);
	if (data && data->handle >= 0 && !data->is3D)
	{
		PlaySoundMem(data->handle, DX_PLAYTYPE_BACK);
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
	const auto* data = GetSEData(se);
	if (!data || data->handle < 0 || data->is3D)
	{
		return;
	}

	// 停止中なら再生する
	if (CheckSoundMem(data->handle) == 0)
	{
		PlaySoundMem(data->handle, DX_PLAYTYPE_LOOP);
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
	const auto* data = GetSEData(se);
	if (!data || data->handle < 0)
	{
		return;
	}

	// 再生中かどうかを確かめ、再生中なら止める
	if (CheckSoundMem(data->handle) == 1)
	{
		StopSoundMem(data->handle);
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
	LoadSEInternal(se, filename, false);
}

//*---------------------------------------------------------------------------------------
//*【?】2D・3Dの読み込みと、同じSE番号への重複登録の防止をまとめて行う
//*
//* [引数]
//* se       : 登録するSEの種類
//* filename : 音声ファイルのパス
//* is3D     : true で3D用、false で2D用のハンドルを作成する
//* [返値] なし
//*----------------------------------------------------------------------------------------
void SoundManager::LoadSEInternal(SOUND_SE se, const std::string& filename, bool is3D)
{
	auto* data = GetSEData(se);
	if (!data || data->handle >= 0)
	{
		return;
	}

	// 3D設定はDxLib全体に影響する。読み込みに失敗した場合も、次のSEやBGM用に戻す。
	if (is3D && SetCreate3DSoundFlag(TRUE) < 0)
	{
		return;
	}
	const int handle = LoadSoundMem(filename.c_str());
	if (is3D)
	{
		SetCreate3DSoundFlag(FALSE);
	}

	if (handle < 0)
	{
		LogFileAdd(("SEの読み込みに失敗しました: " + filename).c_str());
		return;
	}
	*data = { handle, is3D };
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


//*---------------------------------------------------------------------------------------
//*【?】位置や距離によって聞こえ方が変わるSEを登録する
//*
//* [引数]
//* se       : 登録するSEの種類
//* filename : 音声ファイルのパス
//* [返値] なし
//*----------------------------------------------------------------------------------------
void SoundManager::LoadSE3D(SOUND_SE se, std::string filename)
{
	LoadSEInternal(se, filename, true);
}

//*---------------------------------------------------------------------------------------
//*【?】3Dサウンドの再生
//*
//* [引数]
//* se       : LoadSE3Dで登録したSEの種類
//* position : 音源のワールド座標
//* radius   : 音が届く距離
//* 
//* [返値] なし
//*----------------------------------------------------------------------------------------
void SoundManager::PlaySE3D(SOUND_SE se, const VECTOR& position, float radius)
{
	const auto* data = GetSEData(se);
	if (!data || data->handle < 0 || !data->is3D || !std::isfinite(radius) || radius <= 0.0f)
	{
		return;
	}

	// リスナー位置から離れていたら、再生しない
	const float distanceSq = VSquareSize(VSub(position, m_ListenerPosition));
	if (!std::isfinite(distanceSq) || distanceSq >= radius * radius)
	{
		return;
	}

	// 同じSEが複数の場所で鳴っても、再生中の音が移動しないよう次の1回だけに設定する
	const int handle = data->handle;
	if (SetNextPlay3DPositionSoundMem(position, handle) < 0 ||
		SetNextPlay3DRadiusSoundMem(radius, handle) < 0)
	{
		return;
	}
	PlaySoundMem(handle, DX_PLAYTYPE_BACK);
}

//*---------------------------------------------------------------------------------------
//*【?】3Dサウンドを聞く位置と向きを、プレイヤーとカメラに合わせる
//*
//* [引数]
//* position : リスナーのワールド座標
//* forward  : カメラの前方向
//* [返値] なし
//*----------------------------------------------------------------------------------------
void SoundManager::UpdateListener(const VECTOR& position, const VECTOR& forward)
{
	constexpr float MIN_HORIZONTAL_LENGTH_SQ = 0.000001f;
	if (!std::isfinite(VSquareSize(position)) || !std::isfinite(VSquareSize(forward)) ||
		forward.x * forward.x + forward.z * forward.z < MIN_HORIZONTAL_LENGTH_SQ)
	{
		return;
	}

	// 前方位置
	const VECTOR frontPosition = VAdd(position, VNorm(forward));
	if (Set3DSoundListenerPosAndFrontPos_UpVecY(position, frontPosition) == 0)
	{
		m_ListenerPosition = position;
	}
}