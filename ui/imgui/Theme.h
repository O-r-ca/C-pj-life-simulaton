#pragma once
#include <imgui.h>

#include <string>

namespace theme {

inline ImU32 rgb(int r, int g, int b, int a = 255) { return IM_COL32(r, g, b, a); }

inline const ImU32 Bg         = IM_COL32(13, 16, 23, 255);
inline const ImU32 Panel      = IM_COL32(17, 21, 30, 255);
inline const ImU32 Card       = IM_COL32(22, 27, 38, 255);
inline const ImU32 CardHover  = IM_COL32(30, 36, 50, 255);
inline const ImU32 Border     = IM_COL32(38, 44, 58, 255);
inline const ImU32 Track      = IM_COL32(34, 40, 54, 255);
inline const ImU32 Text       = IM_COL32(232, 228, 216, 255);
inline const ImU32 TextDim    = IM_COL32(138, 143, 156, 255);
inline const ImU32 TextFaint  = IM_COL32(96, 102, 116, 255);
inline const ImU32 Gold       = IM_COL32(212, 168, 75, 255);
inline const ImU32 GoldHover  = IM_COL32(228, 188, 100, 255);
inline const ImU32 Green      = IM_COL32(127, 185, 138, 255);
inline const ImU32 Blue       = IM_COL32(140, 155, 224, 255);
inline const ImU32 Pink       = IM_COL32(208, 122, 154, 255);
inline const ImU32 Teal       = IM_COL32(95, 181, 176, 255);
inline const ImU32 Coral      = IM_COL32(224, 123, 106, 255);

struct Fonts {
    ImFont* body = nullptr;   
    ImFont* small = nullptr;  
    ImFont* bold = nullptr; 
    ImFont* title = nullptr;  
    ImFont* serif = nullptr;  
    ImFont* big = nullptr;    
};
extern Fonts fonts;

void loadFonts(ImGuiIO& io, const std::string& extraText);
void apply();  

}  // namespace theme
