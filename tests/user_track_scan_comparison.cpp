#include "UserTrackScan.h"
#include "OracleFixture.h"

#include <bit>
#include <map>
#include <set>

namespace {
using Values = std::vector<std::int64_t>;
void Append(Values& a, const Values& b) { a.insert(a.end(), b.begin(), b.end()); }
std::uint32_t Digest(std::span<const std::uint8_t> bytes) {
    std::uint32_t hash = 2166136261u;
    for (auto byte : bytes) hash = (hash ^ byte) * 16777619u;
    return hash;
}
std::uint32_t Digest(std::string_view text) { return Digest(std::span(reinterpret_cast<const std::uint8_t*>(text.data()), text.size())); }
std::string Norm(std::string path) {
    std::size_t at;
    while ((at = path.find("\\\\")) != std::string::npos) path.erase(at, 1);
    while (!path.empty() && path.back() == '\\') path.pop_back();
    return path;
}
struct Services final : sa::UserTrackScanServices {
    int scenario{2}, failure{}, targetKind{}, openFailure{}, opens{};
    std::string root{"R"}, target{"T\\target.wav"};
    Values trace;
    std::set<std::uint32_t> buffers;
    std::uint32_t nextBuffer{}, nextFind{};
    struct Find { std::vector<sa::UserTrackEntry> entries; std::size_t index{}; };
    std::map<std::uint32_t, Find> finds;
    std::map<std::uint32_t, std::vector<std::uint8_t>> files;
    void Event(Values values) { Append(trace, values); }
    void TextEvent(int op, std::string_view text) { Event({op, static_cast<std::int64_t>(text.size()), Digest(text)}); }
    std::int32_t Status(int stage) const { return failure == stage ? std::bit_cast<std::int32_t>(0x80004005u) : failure == 5 ? 1 : 0; }
    std::int32_t CreateShellLink() override { Event({1}); return Status(1); }
    std::int32_t QueryPersistFile() override { Event({2}); return Status(2); }
    void ConvertShortcutPath(std::string_view path) override { TextEvent(3, path); }
    std::int32_t LoadShortcut() override { Event({4}); return Status(3); }
    std::uint32_t AllocateShortcutBuffer() override { Event({5}); buffers.insert(++nextBuffer); return nextBuffer; }
    std::int32_t GetShortcutPath(std::uint32_t, std::string& path) override { Event({9}); path = target; return Status(4); }
    void ReleasePersistFile() override { Event({6}); }
    void ReleaseShellLink() override { Event({7}); }
    void FreeShortcutBuffer(std::uint32_t buffer) override { buffers.erase(buffer); Event({8}); }
    std::vector<sa::UserTrackEntry> Entries(std::string folder) {
        folder = Norm(std::move(folder));
        if (folder == Norm(root)) {
            if (!scenario) return {};
            if (scenario == 1) return {{"one.WAV", 0}};
            if (scenario == 3) return {{"type.WmA",0},{"type.WmV",0},{"type.M4A",0},{"type.MOV",0},{"type.aAc",0},{"bad.mp3.dat",0}};
            return {{".",16},{"..",16},{".hidden.ogg",0},{"song.MP3",0},{"nest",16},{"shortcut.LNK",0},{"bad.txt",0}};
        }
        if (folder == Norm(root) + "\\nest") return {{"child.OGG",0},{"ignored.lnk",0}};
        if (folder == "T\\folder") return {{"via.aac",0},{"ignored.lnk",0}};
        return {};
    }
    std::uint32_t FindFirst(std::string_view pattern, sa::UserTrackEntry& entry) override {
        TextEvent(10, pattern);
        auto entries = Entries(std::string(pattern.substr(0, pattern.size() - 4)));
        if (entries.empty()) return UINT32_MAX;
        const auto handle = ++nextFind;
        entry = entries.front(); finds.emplace(handle, Find{std::move(entries),0}); return handle;
    }
    bool FindNext(std::uint32_t handle, sa::UserTrackEntry& entry) override {
        Event({11, handle}); auto& f = finds.at(handle);
        if (++f.index == f.entries.size()) return false;
        entry = f.entries[f.index]; return true;
    }
    void FindClose(std::uint32_t handle) override { Event({12, handle}); }
    std::uint32_t Attributes(std::string_view path) override {
        TextEvent(13, path); return targetKind == 0 ? 0u : targetKind == 1 ? 16u : UINT32_MAX;
    }
    void InitialiseCom() override { Event({18}); }
    void UninitialiseCom() override { Event({19}); }
    void SetDocumentsDirectory() override { Event({20}); }
    std::string CurrentDirectory() override { return "U"; }
    void SetRootDirectory() override { Event({21}); }
    std::uint32_t Open(std::string_view name) override { TextEvent(22,name); ++opens; return opens == openFailure ? 0u : static_cast<std::uint32_t>(opens); }
    void Write(std::uint32_t handle, std::span<const std::uint8_t> data) override {
        Event({14,handle,static_cast<std::int64_t>(data.size()),Digest(data)});
        if (handle) files[handle].insert(files[handle].end(),data.begin(),data.end());
    }
    void Close(std::uint32_t file) override { Event({23,file}); }
    void TerminateScanThread(std::uint32_t thread) override { Event({24,thread,0}); }
    void DeleteFile(std::string_view name) override { TextEvent(25,name); }
    Values Data(std::uint32_t file) {
        Values out{static_cast<std::int64_t>(files[file].size())};
        for (auto byte : files[file]) out.push_back(byte);
        return out;
    }
};
}
int main(int argc, char** argv) {
    if (argc < 2) return 2;
    try {
        sa::oracle::Mismatches report("user_track_scan");
        for (const auto& r : sa::oracle::ReadFixture(argv[1])) {
            Values out;
            std::size_t inputs{};
            Services services;
            if (r.tag == "N") {
                inputs = 1;
                const std::array<std::string_view,8> names{"a.lnk","A.LNK","file.lnk.wav","folder.lnk\\name",".lnk","link.LnK ","nomark","name."};
                out = {sa::IsUserTrackShortcut(names[r.U32(0)])};
            } else if (r.tag == "R") {
                inputs = 1; services.failure = r.I32(0);
                auto result = sa::ResolveUserTrackShortcut(services, "R\\link.lnk");
                out = {bool(result), static_cast<std::int64_t>(services.buffers.size())};
                if (result) {
                    out.push_back(static_cast<std::int64_t>(result->path.size()));
                    for (auto c : result->path) out.push_back(static_cast<std::uint8_t>(c));
                    services.FreeShortcutBuffer(result->buffer);
                }
                out.push_back(static_cast<std::int64_t>(services.buffers.size()));
                out.push_back(static_cast<std::int64_t>(services.trace.size())); Append(out,services.trace);
            } else if (r.tag == "S") {
                inputs = 4; services.scenario = r.I32(0); services.targetKind = r.I32(2);
                services.target = services.targetKind == 1 ? "T\\folder" : "T\\target.wav";
                services.root.assign(static_cast<std::size_t>(r.U32(3)), 'R');
                std::vector<sa::AudioUserTrackManager::Track> tracks;
                std::uint32_t offset = 0xFFFFFFF0;
                const auto count = sa::WriteUserTrackPaths(services, services.root, tracks, 7, offset, r.I32(1));
                out = {count, offset, static_cast<std::int64_t>(tracks.size())};
                for (const auto& t : tracks) Append(out,{t.pathOffset,t.pathLength,t.fileType});
                Append(out,services.Data(7)); out.push_back(static_cast<std::int64_t>(services.buffers.size()));
                out.push_back(static_cast<std::int64_t>(services.trace.size())); Append(out,services.trace);
            } else if (r.tag == "W" || r.tag == "C") {
                sa::AudioUserTrackManager manager;
                manager.InitialiseForTests(std::vector<sa::AudioUserTrackManager::Track>(9), {});
                manager.RestoreTrackIndex(42);
                if (r.tag == "W") {
                    inputs = 3; services.scenario = r.I32(0); services.failure = r.I32(1); services.openFailure = r.I32(2);
                    services.root = "U\\User Tracks\\";
                    out.push_back(manager.ScanUserTracks(services));
                    Append(out,{manager.ScanState(),manager.TrackIndex(),manager.Loaded(),manager.Count()});
                    Append(out,services.Data(1)); Append(out,services.Data(2));
                    out.push_back(static_cast<std::int64_t>(services.buffers.size()));
                } else {
                    services.scenario = 0;
                    manager.ScanUserTracks(services); // non-idle state before cancellation
                    manager.RestoreTrackIndex(42);
                    services.trace.clear();
                    manager.CancelUserTrackScan(services,17);
                    out = {manager.ScanState(),manager.TrackIndex(),manager.Loaded(),manager.Count()};
                }
                out.push_back(static_cast<std::int64_t>(services.trace.size())); Append(out,services.trace);
            } else { report.Unknown(r); continue; }
            report.Case();
            report.Check(r,"output count",static_cast<std::int64_t>(r.values.size()-inputs),static_cast<std::int64_t>(out.size()));
            for (std::size_t i=0;i<out.size() && inputs+i<r.values.size();++i) {
                const auto label="field "+std::to_string(i);
                report.Check(r,label.c_str(),r.At(inputs+i),out[i]);
            }
        }
        return report.Finish();
    } catch (const std::exception& e) { std::fprintf(stderr,"%s\n",e.what());return 1; }
}
