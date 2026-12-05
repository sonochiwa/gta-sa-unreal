#pragma once

#include "AudioSoundManager.h"

#include <array>

namespace sa {

struct WaterCannonAudioSource {
    std::uint32_t id{};
    std::int16_t closestPoint{}; // Valid index in [0, 31] while serviced.
    std::array<Vector3, 32> points{};
    std::array<std::uint8_t, 32> used{};
};

class SA_CORE_API WaterCannonAudioServices {
public:
    virtual ~WaterCannonAudioServices() = default;
    virtual bool IsBankLoaded(std::int16_t bank, std::int16_t slot) = 0;
    // AudioSoundManager::PlaySound applies the params and requests a sound; null means failure.
    virtual AudioSound* Request(const AudioPlayParams& params) = 0;
};

// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), revision
// 56dc8a66628fdc55817d1a0b57ecf75c76db7af8, src/Game/Audio/AEWaterCannonAudioEntity.cpp.
// Services, source and returned sounds outlive this entity. StopSound is asynchronous:
// the manager must deliver the final UpdateParameters(sound, -1) before recycling storage.
// Before destroying this owner, the host must drain callbacks or detach its outstanding sounds.
class SA_CORE_API WaterCannonAudio final : public AudioEntity {
public:
    explicit WaterCannonAudio(WaterCannonAudioServices& services) : services_(services) {} // 0x728A90
    ~WaterCannonAudio() override; // 0x728AB0
    WaterCannonAudio(const WaterCannonAudio&) = delete;
    WaterCannonAudio& operator=(const WaterCannonAudio&) = delete;
    WaterCannonAudio(WaterCannonAudio&&) = delete;
    WaterCannonAudio& operator=(WaterCannonAudio&&) = delete;
    void Initialise(const WaterCannonAudioSource* source); // 0x503060
    void Terminate(); // 0x5030A0; deliberately retains pointers and initialised state.
    void ClearSplashInfo(); // 0x502F20
    void SetSplashInfo(Vector3 position, float strength); // 0x502F50
    void UpdateParameters(AudioSound& sound, std::int16_t playTime) override; // 0x502EF0
    void UpdateSound(bool playing, std::int16_t type, std::int16_t bankSlot, std::int16_t soundId,
                     float frequency, float volume, Vector3 position, float rollOff); // 0x502F80
    void Service(); // 0x5030D0

    bool initialised{}, splashing{};
    Vector3 splashPosition{};
    float splashStrength{}; // Stored by SetSplashInfo but not used to scale native sound volume.
    const WaterCannonAudioSource* source{};
    std::array<AudioSound*, 4> sounds{};
private:
    WaterCannonAudioServices& services_;
};

} // namespace sa
