#ifndef COLORS_H
#define COLORS_H

#ifdef _WIN32
#ifndef W3D_SYMBIAN
    #include <windows.h>
#endif
#endif

#ifdef W3D_SYMBIAN
    #include <GLES/gl.h>
#else
    #include <GL/gl.h>
    #include <cstdint>
#endif

// Paleta de la UI (roles genericos). Dialecto C++03 compartido (RVCT no tiene enum class).
struct ColorID {
    enum Enum {
        background,
        white,
        accent,
        accentDark,
        black,
        gray,
        headerColor,
        blackTransparent,
        grayUI,
        grayLine, // gris medio (0x494949) para lineas del timeline
        timelineRuler,
        checkboxOff,
        checkboxOn,
        checkboxMark,
        inputBackground,
        dropdownBackground,
        controlFocus,
        Count
    };
    Enum v;
    ColorID(Enum e) : v(e) {}
    operator Enum() const { return v; }
};

extern GLubyte ColorListUbyte[ColorID::Count][4];
extern float ColorList[ColorID::Count][4];

// Setea el color de dibujo a un ColorID de la paleta (alpha opcional). Colapsa el patron repetido
// w3dEngine::Color4f(ColorList[ColorID::X][0..2], a) que estaba copiado en decenas de lugares.
void SetColorID(ColorID id, float a = 1.0f);

// Carga la paleta de la UI desde un skin.start ("nombre r g b a" por linea; ignora
// los nombres que no reconoce). Devuelve false si no pudo abrir el archivo.
bool loadColorsW3d(const char* aPath);
void SetMissingControlColors(const bool* loaded);

#endif // COLORS_H
