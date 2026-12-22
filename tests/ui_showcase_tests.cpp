#include "nemisis/ui/UiShowcase.hpp"
#include "nemisis/ui/ShowcaseViewports.hpp"
#include "nemisis/ui/InterfaceFont.hpp"
#include "nemisis/input/InputBindings.hpp"
#include <RmlUi/Core/Input.h>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <cmath>
using namespace nemisis;
void require(bool condition, const char* message) { if (!condition) throw std::runtime_error(message); }
void runUiShowcaseBenchmark();
void testUiTga();
int main(int argc, char** argv) {
    try {
        if (argc == 2 && std::string_view(argv[1]) == "--benchmark") {
            runUiShowcaseBenchmark();
            return 0;
        }
        if (argc != 1) throw std::invalid_argument("Usage: nemisis_ui_showcase_tests [--benchmark]");
        testUiTga();
        ui::InterfaceFont font("assets/ui/fonts/SpaceGrotesk-Bold.otf");
        novacore::render::RenderFrameInfo frame{};
        frame.debugTexts.push_back({20, 40, 2, {1, 0, 0, 0.5F}, "A B"});
        frame.debugTexts.push_back({40, 80, 2, {1, 1, 1, 1}, "C"});
        font.submit(frame, 1920, 1080);
        require(frame.debugTexts.empty() && frame.ui.valid() && frame.ui.commands.size() == 1 &&
            frame.ui.indices.size() == 18 && frame.ui.vertices.size() == 12,
            "playable font batches two HUD labels in one textured draw");
        require(frame.ui.commands.front().texture && frame.ui.commands.front().texture->valid() &&
            frame.ui.vertices.front().color[0] == 128 && frame.ui.vertices.front().color[3] == 128,
            "playable glyphs use the uploaded premultiplied alpha atlas");
        ui::UiShowcase showcase;
        showcase.initialize();
        novacore::platform::InputSnapshot input;
        auto actions = input::createDefaultActionMap();
        auto currentViewport = ui::showcaseViewports.front();
        auto tick = [&]() {
            actions.update(input);
            return showcase.update(1.0/60, input, actions, currentViewport.width, currentViewport.height);
        };
        auto click = [&](const char* id, float horizontalPosition = .5F) {
            const auto r = showcase.bounds(id);
            require(r[2] > 0 && r[3] > 0,"click target has no layout bounds");
            constexpr auto mouse = novacore::platform::InputDeviceKind::KeyboardMouse;
            const novacore::platform::InputControl primary{
                novacore::platform::InputControlKind::MouseButton, input::mouse_codes::Left};
            input.beginFrame();
            input.setPointerPosition({r[0] + r[2] * horizontalPosition, r[1] + r[3] / 2}, mouse);
            input.setButton(primary, true, mouse);
            tick();
            input.beginFrame();
            input.setButton(primary, false, mouse);
            tick();
            input.beginFrame();
        };
        tick();
        for (const auto& viewport : ui::showcaseViewports) {
            const int w = viewport.width, h = viewport.height;
            currentViewport = viewport;
            tick();
            novacore::render::UiDrawData draw;
            showcase.render(draw);
            require(draw.valid(),"invalid native draw geometry");
            require(draw.commands.size()>15 && draw.vertices.size()>100,"document did not produce real UI geometry");
            require(showcase.stats().textureBytes>0,"FreeType font atlas missing");
            for (const char* id : {"launch-range","click-test","motion","intensity"}) {
                auto r=showcase.bounds(id);
                if (!(r[0]>=0 && r[1]>=0 && r[2]>0 && r[3]>0 && r[0]+r[2]<=w+1 && r[1]+r[3]<=h+1)) {
                    std::cerr << id << " bounds " << r[0] << ',' << r[1] << ',' << r[2] << ',' << r[3] << " at " << w << 'x' << h << '\n';
                    throw std::runtime_error("core control outside viewport");
                }
            }
            click("tab-input", .95F);
            click("hitmarkers");
            require(showcase.value("hitmarker-value") == "Off (preview)",
                "rail navigation and pointer input must reach the input lab control");
            showcase.render(draw);
            require(draw.width == w && draw.height == h, "clicking a control changed the active viewport");
            click("hitmarkers");
            click("tab-components");
            showcase.render(draw);
            std::cout << w << 'x' << h << ": " << draw.commands.size() << " draws, " << draw.vertices.size()
                << " vertices, " << showcase.stats().textureBytes << " atlas bytes\n";
        }
        currentViewport = ui::showcaseViewports.front();
        tick();
        click("click-test");
        require(showcase.value("click-count").find("1 confirmed")!=std::string::npos,"mouse click failed");
        click("disabled-button");
        require(showcase.value("click-count").find("1 confirmed")!=std::string::npos,"disabled action changed counter");
        click("motion");
        require(showcase.value("motion-value")=="Reduced","toggle did not update native state");
        click("intensity");
        const auto before = std::stof(showcase.value("intensity"));
        showcase.key(Rml::Input::KI_RIGHT,true); showcase.key(Rml::Input::KI_RIGHT,false); tick();
        require(std::stof(showcase.value("intensity"))>before,"keyboard slider adjustment failed");
        click("open-modal");
        require(showcase.focusId()=="close-modal","modal focus missing");
        // Tab stays in modal and cannot activate any background control.
        for (int i=0;i<7;++i) {
            showcase.key(Rml::Input::KI_TAB,true); showcase.key(Rml::Input::KI_TAB,false); tick();
            require(showcase.focusId()=="close-modal" || showcase.focusId()=="confirm-modal","modal focus escaped");
        }
        input.setButton({novacore::platform::InputControlKind::GamepadButton,input::gamepad_buttons::B},true,novacore::platform::InputDeviceKind::Controller);
        tick(); input.beginFrame(); input.setButton({novacore::platform::InputControlKind::GamepadButton,input::gamepad_buttons::B},false,novacore::platform::InputDeviceKind::Controller); tick(); input.beginFrame();
        require(showcase.focusId()=="open-modal","controller B did not restore modal opener focus");
        click("tab-type");
        require(showcase.bounds("metric-wide")[2]>showcase.bounds("metric-narrow")[2]*2,"font advances are not proportional");
        click("tab-input");
        require(showcase.bounds("quality")[2]>100,"tab did not display controls");
        click("quality");
        showcase.key(Rml::Input::KI_DOWN,true); showcase.key(Rml::Input::KI_DOWN,false); tick();
        require(showcase.value("quality-value")=="High","dropdown keyboard selection failed");
        showcase.key(Rml::Input::KI_RETURN,true); showcase.key(Rml::Input::KI_RETURN,false); tick();
        input.setButton({novacore::platform::InputControlKind::GamepadButton,input::gamepad_buttons::DPadUp},true,novacore::platform::InputDeviceKind::Controller);
        tick(); input.beginFrame(); input.setButton({novacore::platform::InputControlKind::GamepadButton,input::gamepad_buttons::DPadUp},false,novacore::platform::InputDeviceKind::Controller); tick(); input.beginFrame();
        require(showcase.value("quality-value")=="Standard","controller dropdown adjustment lost the owning control");
        input.setButton({novacore::platform::InputControlKind::GamepadButton,input::gamepad_buttons::DPadRight},true,novacore::platform::InputDeviceKind::Controller);
        tick(); input.beginFrame(); input.setButton({novacore::platform::InputControlKind::GamepadButton,input::gamepad_buttons::DPadRight},false,novacore::platform::InputDeviceKind::Controller); tick(); input.beginFrame();
        require(showcase.focusId()=="hitmarkers","controller focus cannot leave dropdown");
        click("tab-components");
        click("click-test");
        const auto counter = showcase.value("click-count");
        input.setButton({novacore::platform::InputControlKind::GamepadButton,input::gamepad_buttons::A},true,novacore::platform::InputDeviceKind::Controller);
        tick(); input.beginFrame(); input.setButton({novacore::platform::InputControlKind::GamepadButton,input::gamepad_buttons::A},false,novacore::platform::InputDeviceKind::Controller); tick(); input.beginFrame();
        require(showcase.value("click-count")!=counter,"controller confirm did not activate focused button");
        novacore::render::UiDrawData steady;
        showcase.render(steady);
        const auto atlas = showcase.stats().textureBytes;
        const auto commands = steady.commands.size();
        for (int frame=0; frame<120; ++frame) { tick(); showcase.render(steady); }
        require(showcase.stats().textureBytes==atlas && steady.commands.size()==commands,"idle UI resources or commands keep growing");
        auto portraitIn = [&]() -> std::shared_ptr<const novacore::render::UiTexture> {
            for (const auto& command : steady.commands)
                if (command.texture && command.texture->width == 320 && command.texture->height == 320)
                    return command.texture;
            return {};
        };
        require(!portraitIn() && showcase.stats().fileTextureBytes == 0, "Components loaded the operator image");
        click("tab-input");
        showcase.render(steady);
        require(!portraitIn(), "operator preview opened without input");
        require(showcase.stats().fileTextureBytes == 0, "Input lab loaded an unopened portrait");
        std::shared_ptr<const novacore::render::UiTexture> firstPortrait;
        for (int opening = 0; opening < 8; ++opening) {
            click("toggle-portrait");
            showcase.render(steady);
            const auto portrait = portraitIn();
            require(portrait && portrait->valid(), "operator image missing from the native draw packet");
            require(showcase.stats().fileTextureBytes == 320 * 320 * 4, "unexpected file texture residency");
            if (opening == 0) firstPortrait = portrait;
            require(portrait == firstPortrait, "opening the preview decoded another texture");
            click("toggle-portrait");
            showcase.render(steady);
            require(!portraitIn(), "closed operator portrait still submitted");
        }
        std::cout << "Portrait cycles=8 file bytes before=0 after=" << showcase.stats().fileTextureBytes << "\n";
        require(showcase.stats().warningCount==0,"RmlUi reported style/render/font warnings");
        std::cout << "PASS: native layout, atlas, pointer, disabled, toggle, slider, modal, dropdown, controller and bounded idle resources\n";
        return 0;
    } catch(const std::exception& error) { std::cerr<<error.what()<<'\n'; return 1; }
}
