#include "WhiskUI/draw/icons.h"

// Variables globales
GLshort IconMesh[8] = { 0,0, 10,0, 0,10, 10,10 };
GLshort IconLineMesh[8] = { 0,0, (GLshort)(RowHeight),0, 0, (GLshort)(RowHeight), (GLshort)(RowHeight), (GLshort)(RowHeight) };

int IconSize = 10;
int IconSizeGS = IconSize;

std::vector<IconUV*> IconsUV;

// ---------------------------------------------------
// Funciones
// ---------------------------------------------------
void SetIconScale(int scale){
    IconSizeGS = IconSize * scale;
    IconMesh[2] = IconMesh[5] = IconMesh[6] = IconMesh[7] = IconSize * scale;
    IconLineMesh[2] = IconLineMesh[5] = IconLineMesh[6] = IconLineMesh[7] = (GLshort)(RowHeight * scale);
}

// el nombre de cada icono, EN EL ORDEN del enum (para los pngs individuales del skin)
static const char* KNames[ICON_TOTAL] = {
    "camera", "light", "mesh", "visible", "hidden", "archive", "line", "arrow",
    "arrowRight", "mirror", "array", "gamepad", "instance", "constraint", "curve",
    "texture", "empty", "list", "grid", "folder", "photo", "object",
    "material", "plane", "circle", "cone", "normalVertex", "normalCustom",
    "normalFace", "cylinder", "selVertex", "selEdge", "selFace", "pivotMedian",
    "pivotIndividual", "pivotActive", "pivotCursor", "notifError", "notifOk",
    "modifier", "armature", "keyframe", "monitor", "snap", "save", "camera_off",
    "trash", "plus", "selection",
    "falloff_custom", "falloff_smoother", "falloff_sphere", "falloff_root",
    "falloff_sharp", "falloff_linear", "falloff_constant",
    "minus", "equal", "fog", "clearz", "clip", "hitbox",
    "animation", "prefab", "lib",
    "sound", "script", "video", "filter",
    "lock",
    "interp_constant", "interp_linear", "interp_bezier",
    "number", "clock", "columns", "rows", "maximize", "minimize", "expand",
    "lock_open", "console",
    "interp_sine", "interp_quad", "interp_cubic", "interp_quart", "interp_quint", "interp_expo", "interp_circ", "interp_back", "interp_bounce", "interp_elastic", "ease_auto", "ease_in", "ease_out", "ease_inout", "record",
    "handle_free", "handle_aligned", "handle_vector", "handle_auto", "handle_autoclamped", "handle_flat",
    "scissors", "copy", "paste", "swap", "cross", "sphere", "undo", "redo", "shortcut", "reload", "users", "close", "mouse", "eyedropper", "particles", "move", "scale", "rotate", "autoMerge", "extrude", "screw", "moreOptions", "textLetter"
};
const char* IconName(int i) {
    return (i >= 0 && i < (int)ICON_TOTAL) ? KNames[i] : "";
}

void ParticleIconPixels(unsigned char* rgba) {
    static const char* const rows[10] = {
        ".....#....",
        "....###...",
        "....##.#..",
        "..#.####..",
        "..######..",
        ".########.",
        ".####o###.",
        ".###ooo##.",
        "..##oo##..",
        "...####...",
    };
    for (int y = 0; y < 10; ++y)
        for (int x = 0; x < 10; ++x) {
            const char p = rows[y][x];
            unsigned char* px = rgba + 4 * (10 * y + x);
            px[0] = px[1] = px[2] = p == 'o' ? 105 : 255;
            px[3] = p == '.' ? 0 : 255;
        }
}

int IconIndex(const char* name) {
    if (!name || !*name) return -1;
    for (int i = 0; i < (int)ICON_TOTAL; i++) {
        const char* a = KNames[i]; const char* b = name;
        while (*a && *a == *b) { a++; b++; }
        if (!*a && !*b) return i;
    }
    return -1;
}

// la tabla LEGACY: donde vive cada icono ADENTRO de font.png (sigue siendo el
// fallback de los iconos sin png individual, y el camino entero sin atlas/)
static const IconRect* TableLegacy() {
    static IconRect list[ICON_TOTAL] = {
        {  1, 117, 10, 10 }, // camera
        { 13, 117, 10, 10 }, // light
        { 24, 117, 10, 10 }, // mesh
        { 36, 117, 10, 10 }, // visible
        { 48, 117, 10, 10 }, // hidden
        { 60, 117, 10, 10 }, // archive
        { 72, 117, 10, 10 }, // line
        { 84, 117, 10, 10 }, // arrow
        { 96, 117, 10, 10 }, // arrowRight
        { 1,  93, 10, 10 }, // mirror
        { 25, 93, 10, 10 }, // array
        { 37, 93, 10, 10 },  // gamepad
        { 49, 93, 10, 10 }, // instance
        { 61, 93, 10, 10 }, //constraint
        { 73, 93, 10, 10 }, //curve
        {  1, 105, 10, 10 }, //textura (el arte arranca en 1,105)
        {  1,  81, 10, 10 }, //empty
        { 97, 105, 10, 10 }, // lista
        { 85, 105, 10, 10 }, // cuadricula
        { 85,  81, 10, 10 }, // carpeta (coloreable; modos lista y cuadricula)
        { 61, 105, 10, 10 }, // foto (imagenes: png/jpg/bmp...)
        { 49,  81, 10, 10 }, // object (cubo)
        { 13,  81, 10, 10 }, // material
        { 37,  81, 10, 10 }, // plane
        { 25,  81, 10, 10 }, // circle
        { 73,  81, 10, 10 }, // cono
        { 85,  69, 10, 10 }, // normalVertex
        { 85,  57, 10, 10 }, // normalCustom
        { 97,  57, 10, 10 }, // normalFace
        { 61,  81, 10, 10 }, // cilindro
        { 109, 57, 10, 10 }, // selVertex
        { 109, 45, 10, 10 }, // selEdge
        { 109, 33, 10, 10 }, // selFace
        { 117, 23, 10, 10 }, // pivotMedian
        { 117, 12, 10, 10 }, // pivotIndividual
        { 117,  1, 10, 10 }, // pivotActive
        { 106,  1, 10, 10 }, // pivotCursor
        { 106, 23, 10, 10 }, // notifError (cruz, se pinta rojo)
        { 106, 12, 10, 10 }, // notifOk (check, se pinta verde)
        {  95,  1, 10, 10 }, // modificador (pestania Modificadores)
        {  73, 69, 10, 10 }, // armature (esqueleto)
        {  95, 12, 10, 10 }, // keyframe (rombo): pos real del diamante en font.png (antes {94,10} lo recortaba)
        {  84, 45, 10, 10 }, // monitor (pantalla): el menu "View"
        {  84, 20, 10, 10 }, // snap (iman)
        {  60, 117, 10, 10 }, // guardar (fallback: el archivador legacy si falta el png)
        {   1, 117, 10, 10 }, // camera_off (fallback: la camara legacy si falta el png)
        { 106, 23, 10, 10 }, // borrar (fallback: la cruz de notifError si falta el png)
        {  49, 81, 10, 10 }, // mas (fallback: el cubo/object si falta el png)
        { 109, 57, 10, 10 }, // seleccion (fallback: selVertex si falta el png)
        // los falloff son arte NUEVO (no existen en font.png): sin su png caen todos a la
        // rayita legacy, que al menos se lee como "una curva" y no como un icono equivocado.
        {  72, 117, 10, 10 }, // falloff_custom
        {  72, 117, 10, 10 }, // falloff_smoother
        {  72, 117, 10, 10 }, // falloff_sphere
        {  72, 117, 10, 10 }, // falloff_root
        {  72, 117, 10, 10 }, // falloff_sharp
        {  72, 117, 10, 10 }, // falloff_linear
        {  72, 117, 10, 10 }, // falloff_constant
        // menos / igual: arte NUEVO (sin su png caen al "mas")
        {  49, 81, 10, 10 }, // menos
        {  49, 81, 10, 10 }, // igual
        { 109, 57, 10, 10 }, // niebla (arte NUEVO: sin su png cae a un icono cualquiera)
        { 109, 57, 10, 10 }, // limpiarz (idem)
        { 109, 57, 10, 10 }, // recorte (idem)
        { 109, 57, 10, 10 }, // hitbox (idem)
        // los del outliner por recursos: arte NUEVO. Sin su png caen al icono legacy mas parecido
        {  73, 93, 10, 10 }, // animacion (la curva)
        {  97, 105, 10, 10 }, // prefab: las tres filas del atlas legacy
        {  85, 81, 10, 10 }, // libreria (la carpeta)
        // los de la BIBLIOTECA: arte NUEVO. Sin su png caen al icono legacy mas parecido
        { 109, 57, 10, 10 }, // sonido
        {  73, 93, 10, 10 }, // script
        {  73, 93, 10, 10 }, // video
        { 109, 57, 10, 10 }, // filtro
        // el de las librerias: arte NUEVO. Sin su png cae a la carpeta (el de la libreria)
        {  85, 81, 10, 10 }, // candado
        // los de la interpolacion: arte NUEVO. Sin su png caen a la rayita (se lee como "una curva")
        {  72, 117, 10, 10 }, // interp_constant
        {  72, 117, 10, 10 }, // interp_linear
        {  72, 117, 10, 10 }, // interp_bezier
        {  72, 117, 10, 10 }, // numero (arte NUEVO: sin su png, la rayita)
        {  72, 117, 10, 10 }, // reloj (arte NUEVO: sin su png, la rayita)
        {  72, 117, 10, 10 }, // columnas (idem)
        {  72, 117, 10, 10 }, // filas (idem)
        {  72, 117, 10, 10 }, // maximizar (idem)
        {  72, 117, 10, 10 }, // minimizar (idem)
        {  72, 117, 10, 10 }, // expandir (idem)
        {  85, 81, 10, 10 },  // candado_abierto (arte NUEVO: sin su png, la carpeta como el candado)
        {  73, 93, 10, 10 },  // consola (arte NUEVO: sin su png, el del script)
        // las curvas de easing + su easing + el punto del auto key: arte NUEVO. Sin su png, la rayita
        {  72, 117, 10, 10 }, // interp_sine
        {  72, 117, 10, 10 }, // interp_quad
        {  72, 117, 10, 10 }, // interp_cubic
        {  72, 117, 10, 10 }, // interp_quart
        {  72, 117, 10, 10 }, // interp_quint
        {  72, 117, 10, 10 }, // interp_expo
        {  72, 117, 10, 10 }, // interp_circ
        {  72, 117, 10, 10 }, // interp_back
        {  72, 117, 10, 10 }, // interp_bounce
        {  72, 117, 10, 10 }, // interp_elastic
        {  72, 117, 10, 10 }, // ease_auto
        {  72, 117, 10, 10 }, // ease_in
        {  72, 117, 10, 10 }, // ease_out
        {  72, 117, 10, 10 }, // ease_inout
        {  72, 117, 10, 10 }, // grabar
        {  72, 117, 10, 10 }, // handle_free
        {  72, 117, 10, 10 }, // handle_aligned
        {  72, 117, 10, 10 }, // handle_vector
        {  72, 117, 10, 10 }, // handle_auto
        {  72, 117, 10, 10 }, // handle_autoclamped
        {  72, 117, 10, 10 }, // handle_flat
        {  72, 117, 10, 10 }, // tijera (sin arte en font.png: su png en atlas/icons/)
        {  72, 117, 10, 10 }, // copiar
        {  72, 117, 10, 10 }, // pegar
        {  72, 117, 10, 10 }, // intercambiar (idem)
        {  72, 117, 10, 10 }, // cruz (idem: el Vacio)
        {  72, 117, 10, 10 }, // esfera (idem)
        {  72, 117, 10, 10 }, // deshacer (idem)
        {  72, 117, 10, 10 }, // rehacer (idem)
        {  72, 117, 10, 10 }, // atajo (idem: un recurso externo en la biblioteca)
        {  72, 117, 10, 10 }, // recargar (idem: actualizar)
        {  72, 117, 10, 10 }, // usuarios (idem: los usuarios de un recurso)
        {  72, 117, 10, 10 }, // cerrar (idem: una X, cancelar)
        {  72, 117, 10, 10 }, // raton (idem: el modo de seleccion del timeline)
        {  72, 117, 10, 10 }, // cuentagotas (idem: el selector de color)
        {  72, 117, 10, 10 }, // partículas (atlas/icons/particles.png)
        {  84, 117, 10, 10 }, // mover: flecha del atlas legacy
        { 109,  57, 10, 10 }, // escalar: selección del atlas legacy
        {  84, 117, 10, 10 }, // rotar
        { 109,  57, 10, 10 }, // auto merge (fallback)
        {  84, 117, 10, 10 }, // extrude
        {  84, 117, 10, 10 }, // screw (legacy skin fallback)
        {  72, 117, 10, 10 }, // options
        {  72, 117, 10, 10 }  // text (legacy skin fallback)
    };
    return list;
}

void CreateIconsFrom(const IconRect* list, int texW, int texH){
    const IconRect* legacy = TableLegacy();

    // limpia por si se llama más de una vez
    IconsUV.clear();

    for (size_t i = 0; i < ICON_TOTAL; ++i) {
        IconUV* NewIcon = new IconUV();
        // x = -1: el icono no tiene png individual -> su arte de siempre en font.png
        // (que el atlas dinamico deja ENTERO en el (0,0), asi el rect legacy vale igual)
        const IconRect& r = (list[i].x >= 0) ? list[i] : legacy[i];

        GLfloat u1 = (GLfloat)r.x / texW;
        GLfloat u2 = (GLfloat)(r.x + r.w) / texW;
        GLfloat v1 = (GLfloat)r.y / texH;
        GLfloat v2 = (GLfloat)(r.y + r.h) / texH;

        NewIcon->uvs[0] = u1; NewIcon->uvs[1] = v1; // top-left
        NewIcon->uvs[2] = u2; NewIcon->uvs[3] = v1; // top-right
        NewIcon->uvs[4] = u1; NewIcon->uvs[5] = v2; // bottom-left
        NewIcon->uvs[6] = u2; NewIcon->uvs[7] = v2; // bottom-right

#ifdef W3D_SYMBIAN
        static const int KOrder[6] = { 0, 1, 2, 2, 1, 3 };
        for (int t = 0; t < 6; t++) {
            NewIcon->uvsTri[t*2 + 0] = NewIcon->uvs[KOrder[t]*2 + 0];
            NewIcon->uvsTri[t*2 + 1] = NewIcon->uvs[KOrder[t]*2 + 1];
        }
#endif

        IconsUV.push_back(NewIcon);
    }
}

void CreateIcons(int texW, int texH){
    CreateIconsFrom(TableLegacy(), texW, texH);
}
