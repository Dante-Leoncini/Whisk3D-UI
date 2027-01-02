#ifndef ICONS_H
#define ICONS_H

#ifdef _WIN32
#ifndef W3D_SYMBIAN
    #include <windows.h>
#endif
#endif

#include <cstddef>
#include <vector>
#ifdef W3D_SYMBIAN
    #include <GLES/gl.h>
#else
    #include <GL/gl.h>
#endif

#include "UI.h" // para RowHeight

// Tamaños iniciales
extern GLshort IconMesh[8];
extern GLshort IconLineMesh[8];
extern int IconSize;
extern int IconSizeGS;

// dialecto C++03 compartido
struct IconType {
    enum Enum {
    camera,
    light,
    mesh,
    visible,
    hidden,
    archive,
    line,
    arrow,
    arrowRight,
    mirror,
    array,
    gamepad,
    instance,
    constraint,
    curve,
    texture,
    empty,
    list,
    grid,
    folder,
    photo,
    object,    // cubo (pestania "Objeto" y Add > Cube)
    material,  // pestania de mesh parts
    plane,     // Add > Plane
    circle,    // Add > Circle
    cone,      // Add > Cone
    normalVertex, // overlay normales: vertex normal
    normalCustom, // overlay normales: custom/split normal
    normalFace,   // overlay normales: face normal
    cylinder,     // Add > Cylinder
    selVertex,    // Edit Mode: seleccion de vertices (default)
    selEdge,      // Edit Mode: seleccion de bordes
    selFace,      // Edit Mode: seleccion de caras
    pivotMedian,     // Transform Pivot: punto medio
    pivotIndividual, // Transform Pivot: origenes individuales
    pivotActive,     // Transform Pivot: elemento activo
    pivotCursor,     // Transform Pivot: cursor 3D
    notifError,      // notificacion de ERROR (se pinta rojo)
    notifOk,         // notificacion OK/exito (se pinta verde)
    modifier,        // pestania "Modificadores" en Properties
    armature,        // esqueleto (Add > Armature / outliner)
    keyframe,        // rombo: tarjeta "Keyframe" del panel de propiedades
    monitor,         // pantalla: el menu "View" (sin texto, para ahorrar ancho de barra)
    snap,            // iman: el boton "Snap" de la barra del viewport3d
    save,            // diskette: Guardar proyecto (tarjeta Archivo)
    camera_off,      // camara TACHADA: el objeto no se renderiza (outliner)
    trash,           // tacho: item "Borrar" del menu Animacion (Delete Keyframe)
    plus,            // signo +: menu "Add"/Anadir de la barra del viewport
    selection,       // cursor/marco: boton "Seleccionar" de la barra (reemplaza el texto largo)
    // FALLOFF: la curva de caida de una herramienta con radio (menu Falloff del pincel). Cada
    // uno DIBUJA su curva, asi se eligen de un vistazo sin leer. Van en el orden del enum
    // W3dFalloffType salvo los que todavia no tienen arte (smooth, sharper, inverse square),
    // que caen a texto hasta que llegue el png.
    falloff_custom,
    falloff_smoother,
    falloff_sphere,
    falloff_root,
    falloff_sharp,
    falloff_linear,
    falloff_constant
        , minus, // signo -: modo "Restar" de una capa del Mix de animaciones
        equal,   // signo =: el modo Mix (capas mezcladas) y el modo "Mezclar" de una capa
        fog,     // tres lineas onduladas: el objeto Niebla (glFog en el arbol)
        clearz,  // capas con una goma: el objeto Limpiar Z
        clip,    // rectangulo punteado dentro de la pantalla: el objeto Recorte
        hitbox,  // caja de alambre con una marca: el objeto Hitbox (caja de deteccion)
        // el OUTLINER POR RECURSOS (selector de vista): los tipos de recurso que no tenian icono
        animation, // tira de pelicula con un "play": los animsets (clips de esqueleto)
        prefab,    // caja en perspectiva: un prefab (una "clase" instanciable)
        lib,       // libros en un estante: una libreria externa (otro .w3d de solo lectura)
        // (las raices ESCENA y JUEGO usan los iconos que ya habia: camera y gamepad)
        // la BIBLIOTECA (el outliner como explorador del .w3d): los tipos de archivo y el filtro
        sound,     // parlante con ondas: un sonido (.wav / .ogg)
        script,    // hoja con llaves: un script .lua
        video,     // pantalla con un "play": un video
        filter,    // embudo: el filtro por tipo de la biblioteca
        // las LIBRERIAS externas: lo que genera un proxy W3D es de SOLO LECTURA (outliner)
        lock,   // candado cerrado: de solo lectura (lo generado por un proxy de una libreria)
        // la INTERPOLACION de una key (timeline: Key > Interpolation Mode; Properties > Keyframe)
        interp_constant,   // escalon: el valor se queda y salta en la key siguiente
        interp_linear,     // recta
        interp_bezier,     // curva suave
        // un MAPA del material como NUMERO (para toda la superficie) en vez de una textura
        number,
        // un RELOJ: el tipo de viewport Linea de tiempo (el boton de tipo de su barra)
        clock,
        // dividir un viewport (el menu de tipo): dos cuadrados lado a lado (en columnas) o uno arriba del otro (en filas)
        columns,
        rows,
        // el menu de tipo: MAXIMIZAR (un rectangulo), MINIMIZAR (dos rectangulos superpuestos), EXPANDIR (flechas en las esquinas)
        maximize,
        minimize,
        expand,
        // el candado ABIERTO (el de la vista de camara: abierto = navegar te saca de la camara)
        lockOpen,
        // una TERMINAL (">_" en una ventana): el viewport Consola
        console,
        // las curvas de EASING (timeline: Set Keyframe Interpolation): por fuerza y con efecto
        interp_sine, interp_quad, interp_cubic, interp_quart, interp_quint, interp_expo, interp_circ,
        interp_back, interp_bounce, interp_elastic,
        // el EASING de esas curvas (Ctrl+E): automatico, al arrancar, al llegar, en las dos puntas
        ease_auto, ease_in, ease_out, ease_inout,
        // un PUNTO relleno: el Auto Keyframe del timeline (rojo = grabando)
        record,
        // los TIPOS DE HANDLE de un keyframe (timeline: Handle Type): un rombo y como salen sus brazos
        handle_free, handle_aligned, handle_vector, handle_auto, handle_autoclamped, handle_flat,
        scissors, copy, paste,  // Cortar / Copiar / Pegar (menu Objeto, click derecho, IDE)
        swap,                   // dos flechas, una a la derecha y otra a la izquierda: intercambiar dos viewports
        cross,                  // la CRUZ de tres ejes: el objeto Vacio (su pestania de Propiedades)
        sphere,                 // un circulo con su ecuador y su meridiano: el Vacio con forma de esfera
        undo, redo,             // la flecha curva para atras / para adelante (la de siempre: deshacer y rehacer)
        shortcut,               // la FLECHA DE ACCESO DIRECTO (caja negra con una flecha): un recurso EXTERNO (biblioteca)
        reload,                 // la flecha en circulo: ACTUALIZAR (el explorador de archivos, volver a leer una textura del disco)
        users,                  // dos personas: los USUARIOS de un recurso (la tarjeta Recurso: cuantos lo usan, seleccionarlos)
        close,                  // una X: CANCELAR / cerrar (el horneado de la luz mientras calcula)
        mouse,                  // un MOUSE: que se elige con el click / el dedo / el lapiz (el timeline: curva, keyframe o ambos)
        eyedropper,             // el CUENTAGOTAS: tomar un color de lo que se ve (el selector de color)
        particles,
        move,
        scale,
        rotate,
        autoMerge, extrude, screw, moreOptions, textLetter
    };
    Enum v;
    IconType(Enum e) : v(e) {}
    operator Enum() const { return v; }
};

const size_t ICON_TOTAL = (size_t)IconType::textLetter + 1;

struct IconRect {
    int x, y, w, h;
};

class IconUV {
    public:
        GLfloat uvs[8];
#ifdef W3D_SYMBIAN
        GLfloat uvsTri[12]; // strip expandido (driver del N95)
#endif
};

// ===================================================
//  Vector global de íconos UV
// ===================================================
extern std::vector<IconUV*> IconsUV;

// nombre estable de cada icono (el archivo atlas/icons/<nombre>.png del skin)
const char* IconName(int i);
void ParticleIconPixels(unsigned char* rgba);  // RGBA 10 x 10
// el INVERSO: indice del icono que se llama asi, -1 si no existe. Lo usa el codigo que elige
// el icono por NOMBRE en vez de por enum (ej: el falloff, que ya nombra su arte en su tabla).
int IconIndex(const char* name);
// arma IconsUV desde una lista de rects EXTERNA (el atlas dinamico); un rect con
// x = -1 usa el arte legacy de font.png (que vive en el (0,0) del atlas nuevo)
void CreateIconsFrom(const IconRect* list, int texW, int texH);

// ===================================================
// Funciones
// ===================================================
void SetIconScale(int scale);
void CreateIcons(int texW, int texH);

#endif
