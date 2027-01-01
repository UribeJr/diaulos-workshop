// The question after a KO on the upper screen (ko.c): the opponent's next Pokémon, and what the command bar's buttons
// mean this once. It stands under the player's command bar, where the battle's screen is free at that moment.
#include "panel.h"

#include "enhancements/overlay_draw.h"

#include <chrono>
#include <memory>
#include <mutex>
#include <string>

#include <libultraship/libultraship.h>
#include <ship/window/gui/Gui.h>
#include <ship/window/gui/GuiWindow.h>

extern "C" const char* Port_TextLanguageCode(void);
namespace Port {
const char* PortString(const char* id, const char* lang); // port_text.cpp
}

namespace {
using Clock = std::chrono::steady_clock;
using PortOverlay::Rgba;

std::mutex lock;
std::string next;
Clock::time_point until;

class KoNoticeWindow : public Ship::GuiWindow {
  public:
    KoNoticeWindow() : GuiWindow("gDS.KoNotice", "Switch after KO") {}

    void Draw() override {
        std::string name;
        {
            std::lock_guard<std::mutex> guard(lock);
            if (Clock::now() >= until) return;
            name = next;
        }
        const ImGuiViewport* vp = ImGui::GetMainViewport();
        if (vp->Size.x <= 0 || vp->Size.y <= 0) return;
        // the 640 x 480 stage in the middle of the picture
        const float aspect = Port::AspectSetting() == 1 ? 16.0f / 9.0f : 4.0f / 3.0f;
        const float scale = std::min(vp->Size.x / aspect, vp->Size.y) / 480.0f;
        const float x0 = vp->Pos.x + vp->Size.x / 2 - 320 * scale, y0 = vp->Pos.y + vp->Size.y / 2 - 240 * scale;
        ImFont* font = Port::CardFont(18.0f * scale);
        if (font == nullptr) font = ImGui::GetFont();
        const char* language = Port_TextLanguageCode();
        std::string lines[2];
        if (!name.empty()) lines[0] = std::string(Port::PortString("PORT_DS_KO_NEXT", language)) + " " + name;
        lines[1] = Port::PortString("PORT_DS_KO_CHOICE", language);
        float width = 0;
        for (const std::string& line : lines) width = std::max(width, font->CalcTextSizeA(18 * scale, FLT_MAX, 0, line.c_str()).x);
        const float x = x0 + 188 * scale, y = y0 + 84 * scale, pad = 10 * scale, step = 24 * scale;
        const int count = name.empty() ? 1 : 2;
        ImDrawList* dl = ImGui::GetForegroundDrawList();
        dl->AddRectFilled(ImVec2(x, y), ImVec2(x + width + 2 * pad, y + count * step + pad), Rgba(0x08, 0x0C, 0x18, 0xE0), 6 * scale);
        float line = y + pad / 2 + 3 * scale;
        for (int i = 2 - count; i < 2; ++i, line += step) {
            dl->AddText(font, 18 * scale, ImVec2(x + pad, line), i == 0 ? Rgba(0xF8, 0xD8, 0x30, 0xFF) : IM_COL32_WHITE, lines[i].c_str());
        }
    }

  protected:
    void DrawElement() override {}
    void UpdateElement() override {}
};
} // namespace

void DiaulosDsKoNotice(const char* name) {
    std::lock_guard<std::mutex> guard(lock);
    next = name;
    until = Clock::now() + std::chrono::milliseconds(150);
}

void PortOverlay::InstallKoNotice(void* gui) {
    auto w = std::make_shared<KoNoticeWindow>();
    static_cast<Ship::Gui*>(gui)->AddGuiWindow(w);
    w->Show();
}
