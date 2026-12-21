#include "WhiskUI/draw/glesdraw.h"
#include "WhiskUI/core/UI.h"
#include "WhiskUI/theme/colors.h"
#include "w3dGraphics.h" // la abstraccion del engine (sin OpenGL directo)

// El dibujo 2D de la UI ya NO llama OpenGL directo: va por w3dEngine (gfx::), asi la UI
// es portable a cualquier backend grafico. UN solo camino para PC y Symbian: convierte
// los verts a FLOAT en un pool rotativo (el driver del N95 no quiere GL_SHORT) y dibuja
// con TRIANGLES/LINES por DrawArrays (glDrawElements GL_LINES no anda en el N95).
namespace gfx = w3dEngine;

// (las ranuras tienen que durar hasta que la GPU LEA los vertices. En la PSP y la 3DS la lista del cuadro los lee
//  despues, asi que hacen falta muchas; con GL, GLdc, Vulkan y el lote de GLES2 se leen -o se copian- en la llamada
//  misma, y 256 ranuras eran 256 KB de la RAM de la Dreamcast y del N95 para nada)
#if defined(W3D_PSP) || defined(W3D_3DS) || defined(W3D_VITA)
static const int KPoolSlots = 256;
#else
static const int KPoolSlots = 16;
#endif
static GLfloat gPoolV[KPoolSlots][128]; // hasta 64 vertices xy float
static GLfloat gPoolU[KPoolSlots][128];
static int gPoolIdx = 0;

int W3dScreenHeight = 0; // alto de pantalla (flip de Y; lo setea main.cpp / el container)

void W3dDrawStrip4(const GLshort* aVerts8, const GLfloat* aUVs8) {
    GLfloat* v = gPoolV[gPoolIdx];
    GLfloat* u = gPoolU[gPoolIdx];
    gPoolIdx = (gPoolIdx + 1) % KPoolSlots;
    // strip 0,1,2,3 -> triangulos 0,1,2 + 2,1,3
    static const int KOrder[6] = { 0, 1, 2, 2, 1, 3 };
    for (int i = 0; i < 6; i++) {
        v[i*2 + 0] = (GLfloat)aVerts8[KOrder[i]*2 + 0];
        v[i*2 + 1] = (GLfloat)aVerts8[KOrder[i]*2 + 1];
        u[i*2 + 0] = aUVs8[KOrder[i]*2 + 0];
        u[i*2 + 1] = aUVs8[KOrder[i]*2 + 1];
    }
    gfx::VertexPointer2f(0, v);
    gfx::TexCoordPointer2f(0, u);
    gfx::DrawTrianglesArray(6);
}

void W3dDrawElemsB(const GLshort* aVerts, const GLfloat* aUVs,
                   const GLubyte* aIdx, int aCount) {
    if (aCount > 64) aCount = 64;
    GLfloat* v = gPoolV[gPoolIdx];
    GLfloat* u = gPoolU[gPoolIdx];
    gPoolIdx = (gPoolIdx + 1) % KPoolSlots;
    for (int i = 0; i < aCount; i++) {
        int vi = aIdx[i];
        v[i*2 + 0] = (GLfloat)aVerts[vi*2 + 0];
        v[i*2 + 1] = (GLfloat)aVerts[vi*2 + 1];
        u[i*2 + 0] = aUVs[vi*2 + 0];
        u[i*2 + 1] = aUVs[vi*2 + 1];
    }
    gfx::VertexPointer2f(0, v);
    gfx::TexCoordPointer2f(0, u);
    gfx::DrawTrianglesArray(aCount);
}

void W3dDrawLinesS(int aLineWidth, int aCount,
                   const GLshort* aVerts3, const GLushort* aIdx) {
    GLfloat* v = gPoolV[gPoolIdx];
    gPoolIdx = (gPoolIdx + 1) % KPoolSlots;
    int n = aCount * 2;
    if (n > 42) n = 42; // 42 vertices x 3 = 126 floats (slot de 128)
    for (int i = 0; i < n; i++) {
        int vi = aIdx[i];
        v[i*3 + 0] = (GLfloat)aVerts3[vi*3 + 0];
        v[i*3 + 1] = (GLfloat)aVerts3[vi*3 + 1];
        v[i*3 + 2] = (GLfloat)aVerts3[vi*3 + 2];
    }
    gfx::LineWidth((float)aLineWidth);
    gfx::VertexPointer3f(0, v);
    gfx::TexCoordPointer2f(12, v); // texcoord dummy valido (lee xy del propio vertice)
    gfx::DrawLines(n);
}

void W3dDrawLinesF(const GLfloat* aVerts3, const GLushort* aIdx, int aIdxCount) {
    // en TANDAS de 40 vertices (pares): el piso manda 96 indices
    int done = 0;
    while (done < aIdxCount) {
        int n = aIdxCount - done;
        if (n > 40) n = 40;
        GLfloat* v = gPoolV[gPoolIdx];
        gPoolIdx = (gPoolIdx + 1) % KPoolSlots;
        for (int i = 0; i < n; i++) {
            int vi = aIdx[done + i];
            v[i*3 + 0] = aVerts3[vi*3 + 0];
            v[i*3 + 1] = aVerts3[vi*3 + 1];
            v[i*3 + 2] = aVerts3[vi*3 + 2];
        }
        gfx::VertexPointer3f(0, v);
        gfx::TexCoordPointer2f(12, v); // texcoord dummy valido
        gfx::DrawLines(n);
        done += n;
    }
}
// w3dSetColor: es del engine (w3dBase.h), vive en w3dGraphics.cpp (PC + Symbian)

static GLfloat scrollbarUV[2][16];
void CalcScrollUV(int texW, int texH) {
    if (texW <= 0 || texH <= 0) return;
    const float u[2][2] = {{116.0f / texW, 119.0f / texW}, {120.0f / texW, 127.0f / texW}};
    const float v[4] = {109.0f / texH, 111.0f / texH, 112.0f / texH, 114.0f / texH};
    for (int style = 0; style < 2; ++style) {
        for (int i = 0; i < 8; ++i) {
            scrollbarUV[style][2 * i] = u[style][i % 2];
            scrollbarUV[style][2 * i + 1] = v[i / 2];
        }
    }
}
int W3dScrollbarWidth(bool expanded) { return GlobalScale * (expanded ? 7 : 3); }
void W3dDrawScrollbarThumb(int edge, int start, int length, bool horizontal, bool hover, bool pressed) {
    if (length <= 0) return;
    const bool expanded = hover || pressed;
    const int thickness = W3dScrollbarWidth(expanded);
    const int cap = length / 2 < 2 * GlobalScale ? length / 2 : 2 * GlobalScale;
    const int along[4] = {start, start + cap, start + length - cap, start + length};
    GLshort mesh[16];
    for (int i = 0; i < 8; ++i) {
        const int across = edge - (i % 2) * thickness;
        mesh[2 * i] = (GLshort)(horizontal ? along[i / 2] : across);
        mesh[2 * i + 1] = (GLshort)(horizontal ? across : along[i / 2]);
    }
    static const GLubyte indices[] = {0,1,2, 2,1,3, 2,3,4, 4,3,5, 4,5,6, 6,5,7};
    SetColorID(pressed ? ColorID::accent : hover ? ColorID::white : ColorID::grayUI);
    W3dDrawElemsB(mesh, scrollbarUV[expanded ? 1 : 0], indices, 18);
}
