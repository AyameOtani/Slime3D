#pragma once
#include <cassert>
#include <string>
#include <algorithm>
#include <cmath>
#include <random>

// プログラム内で共通して使用する関数定義などをここに記述しておく
//　関数なども記述していく

#define INT_CAST(x)		(static_cast<int>(x))		// intにキャスト
#define UINT_CAST(x)	(static_cast<unsigned>(x))	// unsignedにキャスト
#define FLOAT_CAST(x)	(static_cast<float>(x))		// floatにキャスト
#define DOUBLE_CAST(x)	(static_cast<double>(x))	// doubleにキャスト


class Utility
{
public: // 定数定義
    static const bool IS_DEBUG = false;	// Imguiを表示するか

	static const int SCREEN_WIDTH = 1920;  // 画面の幅
	static const int SCREEN_HEIGHT = 1080; // 画面の高さ
};


//////////////////////////////////////////////////////////////////////////////////////////
//
// [補助ツール群]
// イージング関数や、文字変換、デバッグ用のヘルパーをまとめています。
// 
//////////////////////////////////////////////////////////////////////////////////////////
namespace Helper
{
    //-----------------------------------------
    /*       数学関係補助    */
    //-----------------------------------------
    namespace Math
    {
        /* デグリーからラジアンに変換 */
        inline float DegToRad(float deg) { return deg * (static_cast<float>(DX_PI_F) / 180.0f); }

        /* ラジアンからデグリーに変換 */
        inline float RadToDeg(float rad) { return rad * (180.0f / static_cast<float>(DX_PI_F)); }

        /* 値を指定範囲内に制限する */
        inline float Clamp(float value, float min, float max) { return std::clamp(value, min, max); }
        
        /* 線形補間 */
        inline float Lerp(float start, float end, float t) { return (1 - t) * start + t * end; }

        /* 補間の始点と終点を滑らかにする */
        inline float SmoothStep(float t)
        {
            t = std::clamp(t, 0.0f, 1.0f);
            return t * t * (3.0f - 2.0f * t);
        }

        /* 指定範囲の乱数取得（rand()なので精度は...）
        ※ なるべくxメルセンヌ・ツイスタの乱数生成を使用した方が良い */
        inline float RandRange(float _min, float _max)
        {
            float r = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
            return _min + r * (_max - _min);
        }

        // intばーじょん
        inline int RandRange(int _min, int _max)
        {
            static std::mt19937 engine(std::random_device{}());
            std::uniform_int_distribution<int> dist(_min, _max);
            return dist(engine);
        }

        /* ラジアンを -π ～ π の範囲に収める 大谷追加*/
        inline float WrapRadian(float rad)
        {
            return std::remainder(rad, 2.0f * static_cast<float>(DX_PI_F));
        }
    };

    //-----------------------------------------
    /*       DxLib専用 数学関係補助    */
    //-----------------------------------------
    namespace DxLib_Math
    {
        /* すべて 0 にして返す */
        inline VECTOR VEC_AllZero() { return VGet(0.0f, 0.0f, 0.0f); };
        
        /* すべて 1 にして返す */
        inline VECTOR VEC_AllOne() { return VGet(1.0f, 1.0f, 1.0f); };
        
        /* VECTOR用の線形補間 */
        inline VECTOR VEC_Lerp(const VECTOR& a, const VECTOR& b, float t) { return VAdd(a, VScale(VSub(b, a), t)); }

        /* VECTORにスカラー設定 */
        inline VECTOR VEC_GetScalar(const float scl) { return VGet(scl, scl, scl); }

        /* 反射 */
        inline VECTOR VEC_Reflect(const VECTOR& inVec, const VECTOR& normal) {
            return VSub(inVec, VScale(normal, (2.0f * VDot(inVec, normal))));
        }
    };

    //-----------------------------------------
    /*      イージング関数    */
    // 参考サイト：https://easings.net/ja
    // In : 加速
    // Out : 減速
    //-----------------------------------------
    namespace Easing
    {
        /// <summary>
        /// イージングの種類
        /// </summary>
        enum class EASE_TYPE
        {
            IN_QUAD,
            IN_CUBIC,
            IN_QUART,
            IN_QUINT,
            IN_SIN,

            OUT_QUAD,
            OUT_CUBIC,
            OUT_QUART,
            OUT_QUINT,
            OUT_SIN,

            OUT_BACK,

            OUT_BOUNCE
        };

        // --------------------------------------
        //                  加速 
        // --------------------------------------

        // 軽い加速
        inline float EaseInQuad(float _t) {
            return _t * _t;
        }

        // 強い加速
        inline float EaseInCubic(float _t) {
            return _t * _t * _t;
        }

        // かなり強い加速
        inline float EaseInQuart(float _t) {
            return _t * _t * _t * _t;
        }

        // 超強い加速
        inline float EaseInQuint(float _t) {
            return _t * _t * _t * _t * _t;
        }

        // 自然な加速
        inline float EaseInSine(float _t) {
            return 1.0f - cosf((_t * DX_PI_F) / 2.0f);
        }


        // --------------------------------------
        //                  減速
        // --------------------------------------

        // ヒュッ...シュタッって感じ
        // 2乗
        inline float EaseOutQuad(float _t) {
            float invT = 1.0f - _t;
            return 1.0f - (invT * invT);
        }

        // 3乗
        inline float EaseOutCubic(float _t) {
            float invT = 1.0f - _t;
            return 1.0f - (invT * invT * invT);
        }

        // 4乗
        inline float EaseOutQuart(float _t) {
            float invT = 1.0f - _t;
            return 1.0f - (invT * invT * invT * invT);
        }

        // 5乗
        inline float EaseOutQuint(float _t) {
            float invT = 1.0f - _t;
            return 1.0f - (invT * invT * invT * invT * invT);
        }

        inline float EaseOutSin(float _t) {
            return sinf((_t * DX_PI_F) / 2.0f);
        }


        // --------------------------------------
        //          ばねみたいなやつ
        // --------------------------------------

        // 行って戻る
        inline float EaseOutBack(float t) {
            const float c1 = 1.70158f;
            const float c3 = c1 + 1.0f;

            // (t-1) を計算
            float t1 = t - 1.0f;
            return 1.0f + c3 * FLOAT_CAST(pow(t1, 3)) + c1 * FLOAT_CAST(pow(t1, 2));
        }

        // バウンドするやつ
        inline float EaseOutBounce(float t) {
            const float n1 = 7.5625f;
            const float d1 = 2.75f;

            if (t < 1.0f / d1) {
                return n1 * t * t;
            }
            else if (t < 2.0f / d1) {
                return n1 * (t -= 1.5f / d1) * t + 0.75f;
            }
            else if (t < 2.5f / d1) {
                return n1 * (t -= 2.25f / d1) * t + 0.9375f;
            }
            else {
                return n1 * (t -= 2.625f / d1) * t + 0.984375f;
            }
        }

        /// <summary>
        /// 指定されたタイプのイージング処理を行う
        /// </summary>
        /// <param name="_type"></param>
        /// <param name="_t"></param>
        /// <returns></returns>
        inline float ApplyEasing(EASE_TYPE _type, float _t)
        {
            float rate = 0.0f;
            switch (_type)
            {
            case EASE_TYPE::IN_QUAD:
                rate = EaseInQuad(_t);
                break;
            case EASE_TYPE::IN_CUBIC:
                rate = EaseInCubic(_t);
                break;
            case EASE_TYPE::IN_QUART:
                rate = EaseInQuart(_t);
                break;
            case EASE_TYPE::IN_QUINT:
                rate = EaseInQuint(_t);
                break;
            case EASE_TYPE::IN_SIN:
                rate = EaseInSine(_t);
                break;
            case EASE_TYPE::OUT_QUAD:
                rate = EaseOutQuad(_t);
                break;
            case EASE_TYPE::OUT_CUBIC:
                rate = EaseOutCubic(_t);
                break;
            case EASE_TYPE::OUT_QUART:
                rate = EaseOutQuart(_t);
                break;
            case EASE_TYPE::OUT_QUINT:
                rate = EaseOutQuint(_t);
                break;
            case EASE_TYPE::OUT_SIN:
                rate = EaseOutSin(_t);
                break;
            case EASE_TYPE::OUT_BACK:
                rate = EaseOutBack(_t);
                break;
            case EASE_TYPE::OUT_BOUNCE:
                rate = EaseOutBounce(_t);
                break;
            default:
                break;
            }

            return rate;
        }
    };


    //-----------------------------------------
    /*       3Dベクトル用シェイカー    */
    //-----------------------------------------
    struct VEC3_Shaker
    {
        float _shakeTimer;               // 継続時間
        float _shakeDuration;           // 継続時間
        VECTOR _shaleStrength;   // 揺れの強さ
        VECTOR _shakeOffset;     // シェイクによる揺れベクトル
        bool _isContinuous = false; // 一定の強さで揺らし続ける

        VEC3_Shaker() :
            _shakeTimer(0.0f),
            _shakeDuration(0.0f),
            _shaleStrength(DxLib_Math::VEC_AllZero()),
            _shakeOffset(DxLib_Math::VEC_AllZero())
        {
        };

        /// <summary>
        /// シェイク開始
        /// </summary>
        /// <param name="duration">シェイクの持続時間</param>
        /// <param name="strength">シェイクの強さ</param>
        void Start(float duration, const VECTOR& strength)
        {
            _isContinuous = false;
            _shakeDuration = duration;
            _shaleStrength = strength;
            _shakeTimer = 0.0f;
        }

        // 継続的な揺れを開始・停止したときだけ true を返す
        bool SetContinuous(bool active, const VECTOR& strength)
        {
            if (active)
            {
                _shaleStrength = strength;
            }
            if (_isContinuous == active)
            {
                return false;
            }

            // 切り替えたフレームに最初の揺れ、または停止時のゼロを反映する
            _isContinuous = active;
            _shakeTimer = 0.0f;
            _shakeDuration = 0.0f;
            Update(0.0f);
            return true;
        }

        /// <summary>
        /// 更新
        /// </summary>
        /// <param name="_deltaTime">デルタタイム</param>
        void Update(float _deltaTime)
        {
            if (_isContinuous || _shakeTimer < _shakeDuration)
            {
                float easeOut = 1.0f;
                if (!_isContinuous)
                {
                    const float t = _shakeTimer / _shakeDuration;
                    easeOut = 1.0f - Easing::EaseOutSin(t);
                    _shakeTimer += _deltaTime;
                }

                // 新しい揺れオフセットを生成
                _shakeOffset.x = (Math::RandRange(-1.0f, 1.0f) * _shaleStrength.x) * easeOut;
                _shakeOffset.y = (Math::RandRange(-1.0f, 1.0f) * _shaleStrength.y) * easeOut;
                _shakeOffset.z = (Math::RandRange(-1.0f, 1.0f) * _shaleStrength.z) * easeOut;
            }
            // 終了
            else
            {
                _shakeOffset = DxLib_Math::VEC_AllZero();
                _shakeDuration = 0.0f;
                _shakeTimer = 0.0f;
            }
        }

        // シェイクしたベクトルと引数のベクトルを足して返す
        VECTOR Apply(const VECTOR& originalPos)const
        {
            return VAdd(originalPos, _shakeOffset);
        }
    };



    //-----------------------------------------
    /*       文字列の変換    */
    //-----------------------------------------
    namespace ConvertString
    {
        //*---------------------------------------------------------------------------------------
        //*【?】stringからwstringへの変換
        //*----------------------------------------------------------------------------------------
        inline std::wstring StringToWstring(const std::string& str)
        {
            std::wstring ret;
            //一度目の呼び出しは文字列数を知るため
            int len = MultiByteToWideChar(CP_UTF8,
                0,
                str.c_str(),//入力文字列
                static_cast<int>(str.length()),
                nullptr,
                0
            );
            assert(len >= 0);
            ret.resize(len);    //文字数分確保する

            //二度目の呼び出しは変換
            MultiByteToWideChar(CP_UTF8,
                0,
                str.c_str(),//入力文字列
                static_cast<int>(str.length()),
                ret.data(),
                static_cast<int>(ret.size())
            );
            return ret;
        }

        //*---------------------------------------------------------------------------------------
        //*【?】wstringからstringへの変換
        //*----------------------------------------------------------------------------------------
        inline std::string WStringToString(const std::wstring& wstr)
        {
            std::string ret;
            //一度目の呼び出しは文字列数を知るため
            int len = WideCharToMultiByte(
                CP_UTF8,
                0,
                wstr.c_str(),//入力文字列
                static_cast<int>(wstr.length()),
                nullptr,
                0,
                nullptr,
                nullptr
            );
            assert(len >= 0);
            ret.resize(len);    //文字数分確保する

            //二度目の呼び出しは変換
            WideCharToMultiByte(
                CP_UTF8,
                0,
                wstr.c_str(),//入力文字列
                static_cast<int>(wstr.length()),
                ret.data(),
                static_cast<int>(ret.size()),
                nullptr,
                nullptr
            );
            return ret;
        }
    };

    //-----------------------------------------
    /*       デバッグ関連用    */
    //-----------------------------------------
    namespace Debug
    {
        //*---------------------------------------------------------------------------------------
        //*【?】エラーメッセージの表示
        //* [引数] 
        //* _text    : 本文 
        //* _caption : タイトル
        //*----------------------------------------------------------------------------------------
        inline void ErrorMessage(const std::wstring& _text, const std::wstring& _caption)
        {
            MessageBoxW(NULL, _text.c_str(), _caption.c_str(), MB_OK);
        }
    };
}