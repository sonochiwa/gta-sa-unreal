#pragma once

#include "AudioUserTracks.h"

#include <span>
#include <string_view>

namespace sa {
struct UserTrackEntry { std::string name; std::uint32_t attributes{}; };
struct UserTrackShortcut { std::uint32_t buffer{}; std::string path; };

// OS/filesystem/COM boundaries. Handles are opaque IDs, not native pointers.
// Entries/paths are NUL-free ANSI strings as supplied by the Windows A APIs.
struct SA_CORE_API UserTrackScanServices {
    virtual ~UserTrackScanServices() = default;
    virtual std::int32_t CreateShellLink() = 0;
    virtual std::int32_t QueryPersistFile() = 0;
    virtual void ConvertShortcutPath(std::string_view path) = 0; // CP_ACP, -1, MAX_PATH=260
    virtual std::int32_t LoadShortcut() = 0; // STGM_READ
    virtual std::uint32_t AllocateShortcutBuffer() = 0; // nonzero ID; successful allocation of 260 bytes
    virtual std::int32_t GetShortcutPath(std::uint32_t buffer, std::string& path) = 0; // SLGP_SHORTPATH=1
    virtual void ReleasePersistFile() = 0;
    virtual void ReleaseShellLink() = 0;
    virtual void FreeShortcutBuffer(std::uint32_t buffer) = 0;
    virtual std::uint32_t FindFirst(std::string_view pattern, UserTrackEntry& entry) = 0; // UINT32_MAX invalid
    virtual bool FindNext(std::uint32_t handle, UserTrackEntry& entry) = 0;
    virtual void FindClose(std::uint32_t handle) = 0;
    virtual std::uint32_t Attributes(std::string_view path) = 0;
    virtual void InitialiseCom() = 0; // result ignored
    virtual void UninitialiseCom() = 0;
    virtual void SetDocumentsDirectory() = 0;
    virtual std::string CurrentDirectory() = 0;
    virtual void SetRootDirectory() = 0;
    virtual std::uint32_t Open(std::string_view filename) = 0; // wb; 0 means failure
    virtual void Write(std::uint32_t file, std::span<const std::uint8_t> data) = 0;
    virtual void Close(std::uint32_t file) = 0;
    virtual void TerminateScanThread(std::uint32_t thread) = 0; // exit code 0
    virtual void DeleteFile(std::string_view filename) = 0;
};

SA_CORE_API bool IsUserTrackShortcut(std::string_view name); // 0x4F32C0
// Caller frees a successful result's buffer. As in 0x4F30F0, GetPath failure
// releases both COM interfaces but leaks the allocated buffer; no implicit fix.
SA_CORE_API std::optional<UserTrackShortcut> ResolveUserTrackShortcut(UserTrackScanServices&, std::string_view path);
SA_CORE_API std::int32_t WriteUserTrackPaths(UserTrackScanServices&, std::string_view directory,
    std::vector<AudioUserTrackManager::Track>& tracks, std::uint32_t file,
    std::uint32_t& offset, std::int32_t depth); // 0x4F4690
SA_CORE_API void CancelUserTrackScan(UserTrackScanServices&, std::uint32_t thread,
                                    std::int32_t& scanState); // 0x4F32F0
SA_CORE_API std::uint32_t WriteUserTracksThread(UserTrackScanServices&, std::int32_t& scanState,
                                               std::int32_t& lastTrackIndex); // 0x4F4A20
}
