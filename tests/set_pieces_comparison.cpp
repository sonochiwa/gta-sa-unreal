#include "SetPieces.h"
#include "Wanted.h"
#include "OracleFixture.h"
#include <algorithm>
#include <bit>
#include <exception>
#include <vector>

namespace {
using Bytes = std::vector<std::uint8_t>;
Bytes Save(const sa::SetPiecesState& state) {
    Bytes result;
    sa::SetPiecesSave(state, [&](auto bytes) { result.insert(result.end(),bytes.begin(),bytes.end()); });
    return result;
}
void Fill(sa::SetPiecesState& state, std::uint8_t byte) {
    sa::SetPiecesLoad(state, [&](auto bytes) { std::fill(bytes.begin(),bytes.end(),byte); });
}
}
int main(int argc, char** argv) {
    if (argc != 2) { return 2; }
    try {
        sa::oracle::Mismatches report("set_pieces");
        for (const auto& r : sa::oracle::ReadFixture(argv[1])) {
            report.Case();
            sa::SetPiecesState state;
            auto checkBytes = [&](const Bytes& bytes, std::size_t offset) {
                report.Check(r,"size",static_cast<std::int64_t>(r.values.size()-offset),static_cast<std::int64_t>(bytes.size()));
                for (std::size_t i=0; i<bytes.size(); ++i) { report.Check(r,"byte",r.At(offset+i),bytes[i]); }
            };
            if (r.tag == "I") {
                Fill(state,0xA5); state.count=r.I32(0); state.debug=true;
                sa::SetPiecesInit(state);
                report.Check(r,"count",r.At(1),state.count);
                report.Check(r,"debug",r.At(2),state.debug);
                const auto bytes=Save(state);
                checkBytes(Bytes(bytes.begin()+4,bytes.end()),3);
            } else if (r.tag == "A") {
                Fill(state,0xA5); state.count=r.I32(0);
                std::array<float,12> c{};
                for (std::size_t i=0;i<12;++i) { c[i]=r.F32(2+i); }
                sa::SetPiecesAddOne(state,static_cast<std::uint8_t>(r.U32(1)),c);
                report.Check(r,"count",r.At(14),state.count);
                const auto bytes=Save(state);
                const auto offset=4+std::min(r.I32(0),209)*32;
                checkBytes(Bytes(bytes.begin()+offset,bytes.begin()+offset+32),15);
            } else if (r.tag == "U") {
                state.count=r.I32(0);
                std::vector<std::int32_t> updates;
                sa::SetPiecesUpdate(state,r.U32(1),[&](auto index,auto&) { updates.push_back(index); });
                report.Check(r,"calls",r.At(2),static_cast<std::int64_t>(updates.size()));
                for (std::size_t i=0;i<updates.size();++i) { report.Check(r,"index",r.At(3+i),updates[i]); }
            } else if (r.tag == "S") {
                // Exe saved synthetic bytes. Decode as typed state, then compare the port's
                // two storage writes byte for byte, including padding and the inactive tail.
                std::size_t pos=5;
                sa::SetPiecesLoad(state,[&](auto bytes) {
                    for (auto& b:bytes) { b=static_cast<std::uint8_t>(r.At(pos++)); }
                });
                std::vector<std::size_t> sizes;
                Bytes actual;
                const auto result=sa::SetPiecesSave(state,[&](auto bytes) {
                    sizes.push_back(bytes.size()); actual.insert(actual.end(),bytes.begin(),bytes.end());
                });
                report.Check(r,"return",r.At(1),result);
                report.Check(r,"writes",r.At(2),static_cast<std::int64_t>(sizes.size()));
                for (std::size_t i=0;i<sizes.size();++i) { report.Check(r,"write size",r.At(3+i),static_cast<std::int64_t>(sizes[i])); }
                checkBytes(actual,5);
                report.Check(r,"count",r.At(0),state.count);
            } else if (r.tag == "L") {
                state.debug=true;
                std::size_t call=0;
                const auto result=sa::SetPiecesLoad(state,[&](auto bytes) {
                    report.Check(r,"read size",call==0?4:6720,static_cast<std::int64_t>(bytes.size()));
                    if (call++==0) {
                        for (std::size_t i=0;i<4;++i) { bytes[i]=static_cast<std::uint8_t>(r.U32(0)>>(8*i)); }
                    } else {
                        for (std::size_t i=0;i<bytes.size();++i) { bytes[i]=static_cast<std::uint8_t>(r.At(4+i)); }
                    }
                });
                report.Check(r,"reads",2,static_cast<std::int64_t>(call));
                report.Check(r,"return",r.At(1),result);
                report.Check(r,"count",r.At(2),state.count);
                report.Check(r,"debug",r.At(3),state.debug);
                // Check typed fields directly, independent of Save's encoder.
                for (std::size_t i=0;i<210;++i) {
                    const auto off=4+i*32;
                    std::uint32_t time{};
                    for (std::size_t j=0;j<4;++j) { time|=r.U32(off+j)<<(8*j); }
                    report.Check(r,"time",time,state.pieces[i].lastActivationTime);
                    for (std::size_t j=0;j<12;++j) {
                        const auto u=static_cast<std::uint16_t>(r.U32(off+4+j*2)|(r.U32(off+5+j*2)<<8));
                        report.Check(r,"coordinate",std::bit_cast<std::int16_t>(u),state.pieces[i].coordinates[j]);
                    }
                    report.Check(r,"type",r.At(off+28),state.pieces[i].type);
                    for (std::size_t j=0;j<3;++j) { report.Check(r,"padding",r.At(off+29+j),state.pieces[i].reserved[j]); }
                }
            } else if (r.tag == "F") {
                Fill(state,0xA5); state.count=17; state.debug=true;
                std::size_t call=0;
                const auto result=sa::SetPiecesLoad(state,[&](auto bytes) {
                    if (call++ != 0) {
                        for (std::size_t i=0;i<r.U32(0);++i) { bytes[i]=static_cast<std::uint8_t>(r.At(4+i)); }
                    }
                });
                report.Check(r,"return",r.At(1),result);
                report.Check(r,"count",r.At(2),state.count);
                report.Check(r,"debug",r.At(3),state.debug);
                const auto bytes=Save(state);
                checkBytes(Bytes(bytes.begin()+4,bytes.end()),4);
            } else if (r.tag == "V") {
                std::uint32_t closest=r.U32(4);
                std::vector<std::uint32_t> events;
                const auto pedState=r.I32(0);
                sa::VehicleScanServices services;
                services.isAlive=[&] { return pedState!=54 && pedState!=55; };
                services.scanEntities=[&] { events.push_back(1); closest=2; };
                services.cleanReference=[&](auto& handle) {
                    report.Check(r,"cleanup slot",1,&handle==&closest);
                    events.insert(events.end(),{2,handle});
                };
                services.registerReference=[&](auto& handle) {
                    report.Check(r,"registration slot",1,&handle==&closest);
                    events.insert(events.end(),{3,handle});
                };
                sa::ScanForVehiclesInRange(closest,{r.U32(1),r.At(2)!=0,static_cast<std::uint8_t>(r.U32(3))},services);
                report.Check(r,"closest",r.At(5),closest);
                report.Check(r,"events",r.At(6),static_cast<std::int64_t>(events.size()));
                for (std::size_t i=0;i<events.size();++i) { report.Check(r,"event",r.At(7+i),events[i]); }
            } else if (r.tag == "W") {
                sa::WantedState wanted; wanted.wantedLevel=r.I32(0);
                report.Check(r,"vice",r.At(1),sa::WantedAreMiamiViceRequired(wanted));
            } else if (r.tag == "P") {
                sa::WantedState wanted; wanted.numCopsInPursuit=static_cast<std::uint8_t>(r.U32(0));
                for (std::size_t i=0;i<10;++i) { wanted.copsInPursuit[i]=static_cast<std::uint32_t>(i+1); }
                sa::WantedResetPolicePursuit(wanted);
                report.Check(r,"pursuit count",r.At(1),wanted.numCopsInPursuit);
                for (std::size_t i=0;i<10;++i) { report.Check(r,"cop",r.At(2+i),wanted.copsInPursuit[i]); }
            } else if (r.tag == "R") {
                sa::WantedState wanted;
                wanted.leavePlayerAlone=r.At(0)!=0;
                wanted.numCopsInPursuit=10;
                wanted.copsInPursuit.fill(0x11111111);
                wanted.chaosLevel=0x11111111;
                wanted.wantedLevel=5;
                wanted.currentChaseTime=0x11111111;
                wanted.currentChaseTimeCounter=0x11111111;
                wanted.crimes[0].type=0x11111111;
                wanted.crimes[0].id=0x11111111;
                wanted.crimes[0].startTime=0x11111111;
                for (auto& x:wanted.crimes[0].position) { x=std::bit_cast<float>(std::uint32_t{0x11111111}); }
                sa::WantedReset(wanted);
                report.Check(r,"leave alone",r.At(1),wanted.leavePlayerAlone);
                report.Check(r,"pursuit count",r.At(2),wanted.numCopsInPursuit);
                for (std::size_t i=0;i<10;++i) { report.Check(r,"cop",r.At(3+i),wanted.copsInPursuit[i]); }
                report.Check(r,"chaos",r.At(13),wanted.chaosLevel);
                report.Check(r,"level",r.At(14),wanted.wantedLevel);
                report.Check(r,"chase time",r.At(15),wanted.currentChaseTime);
                report.Check(r,"chase counter",r.At(16),wanted.currentChaseTimeCounter);
                report.Check(r,"crime type",r.At(17),wanted.crimes[0].type);
                report.Check(r,"crime id",r.At(18),wanted.crimes[0].id);
                report.Check(r,"crime time",r.At(19),wanted.crimes[0].startTime);
                for (std::size_t i=0;i<3;++i) { report.CheckFloat(r,"crime position",r.At(20+i),wanted.crimes[0].position[i]); }
            } else { report.Unknown(r); }
        }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what()); return 1; }
}
