#include "audio.h"

#include <cmath>
#include <cstdint>
#include <vector>

namespace {

const int kSampleRate = 44100;

Sound makeSound(const std::vector<float>& samples) {
    std::vector<std::int16_t> pcm(samples.size());
    for (size_t i = 0; i < samples.size(); ++i) {
        const float clipped = std::fmax(-1.0f, std::fmin(1.0f, samples[i]));
        pcm[i] = static_cast<std::int16_t>(clipped * 32767.0f);
    }
    Wave wave = {};
    wave.frameCount = static_cast<unsigned int>(pcm.size());
    wave.sampleRate = kSampleRate;
    wave.sampleSize = 16;
    wave.channels = 1;
    wave.data = pcm.data();
    return LoadSoundFromWave(wave);  // copies the samples
}

// A short "bloop": a tone that sweeps upwards and dies away quickly.
std::vector<float> popSamples() {
    const float length = 0.16f;
    std::vector<float> samples(static_cast<size_t>(length * kSampleRate));
    float phase = 0.0f;
    std::uint32_t noise = 12345;
    for (size_t i = 0; i < samples.size(); ++i) {
        const float t = static_cast<float>(i) / kSampleRate;
        const float frequency = 380.0f + 900.0f * (1.0f - std::exp(-t * 45.0f));
        phase += 2.0f * PI * frequency / kSampleRate;
        const float attack = std::fmin(1.0f, t / 0.003f);
        const float envelope = attack * std::exp(-t * 32.0f);
        noise = noise * 1664525u + 1013904223u;
        const float hiss = (static_cast<float>(noise >> 8) / 8388608.0f - 1.0f) * std::exp(-t * 400.0f);
        samples[i] = 0.75f * envelope * std::sin(phase) + 0.25f * hiss;
    }
    return samples;
}

// Two bell-like notes, a fifth apart.
std::vector<float> chimeSamples() {
    const float length = 0.7f;
    std::vector<float> samples(static_cast<size_t>(length * kSampleRate));
    for (size_t i = 0; i < samples.size(); ++i) {
        const float t = static_cast<float>(i) / kSampleRate;
        const float first = std::sin(2.0f * PI * 1318.5f * t) * std::exp(-t * 6.0f);
        const float delay = 0.09f;
        const float second = t < delay ? 0.0f
                                       : std::sin(2.0f * PI * 1975.5f * (t - delay)) *
                                             std::exp(-(t - delay) * 6.0f);
        const float attack = std::fmin(1.0f, t / 0.004f);
        samples[i] = 0.3f * attack * (first + second);
    }
    return samples;
}

}  // namespace

Audio::Audio() {
    InitAudioDevice();
    pop_ = makeSound(popSamples());
    for (Sound& voice : popVoices_) voice = LoadSoundAlias(pop_);
    chime_ = makeSound(chimeSamples());
}

Audio::~Audio() {
    for (Sound& voice : popVoices_) UnloadSoundAlias(voice);
    UnloadSound(pop_);
    UnloadSound(chime_);
    CloseAudioDevice();
}

void Audio::pop(float pitch) {
    Sound& voice = popVoices_[nextVoice_];
    nextVoice_ = (nextVoice_ + 1) % kVoices;
    SetSoundPitch(voice, pitch);
    PlaySound(voice);
}

void Audio::chime() { PlaySound(chime_); }

void Audio::setMuted(bool muted) {
    muted_ = muted;
    SetMasterVolume(muted ? 0.0f : 1.0f);
}
