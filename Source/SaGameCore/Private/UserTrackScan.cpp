#include "UserTrackScan.h"

#include <bit>

// Adapted from Almamu/gtasa-pc-matching@56dc8a66628fdc55817d1a0b57ecf75c76db7af8,
// src/Game/Audio/AEUserRadioTrackManager.cpp (GPL-3.0). See the system note.
namespace sa {
namespace {
std::string Extension(std::string_view name) {
    const auto at = name.rfind('.');
    if (at == std::string_view::npos) return {};
    std::string extension(name.substr(at));
    for (auto& c : extension) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + ('a' - 'A'));
    return extension;
}
std::int32_t AudioType(std::string_view path) { // 0x4F31F0
    const auto ext = Extension(path);
    if (ext == ".ogg") return user_track_type::kVorbis;
    if (ext == ".wav") return user_track_type::kWave;
    if (ext == ".wma" || ext == ".wmv") return user_track_type::kWma;
    if (ext == ".mp3" || ext == ".aac" || ext == ".m4a" || ext == ".mov") return user_track_type::kQuickTime;
    return 0;
}
void WriteRecord(UserTrackScanServices& services, std::uint32_t file, const AudioUserTrackManager::Track& track) {
    std::array<std::uint8_t, 12> bytes{};
    const std::array<std::uint32_t, 3> words{track.pathOffset, track.pathLength, static_cast<std::uint32_t>(track.fileType)};
    for (std::size_t i = 0; i < words.size(); ++i)
        for (std::size_t b = 0; b < 4; ++b) bytes[i * 4 + b] = static_cast<std::uint8_t>(words[i] >> (b * 8));
    services.Write(file, bytes);
}
}

bool IsUserTrackShortcut(std::string_view name) { return Extension(name) == ".lnk"; }

std::optional<UserTrackShortcut> ResolveUserTrackShortcut(UserTrackScanServices& services, std::string_view path) { // 0x4F30F0
    if (services.CreateShellLink() < 0) return std::nullopt;
    if (services.QueryPersistFile() < 0) {
        services.ReleaseShellLink();
        return std::nullopt;
    }
    services.ConvertShortcutPath(path);
    if (services.LoadShortcut() < 0) {
        services.ReleasePersistFile();
        services.ReleaseShellLink();
        return std::nullopt;
    }
    UserTrackShortcut result{services.AllocateShortcutBuffer(), {}};
    const auto status = services.GetShortcutPath(result.buffer, result.path);
    services.ReleasePersistFile();
    services.ReleaseShellLink();
    if (status < 0) return std::nullopt;
    return result;
}

std::int32_t WriteUserTrackPaths(UserTrackScanServices& services, std::string_view directory,
    std::vector<AudioUserTrackManager::Track>& tracks, std::uint32_t file, std::uint32_t& offset, std::int32_t depth) {
    if (depth >= 15) return 0;
    UserTrackEntry entry;
    const auto handle = services.FindFirst(std::string(directory) + "\\*.*", entry);
    if (handle == UINT32_MAX) return 0;
    std::uint32_t count{};
    const auto append = [&](const std::string& path) {
        const auto length = static_cast<std::uint16_t>(path.size());
        AudioUserTrackManager::Track track{offset, length, AudioType(path)};
        services.Write(file, std::span(reinterpret_cast<const std::uint8_t*>(path.data()), length));
        tracks.push_back(track);
        offset += length;
        ++count;
    };
    do {
        if (!entry.name.empty() && entry.name.front() == '.') continue;
        if (entry.attributes & 0x10) {
            count += static_cast<std::uint32_t>(WriteUserTrackPaths(services,
                std::string(directory) + "\\" + entry.name, tracks, file, offset, depth + 1));
        } else if (depth == 0 && IsUserTrackShortcut(entry.name)) {
            auto target = ResolveUserTrackShortcut(services, std::string(directory) + "\\" + entry.name);
            if (!target) continue;
            const auto attributes = services.Attributes(target->path);
            if (attributes != UINT32_MAX) {
                if (attributes & 0x10) count += static_cast<std::uint32_t>(WriteUserTrackPaths(services, target->path, tracks, file, offset, 1));
                else if (AudioType(target->path)) append(target->path);
            }
            services.FreeShortcutBuffer(target->buffer);
        } else if (AudioType(entry.name)) {
            append(std::string(directory) + "\\" + entry.name);
        }
    } while (services.FindNext(handle, entry));
    services.FindClose(handle);
    return std::bit_cast<std::int32_t>(count);
}

void CancelUserTrackScan(UserTrackScanServices& services, std::uint32_t thread, std::int32_t& scanState) {
    services.TerminateScanThread(thread);
    services.SetDocumentsDirectory();
    services.DeleteFile("sa-ufiles.dat");
    services.DeleteFile("sa-utrax.dat");
    services.SetRootDirectory();
    scanState = 0;
}

std::uint32_t WriteUserTracksThread(UserTrackScanServices& services, std::int32_t& scanState, std::int32_t& lastTrackIndex) {
    services.InitialiseCom();
    std::vector<AudioUserTrackManager::Track> tracks;
    services.SetDocumentsDirectory();
    auto file = services.Open("sa-ufiles.dat");
    if (!file) {
        scanState = 3;
        return 0; // native early return does not restore cwd or uninitialise COM
    }
    std::uint32_t offset{};
    const auto count = WriteUserTrackPaths(services, services.CurrentDirectory() + "\\User Tracks\\", tracks, file, offset, 0);
    services.Close(file);
    file = services.Open("sa-utrax.dat");
    if (count == 1) WriteRecord(services, file, tracks.front()); // native duplicates a lone track
    for (const auto& track : tracks) WriteRecord(services, file, track);
    services.Close(file);
    services.SetRootDirectory();
    lastTrackIndex = 0;
    scanState = 2;
    services.UninitialiseCom();
    return 0;
}

std::uint32_t AudioUserTrackManager::ScanUserTracks(UserTrackScanServices& services) {
    return WriteUserTracksThread(services, scanState_, trackIndex_);
}
void AudioUserTrackManager::CancelUserTrackScan(UserTrackScanServices& services, std::uint32_t thread) {
    sa::CancelUserTrackScan(services, thread, scanState_);
}
}
