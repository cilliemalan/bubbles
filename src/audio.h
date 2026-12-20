#pragma once

#include <array>

#include <raylib.h>

// Sound effects. They are generated at start-up, so there are no audio files.
class Audio {
public:
    Audio();
    ~Audio();
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    // pitch: 1 is the normal pitch; smaller bubbles sound higher.
    void pop(float pitch);
    void chime();  // extra sparkle for a rainbow bubble

    // A muted game makes no sound at all.
    void setMuted(bool muted);
    bool muted() const { return muted_; }

private:
    static constexpr int kVoices = 8;  // pops that can overlap
    Sound pop_;
    std::array<Sound, kVoices> popVoices_;
    Sound chime_;
    int nextVoice_ = 0;
    bool muted_ = false;
};
