// CLion needs a runnable executable target. Dispatch only known local scripts.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <process.h>
#include <string>
#include <string_view>

namespace {
// A practice server belongs to one game session. Even stopping the CLion
// configuration mid-launch must not strand a listener. The parent owns the
// only job handle until process exit. Do not pass it on to the children.
bool superviseSession() {
    const auto job = CreateJobObjectW(nullptr, nullptr);
    if (!job) return false;
    JOBOBJECT_EXTENDED_LIMIT_INFORMATION policy{};
    policy.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if (!SetInformationJobObject(job, JobObjectExtendedLimitInformation, &policy, sizeof(policy)) ||
        !AssignProcessToJobObject(job, GetCurrentProcess())) {
        CloseHandle(job);
        return false;
    }
    return true;
}
}

int main(int argc, char** argv) {
    constexpr auto launcher = L"tools/launch_nemisis.py";
    constexpr auto manager = L"tools/launch_local_match.py";
    const std::string_view mode = argc > 1 ? argv[1] : "";
    const bool squads = mode == "--practice-6v6" || mode == "--practice-6v6-check";
    const bool practice = squads || mode == "--practice" || mode == "--practice-check";
    const bool benchmark = mode == "--benchmark" || mode == "--benchmark-check";
    if (argc > 2 || (!mode.empty() && !practice && !benchmark && mode != "--manager" && mode != "--check")) return 2;
    const auto script = benchmark ? L"tools/performance/aurelia_benchmark.py" :
                        practice ? L"tools/practice.py" : mode == "--manager" ? manager : launcher;
    for (const auto* path : {NEMISIS_PYTHON, launcher, manager, script, L"tools/nemisis_launcher/index.html"}) {
        if (!std::filesystem::is_regular_file(path)) {
            std::fwprintf(stderr, L"Missing %ls. Run the desktop profile from the Nemisis project root.\n", path);
            return 1;
        }
    }
    // The launcher shares preferences with the installed application. A CLion
    // run must use the binaries it just built without changing those preferences.
    const auto folder = std::filesystem::absolute(argv[0]).parent_path();
    for (const auto* binary : {L"nemisis_game.exe", L"nemisis_match_server.exe"}) {
        if (!std::filesystem::is_regular_file(folder / binary)) {
            std::fwprintf(stderr, L"Missing %ls in %ls. Build nemisis_desktop first.\n", binary, folder.c_str());
            return 1;
        }
    }
    if (_wputenv_s(L"NEMISIS_MATCH_BIN", folder.c_str()) != 0) return 1;
    if (mode == "--check") {
        std::wprintf(L"Nemisis development runtime: %ls\n", folder.c_str());
        return 0;
    }
    const auto python = std::wstring(L"\"") + NEMISIS_PYTHON + L"\"";
    if ((practice || benchmark) && !superviseSession()) {
        std::fputs("Could not supervise the local practice server.\n", stderr);
        return 1;
    }
    const wchar_t* args[]{python.c_str(), L"-Es", L"-B", script,
                          squads ? L"--squads" : (mode == "--practice-check" || mode == "--benchmark-check") ? L"--check" : nullptr,
                          mode == "--practice-6v6-check" ? L"--check" : nullptr, nullptr};
    const auto result = _wspawnv(_P_WAIT, NEMISIS_PYTHON, args);
    if (result == -1) std::perror("Starting desktop tool");
    return result == -1 ? 1 : static_cast<int>(result);
}
