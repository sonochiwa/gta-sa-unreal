#include "AudioWaterCannon.h"

namespace sa {

WaterCannonAudio::~WaterCannonAudio() { Terminate(); }

void WaterCannonAudio::Initialise(const WaterCannonAudioSource* cannon) {
    source = cannon;
    ClearSplashInfo();
    initialised = true;
}

void WaterCannonAudio::ClearSplashInfo() {
    splashing = false;
    splashPosition = {};
    splashStrength = 0.f;
}

void WaterCannonAudio::SetSplashInfo(Vector3 position, float strength) {
    splashing = true;
    splashPosition = position;
    splashStrength = strength;
}

void WaterCannonAudio::UpdateParameters(AudioSound& sound, std::int16_t playTime) {
    if (playTime != -1) return;
    for (auto& slot : sounds) if (slot == &sound) slot = nullptr;
}

void WaterCannonAudio::UpdateSound(bool playing, std::int16_t type, std::int16_t bankSlot,
    std::int16_t soundId, float frequency, float volume, Vector3 position, float rollOff) {
    auto& sound = sounds[static_cast<std::size_t>(type)]; // Native requires type in [0, 3].
    if (playing) {
        if (!sound) {
            AudioPlayParams params;
            params.bankSlot = bankSlot;
            params.soundId = soundId;
            params.entity = this;
            params.position = position;
            params.volume = volume;
            params.rollOff = rollOff;
            params.speed = frequency;
            params.flags = kSoundRequestUpdates;
            params.clientVariable = -1.f;
            sound = services_.Request(params);
        } else {
            sound->volume = volume;
            sound->speed = frequency;
            sound->SetPosition(position);
        }
    } else if (sound) {
        sound->StopSound(); // Retain pointer and updates until the completion callback.
    }
}

void WaterCannonAudio::Terminate() {
    for (auto* sound : sounds) if (sound) sound->StopSound();
}

void WaterCannonAudio::Service() {
    if (!initialised) return;
    if (!services_.IsBankLoaded(59, 0)) return;
    if (!services_.IsBankLoaded(39, 2)) return;
    const auto index = static_cast<std::size_t>(source->closestPoint);
    const bool squirt = source->used[index] != 0 && source->id != 0;
    UpdateSound(squirt, 0, 0, 0, 1.78f, 6.f, source->points[index], 2.f);
    // Read the point again after Request: the audio boundary may update the source.
    UpdateSound(squirt, 1, 2, 3, 0.5f, -9.f,
        source->points[static_cast<std::size_t>(source->closestPoint)], 2.f);
    UpdateSound(splashing, 2, 2, 3, 1.f, -3.f, splashPosition, 2.f);
    UpdateSound(splashing, 3, 2, 3, 0.5f, -9.f, splashPosition, 2.f);
}

} // namespace sa
