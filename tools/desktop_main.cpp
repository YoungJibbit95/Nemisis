// CLion needs a runnable executable target. Dispatch only the two desktop scripts.
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <process.h>
#include <string>
#include <string_view>

int main(int argc, char** argv) {
    constexpr auto launcher = L"tools/launch_nemisis.py";
    constexpr auto manager = L"tools/launch_local_match.py";
    const std::string_view mode = argc > 1 ? argv[1] : "";
    if (argc > 2 || (!mode.empty() && mode != "--manager" && mode != "--check")) return 2;
    for (const auto* path : {NEMISIS_PYTHON, launcher, manager, L"tools/nemisis_launcher/index.html"}) {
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
    const wchar_t* args[]{python.c_str(), L"-Es", L"-B", mode == "--manager" ? manager : launcher, nullptr};
    const auto result = _wspawnv(_P_WAIT, NEMISIS_PYTHON, args);
    if (result == -1) std::perror("Starting desktop tool");
    return result == -1 ? 1 : static_cast<int>(result);
}
