#pragma once
#include "DxLib.h"
#include <array>
#include <string>
#include <vector>

class SoundManager
{
public:   // enum, struct などの定義

	enum SOUND_BGM  // BGMの種類
	{
		BGM_TITLE = 0,  // タイトル用のBGM
		// 増やしても良い
		BGM_STAGE01,  // ステージ用のBGM
	};

	enum SOUND_SE  // SEの種類
	{
		SE_DECIDE = 0,  // 決定音
		// 増やしても良い


		// プレイヤー
		SE_PLAYER_JUMP,
		SE_PLAYER_LAND,

		// スライム
		SE_SLIME_JUMP,
		SE_SLIME_LAND,
		SE_SLIME_SHOT,
		SE_SLIME_SHOT_HIT,
		SE_SLIME_SPLIT,

		// 吸引ツール
		SE_VACUUM,
		SE_VACUUM_OMNI,  // 全周バキュームの吸引中
		SE_VACUUM_LAUNCH,
		SE_VACUUM_CAPTURE,  

		// アイテム
		SE_ITEM_GET,

		// システム
		SE_DECISION, 
		SE_CURSOR_MOVE,	

		SE_NUM
	};

public:  // 公開

	SoundManager();
	~SoundManager();

	// 初期化
	void Initialize();

	// 終了処理
	void Finalize();

public:   // サウンド再生系  こっちは関数

	// BGM再生
	// SOUND_BGM... 鳴らしたいBGMの種類
	// isTop... 最初から再生するかどうか
	// bool isTop = true -> デフォルト引数と呼ばれる書き方。館数を呼びだす際に渡さなくても認識される。
	void PlayBGM(SOUND_BGM bgm, bool isTop = true);

	// 指定した2DのSEを1回再生する
	void PlaySE(SOUND_SE se);

	// 指定した2DのSEを繰り返し再生する。再生中に呼び直しても先頭に戻らない
	void PlayLoopSE(SOUND_SE se);

	// BGMの読み込み
	void LoadBGM(SOUND_BGM bgm, std::string filename);

	// SEの読み込み
	void LoadSE(SOUND_SE se, std::string filename);

	// 指定したSEの音源を読み込めているか調べる
	bool IsSELoaded(SOUND_SE se) const;

	// BGMの停止
	void StopBGM();

	// 単発・ループを問わず、指定したSEだけを停止する
	void StopSE(SOUND_SE se);


	//*******************************************************
	// 3Dサウンド用
	//*******************************************************

	// 3Dサウンドの読み込み（モノラルの方が良さそう）
	void LoadSE3D(SOUND_SE se, std::string filename);

	// 3Dサウンドの再生
	void PlaySE3D(SOUND_SE se, const VECTOR& position, float radius);

	// リスナーの更新
	void UpdateListener(const VECTOR& position, const VECTOR& forward);

private:
	struct SEData
	{
		int handle = -1;	// ハンドル
		bool is3D = false;	// 3Dかどうか
	};

	SEData* GetSEData(SOUND_SE se);
	void LoadSEInternal(SOUND_SE se, const std::string& filename, bool is3D);

private:  // メンバ変数

	SOUND_BGM mnNowPlayingBgm;  // 現在再生されているBGMの種類

	// よみこんだBGMハンドルのリスト
	std::vector<std::pair<SOUND_BGM, int>> mnBgmHandleList;

	std::array<SEData, SE_NUM> m_SEDataList;
	VECTOR m_ListenerPosition;		// リスナーの位置
};
