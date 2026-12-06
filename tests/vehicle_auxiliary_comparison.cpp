#include "VehicleAuxiliary.h"
#include "OracleFixture.h"
#include <cstdio>
#include <cstring>
#include <exception>
#include <vector>

namespace {
using Values = std::vector<std::int64_t>;
using sa::oracle::Record;
void Append(Values& out, const Values& values) { out.insert(out.end(), values.begin(), values.end()); }
Values Law(const Record& r) {
    auto flags = r.U32(0);
    auto count = r.I32(1);
    sa::ChangeVehicleLawEnforcerState(flags, count, static_cast<std::uint8_t>(r.U32(2)));
    return {flags, count};
}
Values Basic(const Record& r) {
    auto count = static_cast<std::uint8_t>(r.U32(1));
    auto incoming = static_cast<std::uint8_t>(r.U32(3));
    auto outgoing = static_cast<std::uint8_t>(r.U32(4));
    const auto value = static_cast<std::uint8_t>(r.U32(5));
    sa::UpdateVehiclePassengerCount(count, static_cast<std::uint8_t>(r.U32(2)));
    switch (r.I32(0)) {
    case 0: sa::SetVehicleGettingInFlags(incoming, value); break;
    case 1: sa::SetVehicleGettingOutFlags(outgoing, value); break;
    case 2: sa::ClearVehicleGettingInFlags(incoming, value); break;
    case 3:
        sa::SetVehicleGettingInFlags(incoming, value);
        sa::SetVehicleGettingOutFlags(outgoing, value);
        sa::ClearVehicleGettingInFlags(incoming, value);
        break;
    default: throw std::runtime_error("unknown flag operation");
    }
    return {count, incoming, outgoing, sa::ShuffleVehiclePassengersToMakeSpace()};
}
class FireContext final : public sa::FireWorld {
public:
    FireContext(sa::CarDamageState& d, sa::FireManager& m, std::uint8_t type, std::int32_t fire)
        : damage(d), manager(m), targetType(type), otherFire(fire) {}
    std::int32_t Rand() override { return 0; }
    bool Read(std::int32_t id, sa::FireEntity& entity) override {
        entity.type = id == 22 ? 2 : targetType;
        entity.fire = id == 22 ? damage.fireSlot : otherFire;
        return id == 21 || id == 22;
    }
    void SetEntityFire(std::int32_t id, std::int32_t fire) override {
        if (id == 22) damage.fireSlot = fire;
        else otherFire = fire;
    }
    void KillFx(std::int32_t fire) override {
        const auto& f = manager.fires.at(fire);
        Append(trace, {1, f.flags, f.timeToBurn, f.fx});
    }
    sa::CarDamageState& damage;
    sa::FireManager& manager;
    std::uint8_t targetType{};
    std::int32_t otherFire{};
    Values trace;
};
Values Extinguish(const Record& r) {
    sa::VehiclePhysicsState car;
    sa::CarDamageState damage;
    sa::FireManager fires;
    car.status = static_cast<std::uint8_t>(r.U32(0));
    damage.vehicleType = r.I32(1);
    car.health = r.F32(2);
    damage.manager.engineStatus = static_cast<std::uint8_t>(r.U32(3));
    damage.burnTimer = r.F32(4);
    const auto slot = r.I32(10);
    damage.fireSlot = r.At(5) ? slot : -1;
    damage.id = 22;
    auto& fire = fires.fires.at(slot);
    fire.flags = static_cast<std::uint8_t>(r.U32(6));
    fire.timeToBurn = r.U32(7);
    fire.fx = r.At(8) != 0;
    const auto target = r.I32(9);
    fire.entityOnFire = target == 0 ? -1 : target == 5 ? 22 : 21;
    FireContext world(damage, fires, static_cast<std::uint8_t>(target == 5 ? 2 : target), slot);
    sa::ExtinguishVehicleFire(car, damage, fires, world);
    Values out{sa::oracle::BitsOfFloat(car.health), damage.fireSlot, damage.manager.engineStatus,
               sa::oracle::BitsOfFloat(damage.burnTimer), fire.flags, fire.timeToBurn, fire.fx,
               fire.entityOnFire, world.otherFire, static_cast<std::int64_t>(world.trace.size())};
    Append(out, world.trace);
    return out;
}
Values Bomb(const Record& r) {
    sa::VehiclePhysicsState car;
    sa::CarDamageState damage;
    sa::garages::Garages garages;
    damage.bombAndLights = static_cast<std::uint8_t>(r.U32(1));
    damage.bombTimer = static_cast<std::uint16_t>(r.U32(2));
    damage.whoDetonatedMe = r.I32(3);
    damage.bombOwner = r.I32(4);
    damage.hasDriver = r.At(5) != 0;
    car.vehicleLowerFlags = r.U32(6);
    garages.now = r.U32(9);
    const char* key = r.At(10) == 0 ? "" : r.At(10) == 1 ? "GA_12" : "OTHER";
    std::memcpy(garages.messageKey.data(), key, std::strlen(key));
    garages.messageStart = r.U32(11);
    garages.messageEnd = r.U32(12);
    garages.messageA = r.I32(13);
    garages.messageB = r.I32(14);
    const auto mask = r.U32(15);
    Values trace;
    auto player = [&] {
        Append(trace, {3, damage.bombAndLights, damage.bombTimer, damage.whoDetonatedMe});
        if (mask & 2) {
            damage.bombAndLights ^= 128;
            garages.now += 17;
        }
        return r.At(8) ? (r.At(7) ? 12 : 11) : -1;
    };
    auto reference = [&](std::int32_t& owner) {
        Append(trace, {2, owner, car.vehicleLowerFlags, damage.bombAndLights, damage.bombTimer});
        if (mask & 1) {
            owner = -1;
            car.vehicleLowerFlags ^= 0x80000000;
        }
    };
    if (r.At(0) == 0 || r.At(0) == 2) sa::ActivateVehicleBomb(damage, garages, player);
    if (r.At(0) == 1 || r.At(0) == 2) sa::ActivateVehicleBombWhenEntered(car, damage, reference);
    Values out{damage.bombAndLights, damage.bombTimer, damage.whoDetonatedMe, car.vehicleLowerFlags, garages.now};
    for (const auto c : garages.messageKey) out.push_back(static_cast<unsigned char>(c));
    Append(out, {garages.messageStart, garages.messageEnd, garages.messageA, garages.messageB,
                 static_cast<std::int64_t>(trace.size())});
    Append(out, trace);
    return out;
}
Values Visibility(const Record& r, std::size_t& inputs) {
    const auto selection = r.I32(0);
    const auto nframes = r.U32(1), natomics = r.U32(2);
    std::vector<sa::VehicleComponentFrame> frames(nframes);
    std::vector<sa::VehicleComponentAtomic> atomics(natomics);
    for (unsigned i = 1; i < nframes; ++i) frames.at(r.U32(3 + i)).children.push_back(&frames[i]);
    for (unsigned i = 0; i < natomics; ++i) {
        const auto start = 3 + nframes + i * 3;
        auto& atomic = atomics[i];
        atomic.handle = i + 1;
        atomic.id = static_cast<std::uint16_t>(r.U32(start + 1));
        atomic.objectFlags = static_cast<std::uint8_t>(r.U32(start + 2));
        frames.at(r.U32(start)).objects.push_back(&atomic);
    }
    inputs = 3 + nframes + natomics * 3;
    const auto root = sa::SetVehicleFrameVisibility(frames[0], selection);
    const auto atomic = natomics ? sa::SetVehicleAtomicVisibility(atomics[0], selection) : nullptr;
    Values out{root == &frames[0], natomics ? atomic == &atomics[0] : false};
    for (const auto& a : atomics) out.push_back(a.objectFlags);
    for (const auto& a : atomics) out.push_back(a.id);
    return out;
}
Values Materials(const Record& r, std::size_t& inputs) {
    const auto unique = r.U32(3), count = r.U32(4);
    std::vector<sa::VehicleComponentMaterial> materials(unique);
    for (unsigned i = 0; i < unique; ++i)
        for (unsigned c = 0; c < 4; ++c) materials[i].color[c] = static_cast<std::uint8_t>(r.U32(5 + i * 4 + c));
    sa::VehicleComponentGeometry geometry;
    geometry.flags = r.U32(2);
    for (unsigned i = 0; i < count; ++i) geometry.materials.push_back(&materials.at(r.U32(5 + unique * 4 + i)));
    sa::VehicleComponentAtomic atomic;
    atomic.geometry = &geometry;
    bool identity = false;
    if (r.At(0) == 0) identity = sa::SetVehicleComponentAlpha(materials[0], r.I32(1)) == &materials[0];
    else sa::SetVehicleComponentAtomicAlpha(atomic, r.I32(1));
    inputs = 5 + unique * 4 + count;
    Values out{identity, geometry.flags};
    for (const auto& material : materials)
        for (auto c : material.color) out.push_back(c);
    return out;
}
}

int main(int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: vehicle_auxiliary_comparison <fixture>\n");
        return 2;
    }
    try {
        sa::oracle::Mismatches report("vehicle_auxiliary");
        for (const auto& r : sa::oracle::ReadFixture(argv[1])) {
            Values actual;
            std::size_t inputs = 0;
            if (r.tag == "L") { inputs = 3; actual = Law(r); }
            else if (r.tag == "F") { inputs = 6; actual = Basic(r); }
            else if (r.tag == "H") { inputs = 2; actual = {sa::oracle::BitsOfFloat(sa::HeightAboveVehicleCeiling(r.F32(0), r.I32(1)))}; }
            else if (r.tag == "E") { inputs = 11; actual = Extinguish(r); }
            else if (r.tag == "B") { inputs = 16; actual = Bomb(r); }
            else if (r.tag == "V") actual = Visibility(r, inputs);
            else if (r.tag == "M") actual = Materials(r, inputs);
            else { report.Unknown(r); continue; }
            report.Case();
            report.Check(r, "output length", static_cast<std::int64_t>(r.values.size() - inputs),
                         static_cast<std::int64_t>(actual.size()));
            for (std::size_t i = 0; i < actual.size() && i + inputs < r.values.size(); ++i)
                report.Check(r, ("output " + std::to_string(i)).c_str(), r.At(inputs + i), actual[i]);
        }
        return report.Finish();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "vehicle_auxiliary_comparison: %s\n", e.what());
        return 1;
    }
}
