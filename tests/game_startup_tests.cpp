#include "nemisis/GameApp.hpp"

#include <cstdlib>
#include <iostream>
#include <string_view>

namespace {

void expect(bool condition, std::string_view message) {
    if (!condition) {
        std::cerr << "FAILED: " << message << '\n';
        std::exit(1);
    }
}

void testWindowFailureIsPersistentStartupFailure() {
    const auto status = nemisis::game::evaluateGameAppStartup({
        false,
        true,
        false,
        false,
        false,
        false,
        {},
    });

    expect(!status.ok(), "window failure rejects a normal launch profile");
    expect(
        status.exitCode == nemisis::game::GameAppExitCode::WindowCreationFailed,
        "window failure has a stable process exit code");
    expect(!status.message.empty(), "window failure keeps a diagnostic message");
}

void testExplicitHeadlessFallbackIsAccepted() {
    const auto status = nemisis::game::evaluateGameAppStartup({
        false,
        true,
        true,
        true,
        false,
        true,
        "null",
    });

    expect(status.ok(), "an explicit non-Vulkan headless profile accepts the null renderer");
    expect(
        status.exitCode == nemisis::game::GameAppExitCode::Success,
        "accepted headless startup keeps the success exit code");
}

void testRendererFailureIsRejected() {
    const auto status = nemisis::game::evaluateGameAppStartup({
        true,
        false,
        false,
        false,
        false,
        false,
        {},
    });

    expect(!status.ok(), "renderer creation failure rejects startup");
    expect(
        status.exitCode == nemisis::game::GameAppExitCode::RendererCreationFailed,
        "renderer creation failure has a stable process exit code");
}

void testRequiredVulkanRejectsFallbackBackends() {
    const auto creationFailure = nemisis::game::evaluateGameAppStartup({
        true,
        false,
        false,
        false,
        true,
        false,
        {},
    });
    expect(!creationFailure.ok(), "required Vulkan rejects a failed renderer creation");
    expect(
        creationFailure.exitCode == nemisis::game::GameAppExitCode::RequiredVulkanUnavailable,
        "required Vulkan creation failure uses the backend exit code");

    const auto nullStatus = nemisis::game::evaluateGameAppStartup({
        true,
        false,
        true,
        true,
        true,
        false,
        "null",
    });
    expect(!nullStatus.ok(), "required Vulkan rejects the null renderer");
    expect(
        nullStatus.exitCode == nemisis::game::GameAppExitCode::RequiredVulkanUnavailable,
        "required Vulkan fallback has a stable process exit code");

    const auto headlessStatus = nemisis::game::evaluateGameAppStartup({
        false,
        true,
        true,
        true,
        true,
        true,
        "vulkan-world",
    });
    expect(!headlessStatus.ok(), "required Vulkan cannot be satisfied by a headless window");
    expect(
        headlessStatus.exitCode == nemisis::game::GameAppExitCode::RequiredVulkanUnavailable,
        "headless required-Vulkan failure uses the backend exit code");
}

void testRequiredVulkanAcceptsOnlyTheLiveBackend() {
    const auto status = nemisis::game::evaluateGameAppStartup({
        true,
        false,
        true,
        true,
        true,
        false,
        "vulkan-world",
    });

    expect(status.ok(), "a ready Vulkan world backend satisfies the required profile");
}

} // namespace

int main() {
    testWindowFailureIsPersistentStartupFailure();
    testExplicitHeadlessFallbackIsAccepted();
    testRendererFailureIsRejected();
    testRequiredVulkanRejectsFallbackBackends();
    testRequiredVulkanAcceptsOnlyTheLiveBackend();
    std::cout << "Nemisis game startup tests passed\n";
    return 0;
}
