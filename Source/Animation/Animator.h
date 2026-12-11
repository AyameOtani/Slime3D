#pragma once
#include <string>
#include <unordered_map>
#include <vector>

// ***************************************************************************************
// ---------------------------------------------------------------------------------------
/* --- @:Animator Class --- */
//
// 【?】1体のモデルに取り付けたアニメーションの時間とブレンドを管理する
//
// ***************************************************************************************
class Animator
{
public:
    struct AnimationClip
    {
        int animIndex = -1;         // 参照元モデル内のアニメーション番号
        int animModelHandle = -1;   // -1 なら再生先モデルに内蔵されたアニメーション
        float speed = 1.0f;         // 再生速度の倍率
        bool isLoop = true;
        float timeUnitsPerSecond = 30.0f; // 等速で1秒に進める素材側の時間
    };

    Animator() = default;
    ~Animator();
    Animator(const Animator&) = delete;
    Animator& operator=(const Animator&) = delete;

    // ハンドルは呼び出し側が所有する。モデル削除前に SetModelHandle(-1) で登録を解除する。
    void SetModelHandle(int modelHandle);
    bool AddClip(const std::string& animName, const AnimationClip& clip);
    bool Play(const std::string& animName, bool restart = false);
    bool CrossFade(const std::string& animName, float duration = 0.2f);
    void Update(float deltaTime); // 秒単位
    void Stop();

    bool IsCurrentClip(const std::string& animName) const;
    bool IsPlaying() const;
    bool IsFinished() const;

private:
    struct Playback
    {
        const AnimationClip* clip;  // 登録後はモデルを切り替えるまで有効
        int attachIndex;
        float totalTime;
        double time = 0.0;
        float weight = 0.0f;
        float startWeight = 0.0f;
    };

    bool StartClip(const std::string& animName, float duration, bool restart);
    void FinishFade();

    int m_ModelHandle = -1;
    std::unordered_map<std::string, AnimationClip> m_Clips;
    std::vector<Playback> m_Playbacks; // 末尾が現在の再生先。それ以外はフェードアウト中
    float m_FadeDuration = 0.0f;
    float m_FadeElapsed = 0.0f;
};
