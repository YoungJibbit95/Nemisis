// CLion needs a runnable executable target. Dispatch only the two desktop scripts.
#include <cstdio>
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
    if (mode == "--check") return 0;
    const auto python = std::wstring(L"\"") + NEMISIS_PYTHON + L"\"";
    const wchar_t* args[]{python.c_str(), L"-Es", L"-B", mode == "--manager" ? manager : launcher, nullptr};
    const auto result = _wspawnv(_P_WAIT, NEMISIS_PYTHON, args);
    if (result == -1) std::perror("Starting desktop tool");
    return result == -1 ? 1 : static_cast<int>(result);
}
