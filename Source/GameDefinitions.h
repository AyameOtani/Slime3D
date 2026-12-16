#pragma once
#include "Dxlib.h"

//////////////////////////////////////////////////////////////////////////////////////////
//
//		ゲーム用データ定義名前空間
// 
//////////////////////////////////////////////////////////////////////////////////////////
namespace Game
{
	static constexpr float SHADOW_SIZE_X = 4096.0f;
	static constexpr float SHADOW_SIZE_Y = 4096.0f;
	static constexpr bool HIDE_UI = false;	// UI表示しないか

	struct BoxCollider
	{
		VECTOR minPos;
		VECTOR maxPos;
		unsigned int color;
	};

	/// @brief 塗る色
	enum class PAINT_COLOR { RED, BLUE, GREEN, RAINBOW };

	/// @brief 衝突した面データ
	struct SurfaceHit
	{
		int triangleId;
		VECTOR point;	
		VECTOR normal;
	};

	// ミニマップで塗りを集計・描画する区画の一辺（ワールド単位）
	inline constexpr float PAINT_MAP_TILE_SIZE = 1.0f;
	static_assert(PAINT_MAP_TILE_SIZE > 0.0f);

    struct PaintMapRun
    {
        int z;       // 区画の行番号
        int firstX;  // 連続して塗られた区画の両端（どちらも含む）
        int lastX;
    };

	/// @brief 塗る範囲
	struct PaintCoverage
	{
		double dirtyArea;		// 塗った範囲
		double paintableArea;	// 塗ることが可能な範囲
	};


	/// @brief 吸引ツールの性能
	struct SuctionSettings
	{
		static constexpr float DEFAULT_PULL_SPEED = 14.0f;

		float range = 8.0f;			// ノズルから前方への距離
		float halfHeight = 0.5f;	// ノズルを中心とした上下の幅
		float paintExtraDepth = 0.85f;	// 床・斜面の落書きにだけ追加する下方向の幅
		float pullSpeed = DEFAULT_PULL_SPEED;
		float paintAreaPerSecond = 70.0f;	// 1秒間に吸い取る落書きの面積（ワールド座標の単位）
	};

	/// @brief 吸い込み口用
	struct SuctionInput
	{
		bool active = false;
		bool firePressed = false;
		bool omnidirectional = false;
		float cosHalfAngleSq = 0.25f;	// 通常の扇形半角60度の余弦の二乗
		SuctionSettings settings{};
		VECTOR launchVelocity{};		// 射出ボタンを押した瞬間の初速度

		VECTOR nozzle					// ノズル先端のワールド座標
			= VGet(0.0f, 0.0f, 0.0f);

		VECTOR forward					// ノズルが向く単位ベクトル
			= VGet(0.0f, 0.0f, 0.0f);

		VECTOR up = VGet(0, 1, 0);		// 吸引の扇形に垂直な単位ベクトル。全周吸引は鉛直上向き

		VECTOR grip					// ノズルの付け根
			= VGet(0.0f, 0.0f, 0.0f);

	};


	// ---------------------------------------------------------------------------------------
	// 
	//		スライム用定義
	// 
	// ---------------------------------------------------------------------------------------
	namespace Slime
	{
		// ================================
		// 列挙体
		// ================================

		/// @brief スライムの種類
		/// ※ 移動が早いやつとか、吸い込みにくいやつとか、種類を増やしたい場合
		enum class SLIME_TYPE
		{
			NORMAL,		// 通常
			JUMP,		// ジャンプするやつ
			SHOOTING,	// ペイント弾を撃ってくるやつ
			NUM
		};

		// シューター型の調整値。距離はワールド単位、時間は秒。
		namespace Shooter
		{
			constexpr float MOVE_SPEED_SCALE = 0.6f;
			constexpr float RANGE = 30.0f;
			constexpr int BURST_COUNT = 3;
			constexpr float SHOT_INTERVAL = 0.25f;
			constexpr float MIN_COOLDOWN = 3.0f;
			constexpr float MAX_COOLDOWN = 5.0f;
			constexpr float PAINT_RADIUS_SCALE = 2.0f;
			static_assert(BURST_COUNT > 0 && SHOT_INTERVAL > 0.0f);
		}

		/// @brief 分裂の段階
		enum class SLIME_SPLIT_PHASE
		{
			PHASE_0,	// 分裂していない状態
			PHASE_1,	// １段階目
			PHASE_2,	// ２段階目
			PHASE_3,	// ３段階目

			NUM,
		};

		/// @brief スライムのステート
		enum class SlimeState
		{
			Free,       // 自分で移動・ジャンプ・発射できる
			Sucked,     // 掃除機に吸われている
			Launched,   // 掃除機から射出された
			Stunned,	// 気絶状態
			Held,         // ノズルで保持中
			SplitPending, // 更新後の分裂待ち
			Scattered,    // 分裂直後の飛散中
			Captured,	// 回収された 
		};


		// ================================
		// 構造体
		// ================================

		/// @brief スライムのサイズごとのデータ
		struct SlimeSizeDefinition
		{
			float radius = 0.0f;
			float moveSpeed = 0.0f;
			float mergeDelay = 0.0f;
			float jumpInterval = 0.0f; // ジャンプ型が着地してから次に跳ぶまでの秒数
		};

		/// @brief スライムの固定定義データ
		struct SlimeDefinition
		{
			// スライムのサイズ分持つ
			SlimeSizeDefinition 
				sizes[static_cast<unsigned>(SLIME_SPLIT_PHASE::NUM)];	
		};

		/// @brief 実行時に変化するデータ
		struct SlimeRuntime
		{
			VECTOR velocity					// 移動速度
				= VGet(0.0f, 1.0f, 0.0f);
			VECTOR groundNormal				// 地面の法線
				= VGet(0.0f, 1.0f, 0.0f);
			float radius = 0.0f;			// 現在の半径
			float mergeCooldown = 0.0f;		// 合体できるまでの残り時間
			float actionElapsed = 0.0f;		// この個体が次にジャンプ・発射などを行うまでの経過時間
			bool isGrounded = false;		// 接地状態
			float wanderTurnRemaining = 0.0f; // 次に歩く向きを選ぶまでの残り秒数
			int color = 1;					// 0=虹（最大サイズのみ）、1=赤、2=青、3=緑
			
			SlimeState state				// 状態
				= SlimeState::Free;

			SLIME_TYPE type					// スライムの種類
				= SLIME_TYPE::NORMAL;		
			
			SLIME_SPLIT_PHASE splitPhase	// 現在の分裂段階
				= SLIME_SPLIT_PHASE::PHASE_0;	
		};


		/// @brief スライムを出現させるためのパラメータ
		struct SlimeSpawnParams
		{
			Slime::SLIME_TYPE type = Slime::SLIME_TYPE::NORMAL;	// スライムの種類
			Slime::SLIME_SPLIT_PHASE splitPhase					// 分裂状態
				= Slime::SLIME_SPLIT_PHASE::PHASE_0;
			int color = 1;										// 子は0でランダム、1=赤、2=青、3=緑。最大サイズは常に虹。

			VECTOR position = VGet(0.0f, 0.0f, 0.0f);			// 位置
			VECTOR direction = VGet(0.0f, 0.0f, 1.0f);			// 向き
		};
	}
}