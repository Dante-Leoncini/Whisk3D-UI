#include "colors.h"
#include "w3dGraphics.h" // w3dEngine::Color4f (SetColorID)

#include <fstream>
#include <sstream>
#include <string>

float ColorList[ColorID::Count][4] = {
    { 0.22f,  0.28f,  0.25f,  1.0f  },  // background
    { 1.0f,   1.0f,   1.0f,   1.0f  },  // blanco
    { 0.91f,  0.50f,  0.98f,  1.0f  },  // accent
    { 0.48f,  0.30f,  1.0f,   1.0f  },  // accentDark
    { 0.0f,   0.0f,   0.0f,   1.0f  },  // negro
    { 0.12f,  0.12f,  0.12f,  1.0f  },  // gris
    { 0.22f,  0.22f,  0.22f,  1.0f  },  // headerColor
    { 0.0f,   0.0f,   0.0f,   0.25f },  // blackTransparent
    { 0.757f, 0.757f, 0.757f, 1.0f  },  // grayUI
    { 0.286f, 0.286f, 0.286f, 1.0f  },  // grayLine (0x494949)
    { 0.22f,  0.22f,  0.22f,  1.0f  },  // timelineRuler
    { 0.22f,  0.28f,  0.25f,  1.0f  },  // checkboxOff
    { 0.757f, 0.757f, 0.757f, 1.0f  },  // checkboxOn
    { 0.22f,  0.28f,  0.25f,  1.0f  },  // checkboxMark
    { 0.22f,  0.28f,  0.25f,  1.0f  },  // inputBackground
    { 0.12f,  0.12f,  0.12f,  1.0f  },  // dropdownBackground
    { 0.91f,  0.50f,  0.98f,  1.0f  }   // controlFocus
};

GLubyte ColorListUbyte[ColorID::Count][4] = {
    { (GLubyte)(0.22*255),  (GLubyte)(0.28*255),  (GLubyte)(0.25*255),  255 },
    { 255, 255, 255, 255 },
    { (GLubyte)(0.91*255),  (GLubyte)(0.50*255),  (GLubyte)(0.98*255),  255 },
    { (GLubyte)(0.48*255),  (GLubyte)(0.30*255),  255,                  255 },
    { 0, 0, 0, 255 },
    { (GLubyte)(0.12*255),  (GLubyte)(0.12*255),  (GLubyte)(0.12*255),  255 },
    { (GLubyte)(0.22*255),  (GLubyte)(0.22*255),  (GLubyte)(0.22*255),  255 },
    { 0, 0, 0, (GLubyte)(0.25*255) },
    { (GLubyte)(0.757*255), (GLubyte)(0.757*255), (GLubyte)(0.757*255), 255 },
    { 0x49, 0x49, 0x49, 255 },
    { 56, 56, 56, 255 },
    { 56, 71, 63, 255 },
    { 193, 193, 193, 255 },
    { 56, 71, 63, 255 },
    { 56, 71, 63, 255 },
    { 30, 30, 30, 255 },
    { 232, 127, 249, 255 }
};

static int W3dColorIdByName(const std::string& n) {
    if (n == "background") return ColorID::background;
    if (n == "white") return ColorID::white;
    if (n == "accent") return ColorID::accent;
    if (n == "accentDark") return ColorID::accentDark;
    if (n == "black") return ColorID::black;
    if (n == "gray") return ColorID::gray;
    if (n == "headerColor") return ColorID::headerColor;
    if (n == "blackTransparent") return ColorID::blackTransparent;
    if (n == "grayUI") return ColorID::grayUI;
    if (n == "grayLine") return ColorID::grayLine;
    if (n == "timelineRuler") return ColorID::timelineRuler;
    if (n == "checkboxOff") return ColorID::checkboxOff;
    if (n == "checkboxOn") return ColorID::checkboxOn;
    if (n == "checkboxMark") return ColorID::checkboxMark;
    if (n == "inputBackground") return ColorID::inputBackground;
    if (n == "dropdownBackground") return ColorID::dropdownBackground;
    if (n == "controlFocus") return ColorID::controlFocus;
    return -1;
}

bool loadColorsW3d(const char* aPath) {
    std::ifstream file(aPath);
    if (!file.is_open()) {
        return false;
    }
    bool loaded[ColorID::Count] = { false };
    std::string line;
    while (std::getline(file, line)) {
        std::istringstream ls(line);
        std::string name;
        float r, g, b, a;
        if (!(ls >> name >> r >> g >> b >> a)) continue;
        int id = W3dColorIdByName(name);
        if (id < 0) continue;
        loaded[id] = true;
#ifndef __ANDROID__
        ColorList[id][0] = r;
        ColorList[id][1] = g;
        ColorList[id][2] = b;
        ColorList[id][3] = a;
#endif
        ColorListUbyte[id][0] = (GLubyte)(r * 255.0f);
        ColorListUbyte[id][1] = (GLubyte)(g * 255.0f);
        ColorListUbyte[id][2] = (GLubyte)(b * 255.0f);
        ColorListUbyte[id][3] = (GLubyte)(a * 255.0f);
    }
    SetMissingControlColors(loaded);
    return true;
}

void SetMissingControlColors(const bool* loaded) {
    const int fallback[][2] = {
        { ColorID::timelineRuler, ColorID::background },
        { ColorID::checkboxOff, ColorID::background },
        { ColorID::checkboxOn, ColorID::grayUI },
        { ColorID::checkboxMark, ColorID::background },
        { ColorID::inputBackground, ColorID::background },
        { ColorID::dropdownBackground, ColorID::gray },
        { ColorID::controlFocus, ColorID::accent }
    };
    for (size_t row = 0; row < sizeof(fallback) / sizeof(fallback[0]); row++) {
        const int i = fallback[row][0], source = fallback[row][1];
        if (loaded[i]) continue;
        for (int k = 0; k < 4; k++) {
            ColorList[i][k] = ColorList[source][k];
            ColorListUbyte[i][k] = ColorListUbyte[source][k];
        }
    }
}

void SetColorID(ColorID id, float a){
    const float* c = ColorList[static_cast<int>(id)];
    w3dEngine::Color4f(c[0], c[1], c[2], a);
}
