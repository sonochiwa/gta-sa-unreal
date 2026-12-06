// Adapted from Almamu/gtasa-pc-matching, src/Game/Task/TaskGangs.cpp and TaskJumpFall.cpp,
// revision 56dc8a66628fdc55817d1a0b57ecf75c76db7af8 (GPL-3.0).
#include "GangJoinGetUp.h"
#include "PlayerControl.h"

#include <bit>
#include <cmath>

namespace sa {

GangJoinResponse GangJoinResponse::Clone() const { return GangJoinResponse(response); } // 0x662290

ResponseChild GangJoinResponse::First(std::uint32_t player) { // 0x6618D0
    attempts = 0;
    ResponseChild result;
    result.type = 920; // CTaskComplexTurnToFaceEntityOrCoord
    result.target = player;
    result.rate = 0.5f;
    result.tolerance = 0.2f;
    return result;
}

ResponseChild GangJoinResponse::Next(std::int32_t childType) { // 0x6617A0
    ResponseChild result;
    if (childType == 400) return result;
    if (animsReferenced) {
        result.type = 400;
        result.group = 52;
        result.anim = response == 1 ? 306 : 307;
        result.blend = 4.0f;
    } else {
        attempts = std::bit_cast<std::int32_t>(static_cast<std::uint32_t>(attempts) + 1u);
        if (attempts <= 10) {
            result.type = 203;
            result.duration = 250;
            result.blend = 8.0f;
        }
    }
    return result;
}

GangAnimAction GangJoinResponse::ReleaseAnimation() { // 0x661720, before base child destruction.
    if (!animsReferenced) return GangAnimAction::None;
    animsReferenced = false;
    return GangAnimAction::RemoveRef;
}

bool ShouldLoadGangAnimations(const GangJoinInputs& in) { // 0x65E7F0
    const auto& v = in.playerVehicleSpeed;
    return !(in.playerInVehicle && in.playerHasVehicle && (v.x * v.x + v.y * v.y) + v.z * v.z > 0.2f * 0.2f)
        && !in.streamingBusy;
}

GangJoinControl ControlGangJoin(GangJoinResponse& state, const GangJoinInputs& in) { // 0x661950
    float x = in.playerPosition.x - in.pedPosition.x;
    float y = in.playerPosition.y - in.pedPosition.y;
    const float squared = (x * x + y * y) + 0.0f; // CVector::Normalise, z flattened first.
    if (squared == 0.0f) x = 1.0f;
    else {
        const float inverse = 1.0f / std::sqrt(squared);
        x *= inverse;
        y *= inverse;
    }
    GangJoinControl out;
    out.desiredHeading = LimitRadianAngle(GetRadianAngleBetweenPoints(x, y, 0.0f, 0.0f));
    out.child = in.child;
    if (!state.animsReferenced) {
        if (ShouldLoadGangAnimations(in)) {
            if (in.gangsBlockLoaded != 1) out.animation = GangAnimAction::Request;
            else {
                out.animation = GangAnimAction::AddRef;
                state.animsReferenced = true;
            }
        }
    } else if (!ShouldLoadGangAnimations(in)) out.animation = state.ReleaseAnimation();
    return out;
}

ResponseChild GetUpStandStillChild(std::int32_t type) { // 0x678170
    ResponseChild out;
    if (type == 205) out.type = 205;
    else if (type == 203) { out.type = 203; out.blend = 8.0f; }
    return out;
}
ResponseChild FirstGetUpStandStill() { return GetUpStandStillChild(205); } // 0x6782A0
ResponseChild NextGetUpStandStill(std::int32_t childType, std::uint8_t gotUp) { // 0x678240
    return GetUpStandStillChild(childType == 205 && gotUp != 0 ? 203 : 1318);
}
std::uint32_t ControlGetUpStandStill(std::uint32_t child) { return child; } // 0x6782B0

} // namespace sa
