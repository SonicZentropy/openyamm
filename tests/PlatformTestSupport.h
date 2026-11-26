#pragma once

// Host capabilities a test must have for its assertions to mean anything.
//
// Some of this suite asserts POSIX filesystem semantics: that files differing only in case are distinct,
// and that a file's permission bits are the mode it was given. Windows cannot express either (it is
// case-insensitive, and reports rw-rw-rw- for any writable file), and macOS is case-insensitive by
// default too. Such tests guard on a runtime probe here rather than on a platform macro, so the suite
// stays honest on any host and a real regression is never hidden behind a platform #if.
//
//   if (OpenYAMM::TestSupport::filesystemIsCaseInsensitive())
//   {
//       return;   // or guard the single platform-dependent assertion
//   }
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

namespace OpenYAMM::TestSupport
{
namespace detail
{
// A fresh directory under the system temp root, named from a steady tick so parallel runs cannot collide.
inline std::filesystem::path probeDirectory(const char *prefix)
{
    const uint64_t tickCount = static_cast<uint64_t>(
        std::chrono::steady_clock::now().time_since_epoch().count());

    return std::filesystem::temp_directory_path() / (std::string(prefix) + std::to_string(tickCount));
}

inline void writeProbeFile(const std::filesystem::path &path)
{
    std::error_code ignored;
    std::filesystem::create_directories(path.parent_path(), ignored);

    std::ofstream file(path, std::ios::binary);
    file << "probe";
}
}  // namespace detail

// True when names differing only in case refer to the same file (Windows, and macOS by default). Where
// this holds, a test cannot create two files whose names differ by case, and a differently-cased lookup
// resolves instead of falling back.
inline bool filesystemIsCaseInsensitive()
{
    const std::filesystem::path root = detail::probeDirectory("openyamm_case_probe_");
    detail::writeProbeFile(root / "CaseProbe.txt");

    std::error_code existsError;
    const bool insensitive = std::filesystem::exists(root / "caseprobe.txt", existsError);

    std::error_code ignored;
    std::filesystem::remove_all(root, ignored);
    return insensitive;
}

// True when the filesystem reports real POSIX permission bits. On Windows a writable file always reports
// rw-rw-rw- and a read-only one r--r--r--, so an assertion of 0644 can never hold there.
inline bool reportsPosixPermissionBits()
{
    namespace fs = std::filesystem;

    const fs::path root = detail::probeDirectory("openyamm_perm_probe_");
    const fs::path probe = root / "PermProbe.txt";
    detail::writeProbeFile(probe);

    std::error_code error;
    fs::permissions(probe, fs::perms::owner_read | fs::perms::owner_write, fs::perm_options::replace, error);
    const fs::perms actual = fs::status(probe, error).permissions() & fs::perms::all;
    const bool reports = actual == (fs::perms::owner_read | fs::perms::owner_write);

    fs::remove_all(root, error);
    return reports;
}
}  // namespace OpenYAMM::TestSupport
