#ifndef TEXT2_D_H
#define TEXT2_D_H
#include "WhiskUI/objects/Element2D.h"
#include "animation/Animation.h"

// =====================================================================
//  Text uses the canvas layout under a UI. In world space the same node
//  supplies a bitmap surface or an extruded outline mesh.
// =====================================================================
class Mesh;
class Material;
struct WorldTextCache;
class Text2D : public Element2D {
public:
    std::string text;    // lo que dice ("Texto" por defecto)
    float size;          // alto de fuente, en px del lienzo (ignorado con autoSize; con
                          // sizeMode ESCALADO se multiplica por la escala de pantalla)
    int   alignH;         // 0 = izquierda, 1 = centro, 2 = derecha (tambien alinea las lineas)
    int   alignV;         // 0 = arriba,    1 = centro, 2 = abajo
    float color[4];       // RGBA 0..1 (lo edita el ColorPicker en vivo)
    int   palColor;       // indice en la paleta del UI (-1 = color propio)
    std::string source;   // ruta de un .ttf; "" = la fuente de Whisk3D (Inter)
    // FUENTE BITMAP (pixel-art): ruta de un .png con su .json de glifos AL LADO
    // (mismo nombre, extension .json; formato de tools/build_fuente.py: alto_linea +
    // glifos {char: {x,y,w,h,avance}}). Si esta seteada MANDA sobre 'fuente'; si el
    // archivo falta se cae a 'fuente' (fallback silencioso). Se dibuja pixel-perfect
    // (NEAREST + escala entera), como la fuente default de Whisk3D.
    std::string fontBitmap;
    // TIPO del contenido: 0 = string (tal cual), 1 = number (entero), 2 = float (con
    // 'decimales' a la derecha; 0 decimales = no se ven). Para los HUD numericos.
    int   type;
    float decimals;
    // LINEAS: 0 = todo en una sola linea; 1 = salta de linea por PALABRAS (espacios);
    // 2 = salta desde cualquier parte. El ancho disponible es el rect de referencia.
    int   lines;
    bool  autoSize;        // ajustar el tamano de fuente al area disponible

    std::string outlineFallback;
    static std::string DefaultFontFolder();
    std::string OutlinePath() const;
    bool solid, bold, italic;
    float depth, resolution, renderResolution, spacing, lineSpacing;
    Material* material;
    std::vector<std::string> textValues; // stable indices for discrete text keyframes
    int TextIndex(const std::string& value, bool add) {
        for(size_t i=0;i<textValues.size();++i) if(textValues[i]==value) return (int)i;
        if(!add) return -1;
        textValues.push_back(value); return (int)textValues.size()-1;
    }
    const std::string* TextForKey(float index) const {
        return index >= 0 && index < (float)textValues.size() && index == (size_t)index
            ? &textValues[(size_t)index] : NULL;
    }
    void ApplyTextKey(const AnimProperty& channel, float frame) {
        if (const std::string* value = TextForKey(channel.EvalF(frame, -1.0f))) text = *value;
    }
    WorldTextCache* worldCache;
    bool InCanvas() const {
        for (Object* p = Parent; p; p = p->Parent)
            if (p->getType() == ObjectType::ui) return true;
        return false;
    }
    bool DrawsSomething() W3D_OVERRIDE { return !InCanvas(); }
    void RenderObject() W3D_OVERRIDE;
    Vector3 PointFocus() const W3D_OVERRIDE;
    float FocusRadius() const W3D_OVERRIDE;
    Mesh* Geometry(bool finalRender);
    bool BuildTextMesh(Mesh* out, bool finalRender);
    bool SpritePixels(std::vector<unsigned char>& pixels, int& w, int& h);
    void CopyText(const Text2D& from);
    ~Text2D();
    Text2D(Object* parent = NULL, Vector3 pos = Vector3(0,0,0))
        : Element2D(parent, "Text", pos) {
        solid = bold = italic = false;
        depth = 0.12f; resolution = 3; renderResolution = 8;
        spacing = lineSpacing = 1; material = NULL; worldCache = NULL;
        text = "Text";
        size = 64.0f;
        alignH = 1; alignV = 1;   // centrado: lo natural para armar un HUD
        color[0] = color[1] = color[2] = color[3] = 1.0f;
        type = 0; decimals = 2.0f;
        palColor = -1;
        lines = 0; autoSize = false;
    }
    ObjectType getType() W3D_OVERRIDE { return ObjectType::text2d; }
};
#endif
