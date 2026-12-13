#pragma once
#include <imgui.h>

#include <string>

namespace theme {

inline ImU32 rgb(int r, int g, int b, int a = 255) { return IM_COL32(r, g, b, a); }

inline const ImU32 Bg         = IM_COL32(243, 244, 247, 255);
inline const ImU32 Panel      = IM_COL32(250, 251, 252, 255);
inline const ImU32 Card       = IM_COL32(255, 255, 255, 255);
inline const ImU32 CardHover  = IM_COL32(240, 242, 246, 255);
inline const ImU32 Border     = IM_COL32(223, 226, 232, 255);
inline const ImU32 Track      = IM_COL32(233, 236, 241, 255);
inline const ImU32 Text       = IM_COL32(30, 33, 40, 255);
inline const ImU32 TextDim    = IM_COL32(98, 104, 116, 255);
inline const ImU32 TextFaint  = IM_COL32(122, 128, 140, 255);
inline const ImU32 Accent     = IM_COL32(52, 120, 230, 255);
inline const ImU32 AccentHover = IM_COL32(36, 100, 205, 255);
inline const ImU32 Green      = IM_COL32(47, 143, 88, 255);
inline const ImU32 Blue       = IM_COL32(112, 92, 200, 255);
inline const ImU32 Pink       = IM_COL32(200, 72, 122, 255);
inline const ImU32 Teal       = IM_COL32(22, 140, 134, 255);
inline const ImU32 Coral      = IM_COL32(220, 96, 72, 255);

struct Fonts {
    ImFont* body = nullptr;
    ImFont* small = nullptr;
    ImFont* bold = nullptr;
    ImFont* title = nullptr;
    ImFont* story = nullptr;
    ImFont* big = nullptr;
    ImFont* hero = nullptr;
};
extern Fonts fonts;

void loadFonts(ImGuiIO& io, const std::string& extraText);
void apply();

}
