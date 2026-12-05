#pragma once

#include "AudioSoundManager.h"

#include <array>
#include <cstdint>

namespace sa {

struct PoliceScannerSlot { std::int16_t bank{-1}, sound{-1}; };
using PoliceScannerSlots = std::array<PoliceScannerSlot, 5>;

struct PoliceScannerInputs {
    std::uint32_t now{};
    bool wideScreen{}, streamingForcedBusy{};
    std::int32_t requestedModels{};
    std::int32_t dialogueGap{10000};
};

class SA_CORE_API PoliceScannerServices {
public:
    virtual ~PoliceScannerServices() = default;
    virtual void LoadSound(std::uint16_t bank, std::uint16_t sound, std::int16_t hardwareSlot) = 0;
    virtual bool IsSoundLoaded(std::uint16_t bank, std::uint16_t sound, std::int16_t hardwareSlot) = 0;
    virtual void FrontendEvent(std::int32_t event, float volume, float speed) = 0;
};

// The scanner's formerly static shared state. Raw entity pointers become nonzero host IDs;
// current is an ordinary x64 pointer to a five-slot array that outlives each operation.
// Nonmovable because current can point to first or second. Initial portable state is idle/empty;
// the native StaticInitialise and playback driver are outside this API.
struct SA_CORE_API PoliceScannerState {
    PoliceScannerState() { slotState.fill(1); }
    PoliceScannerState(const PoliceScannerState&) = delete;
    PoliceScannerState& operator=(const PoliceScannerState&) = delete;
    PoliceScannerState(PoliceScannerState&&) = delete;
    PoliceScannerState& operator=(PoliceScannerState&&) = delete;

    void Populate(const PoliceScannerSlots& a, const PoliceScannerSlots& b); // 0x4E6B60
    void PrepSlots(); // 0x4E6BC0
    bool CanPlay(const PoliceScannerInputs&) const; // 0x4E6C00
    void Finished(const PoliceScannerInputs&, PoliceScannerServices&); // 0x4E6C30
    void LoadSlots(const PoliceScannerInputs&, PoliceScannerServices&); // 0x4E6CD0
    void Enable() { disabled = 0; } // 0x4E6DB0
    void Stop(bool instant, const PoliceScannerInputs&, PoliceScannerServices&); // 0x4E6DC0
    void Reset(const PoliceScannerInputs&, PoliceScannerServices&); // 0x4E6E90

    PoliceScannerSlots first{}, second{};
    std::array<std::int16_t, 5> slotState{};
    const PoliceScannerSlots* current{};
    std::int16_t playback{}, section{};
    std::uint32_t controller{}, nextDialogue{}, playbackStart{}, abortPlayback{};
    AudioSound* sound{};
    std::uint8_t disabled{}, stopping{};
    float volumeOffset{};
};

// Shared state/inputs/services outlive this facade. identity is a stable nonzero host ID.
// Adapted from Almamu/gtasa-pc-matching (GPL-3.0), revision
// 56dc8a66628fdc55817d1a0b57ecf75c76db7af8, src/Game/Audio/AEPoliceScannerAudioEntity.cpp.
class SA_CORE_API PoliceScannerEntity final : public AudioEntity {
public:
    PoliceScannerEntity(PoliceScannerState& state, const PoliceScannerInputs& inputs,
                        PoliceScannerServices& services, std::uint32_t identity)
        : state_(state), inputs_(inputs), services_(services), identity_(identity) {}
    ~PoliceScannerEntity() override; // 0x4E6E00
    PoliceScannerEntity(const PoliceScannerEntity&) = delete;
    PoliceScannerEntity& operator=(const PoliceScannerEntity&) = delete;
    PoliceScannerEntity(PoliceScannerEntity&&) = delete;
    PoliceScannerEntity& operator=(PoliceScannerEntity&&) = delete;
private:
    PoliceScannerState& state_;
    const PoliceScannerInputs& inputs_;
    PoliceScannerServices& services_;
    std::uint32_t identity_;
};

} // namespace sa
