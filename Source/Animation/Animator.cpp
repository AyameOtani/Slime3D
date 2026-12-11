#include "Animator.h"
#include "DxLib.h"
#include <algorithm>
#include <cmath>

//*---------------------------------------------------------------------------------------
//*【?】モデルに残っているアニメーションを取り外す
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
Animator::~Animator()
{
    Stop();
}

//*---------------------------------------------------------------------------------------
//*【?】再生とクリップ登録を解除し、次に使用するモデルを指定する
//*
//* [引数]
//* modelHandle : 再生先のモデルハンドル（-1 で解除）
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void Animator::SetModelHandle(int modelHandle)
{
    Stop();
    m_Clips.clear();
    m_ModelHandle = modelHandle;
}

//*---------------------------------------------------------------------------------------
//*【?】名前を付けてクリップを登録する
//*
//* [引数]
//* animName : 再生時に指定する名前
//* clip     : 参照元、再生速度、ループの設定
//*
//* [返値]
//* true : 登録に成功した
//* false : 名前が空または重複しているか、モデル・番号・再生設定が無効
//*----------------------------------------------------------------------------------------
bool Animator::AddClip(const std::string& animName, const AnimationClip& clip)
{
    if (m_ModelHandle < 0 || animName.empty() || clip.animIndex < 0 ||
        !std::isfinite(clip.speed) || clip.speed <= 0.0f ||
        !std::isfinite(clip.timeUnitsPerSecond) || clip.timeUnitsPerSecond <= 0.0f)
    {
        return false;
    }

    const int source = clip.animModelHandle == -1 ? m_ModelHandle : clip.animModelHandle;
    if (clip.animIndex >= MV1GetAnimNum(source))
    {
        return false;
    }

    // 番号が存在していても、キーを含まない空のテイクが保存されていることがある。
    const float totalTime = MV1GetAnimTotalTime(source, clip.animIndex);
    if (!std::isfinite(totalTime) || totalTime < 0.0f)
    {
        return false;
    }
    const bool added = m_Clips.emplace(animName, clip).second;
    if (added)
    {
        // 1クリップにつき同時に1本まで。遷移中の領域確保は登録時に済ませる。
        m_Playbacks.reserve(m_Clips.size());
    }
    return added;
}

//*---------------------------------------------------------------------------------------
//*【?】指定したクリップに即座に切り替える
//*
//* [引数]
//* animName : 登録したクリップ名
//* restart  : 同じクリップも先頭から再生するか
//*
//* [返値]
//* true : 再生要求を受け付けた
//* false : クリップが未登録、または取り付けに失敗した
//*----------------------------------------------------------------------------------------
bool Animator::Play(const std::string& animName, bool restart)
{
    return StartClip(animName, 0.0f, restart);
}

//*---------------------------------------------------------------------------------------
//*【?】現在の姿勢から指定したクリップへ滑らかに切り替える
//*
//* [引数]
//* animName : 登録したクリップ名
//* duration : 切り替え時間（秒）。0 以下で即時切り替え
//*
//* [返値]
//* true : 再生要求を受け付けた
//* false : 名前・時間が無効、または取り付けに失敗した
//*----------------------------------------------------------------------------------------
bool Animator::CrossFade(const std::string& animName, float duration)
{
    if (!std::isfinite(duration))
    {
        return false;
    }
    return StartClip(animName, duration, false);
}

//*---------------------------------------------------------------------------------------
//*【?】再生先を用意し、現在の各クリップの反映率から遷移を始める
//*
//* [引数]
//* animName : 遷移先のクリップ名
//* duration : 遷移時間（秒）
//* restart  : 再生先の時間を先頭に戻すか
//*
//* [返値]
//* true : 再生要求を受け付けた
//* false : クリップが未登録、または取り付けに失敗した
//*----------------------------------------------------------------------------------------
bool Animator::StartClip(const std::string& animName, float duration, bool restart)
{
    const auto found = m_Clips.find(animName);
    if (found == m_Clips.end())
    {
        return false;
    }
    const AnimationClip* clip = &found->second;
    if (!m_Playbacks.empty() && m_Playbacks.back().clip == clip && !restart)
    {
        if (duration <= 0.0f && m_Playbacks.size() > 1)
        {
            FinishFade();
        }
        return true;
    }

    // 遷移中に元の動きへ戻るときは、残っている時間と反映率を引き継ぐ。
    const auto existing = std::find_if(m_Playbacks.begin(), m_Playbacks.end(),
        [clip](const Playback& playback) { return playback.clip == clip; });
    if (existing != m_Playbacks.end())
    {
        std::iter_swap(existing, m_Playbacks.end() - 1);
        if (restart || duration <= 0.0f)
        {
            m_Playbacks.back().time = 0.0;
            MV1SetAttachAnimTime(m_ModelHandle, m_Playbacks.back().attachIndex, 0.0f);
        }
    }
    else
    {
        const int index = MV1AttachAnim(m_ModelHandle, clip->animIndex, clip->animModelHandle, TRUE);
        if (index < 0)
        {
            return false;
        }
        const float totalTime = MV1GetAttachAnimTotalTime(m_ModelHandle, index);
        if (!std::isfinite(totalTime) || totalTime < 0.0f)
        {
            MV1DetachAnim(m_ModelHandle, index);
            return false;
        }
        m_Playbacks.push_back({clip, index, totalTime});
        MV1SetAttachAnimTime(m_ModelHandle, index, 0.0f);
        MV1SetAttachAnimBlendRate(m_ModelHandle, index, 0.0f);
    }

    if (m_Playbacks.size() == 1 || duration <= 0.0f)
    {
        FinishFade();
        return true;
    }

    for (Playback& playback : m_Playbacks)
    {
        playback.startWeight = playback.weight;
    }
    m_FadeDuration = duration;
    m_FadeElapsed = 0.0f;
    return true;
}

//*---------------------------------------------------------------------------------------
//*【?】経過秒数から再生位置とブレンド率を更新する
//*
//* [引数]
//* deltaTime : 前回の更新から経過した秒数
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void Animator::Update(float deltaTime)
{
    if (m_Playbacks.empty() || !std::isfinite(deltaTime) || deltaTime <= 0.0f)
    {
        return;
    }

    for (Playback& playback : m_Playbacks)
    {
        const AnimationClip& clip = *playback.clip;
        if (playback.totalTime <= 0.0f || (!clip.isLoop && playback.time >= playback.totalTime))
        {
            continue;
        }

        playback.time += static_cast<double>(deltaTime) * clip.speed * clip.timeUnitsPerSecond;
        if (playback.time >= playback.totalTime)
        {
            if (clip.isLoop)
            {
                playback.time = std::fmod(playback.time, playback.totalTime);
            }
            else
            {
                playback.time = playback.totalTime;
            }
        }
        MV1SetAttachAnimTime(m_ModelHandle, playback.attachIndex, static_cast<float>(playback.time));
    }

    if (m_FadeDuration <= 0.0f)
    {
        return;
    }
    m_FadeElapsed += deltaTime;
    if (m_FadeElapsed >= m_FadeDuration)
    {
        FinishFade();
        return;
    }

    const float progress = m_FadeElapsed / m_FadeDuration;
    for (Playback& playback : m_Playbacks)
    {
        playback.weight = playback.startWeight * (1.0f - progress);
        if (&playback == &m_Playbacks.back())
        {
            playback.weight += progress;
        }
        MV1SetAttachAnimBlendRate(m_ModelHandle, playback.attachIndex, playback.weight);
    }
}

//*---------------------------------------------------------------------------------------
//*【?】遷移元をすべて取り外し、再生先だけを残す
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void Animator::FinishFade()
{
    Playback target = m_Playbacks.back();
    m_Playbacks.pop_back();
    Stop();
    target.weight = 1.0f;
    MV1SetAttachAnimBlendRate(m_ModelHandle, target.attachIndex, target.weight);
    m_Playbacks.push_back(target);
}

//*---------------------------------------------------------------------------------------
//*【?】アニメーションをすべて取り外して停止する。クリップ登録は保持する
//*
//* [引数]
//* なし
//*
//* [返値]
//* なし
//*----------------------------------------------------------------------------------------
void Animator::Stop()
{
    for (const Playback& playback : m_Playbacks)
    {
        MV1DetachAnim(m_ModelHandle, playback.attachIndex);
    }
    m_Playbacks.clear();
    m_FadeDuration = 0.0f;
    m_FadeElapsed = 0.0f;
}

//*---------------------------------------------------------------------------------------
//*【?】指定したクリップが現在の再生先かを調べる
//*
//* [引数]
//* animName : 調べるクリップ名
//*
//* [返値]
//* true : 指定したクリップが再生先になっている（終端保持を含む）
//* false : 別のクリップを再生しているか、停止中
//*----------------------------------------------------------------------------------------
bool Animator::IsCurrentClip(const std::string& animName) const
{
    const auto found = m_Clips.find(animName);
    return !m_Playbacks.empty() && found != m_Clips.end() && m_Playbacks.back().clip == &found->second;
}

//*---------------------------------------------------------------------------------------
//*【?】現在のクリップが再生中かを調べる
//*
//* [引数]
//* なし
//*
//* [返値]
//* true : 再生中
//* false : 停止中、または単発再生が終端に到達した
//*----------------------------------------------------------------------------------------
bool Animator::IsPlaying() const
{
    return !m_Playbacks.empty() && !IsFinished();
}

//*---------------------------------------------------------------------------------------
//*【?】単発再生が終端の姿勢を保持しているかを調べる
//*
//* [引数]
//* なし
//*
//* [返値]
//* true : ループしないクリップが終端に到達した
//* false : 停止中、ループ中、または終端に到達していない
//*----------------------------------------------------------------------------------------
bool Animator::IsFinished() const
{
    if (m_Playbacks.empty())
    {
        return false;
    }
    const Playback& target = m_Playbacks.back();
    return !target.clip->isLoop && target.time >= target.totalTime;
}
