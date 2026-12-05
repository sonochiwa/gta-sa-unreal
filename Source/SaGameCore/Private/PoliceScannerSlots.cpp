#include "PoliceScannerSlots.h"

namespace sa {

void PoliceScannerState::Populate(const PoliceScannerSlots& a, const PoliceScannerSlots& b) {
    if (playback != 0) return;
    // Per-slot first/second write order matters if either input aliases these arrays.
    for (std::size_t i = 0; i < first.size(); ++i) {
        first[i] = a[i];
        second[i] = b[i];
    }
}

void PoliceScannerState::PrepSlots() {
    if (!current) return;
    for (std::size_t i = 0; i < slotState.size(); ++i)
        slotState[i] = (*current)[i].bank < 0 || (*current)[i].sound < 0 ? 1 : 0;
}

bool PoliceScannerState::CanPlay(const PoliceScannerInputs& in) const {
    return playback == 0 && in.now >= nextDialogue && !in.wideScreen && !disabled;
}

void PoliceScannerState::Finished(const PoliceScannerInputs& in, PoliceScannerServices& services) {
    services.FrontendEvent(48, 0.f, 1.f);
    nextDialogue = in.now + static_cast<std::uint32_t>(in.dialogueGap);
    playback = 0;
    controller = 0;
    current = nullptr;
    stopping = 0;
    volumeOffset = 0.f;
    for (std::size_t i = 0; i < first.size(); ++i) {
        first[i] = {-1, -1}; second[i] = {-1, -1}; slotState[i] = 1;
    }
    // The native helper leaves sound, section and both playback timers untouched.
}

void PoliceScannerState::LoadSlots(const PoliceScannerInputs& in, PoliceScannerServices& services) {
    if (!current) return;
    bool allLoaded = true;
    for (std::size_t i = 0; i < slotState.size(); ++i) {
        if (slotState[i] == 0) {
            if ((*current)[i].bank >= 0 && (*current)[i].sound >= 0) {
                if (!in.streamingForcedBusy && in.requestedModels <= 5) {
                    services.LoadSound(static_cast<std::uint16_t>((*current)[i].bank),
                        static_cast<std::uint16_t>((*current)[i].sound), static_cast<std::int16_t>(33 + i));
                    slotState[i] = 2;
                }
                allLoaded = false; // A newly requested sound is not polled in this call.
            } else slotState[i] = 1;
        } else if (slotState[i] == 2) {
            // Unlike EMPTY, LOADING passes the raw unsigned words even for negative IDs.
            if (services.IsSoundLoaded(static_cast<std::uint16_t>((*current)[i].bank),
                static_cast<std::uint16_t>((*current)[i].sound), static_cast<std::int16_t>(33 + i))) slotState[i] = 3;
            else allLoaded = false;
        }
    }
    if (allLoaded) playback = 4;
}

void PoliceScannerState::Stop(bool instant, const PoliceScannerInputs& in, PoliceScannerServices& services) {
    if (playback == 0) return;
    stopping = 1;
    if (!instant) return;
    if (sound) {
        sound->StopSoundAndForget();
        sound = nullptr;
    }
    Finished(in, services);
}

void PoliceScannerState::Reset(const PoliceScannerInputs& in, PoliceScannerServices& services) {
    Stop(true, in, services);
    Finished(in, services); // An active scanner deliberately emits the noise-stop event twice.
}

PoliceScannerEntity::~PoliceScannerEntity() {
    if (state_.controller == identity_) state_.Stop(true, inputs_, services_);
}

} // namespace sa
