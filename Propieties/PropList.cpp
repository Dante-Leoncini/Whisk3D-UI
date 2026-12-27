#include "WhiskUI/draw/MeshModifierIcon.h"
#include "PropList.h"
#include "w3dGraphics.h"
#include "objects/Armature.h"                 // modo 5: clips de animacion del esqueleto
#include "edit/MeshParts.h"
#include <cstdio>
#include <cmath>
#include <algorithm>
#include "animation/SkeletalAnimation.h"      // SkeletalAnimation (name de cada clip)
#include "animation/VertexAnimation.h"        // modo 7: animaciones del objeto + hooks
#include "animation/Armature2DAnimation.h"    // modo 10: Arm2DSetActive (cambiar de rig 2D recarga el rango)
#include "script/W3dScript.h"                 // modo 12: W3dScriptData (los scripts lua del objeto)
#include "WhiskUI/draw/icons.h"               // modo 13: el ojo de cada capa del mix
#include "WhiskUI/draw/glesdraw.h"            // W3dDrawStrip4 (el icono)
#include "WhiskUI/theme/colors.h"             // modo 14: el gris del checkbox apagado
#include "WhiskUI/widgets/Button.h"           // el campo de renombrar en linea

// modo 13 (arbol del MIX): los instala Properties.cpp
int  (*MixRowsCount)() = 0;
std::string (*MixRowText)(int) = 0;
int  (*MixRowLevel)(int) = 0;
int  (*MixRowEye)(int) = 0;
void (*MixRowSelect)(int) = 0;
int (*RoutineRowsCount)(Object*) = 0;
std::string (*RoutineRowText)(Object*, int) = 0;
void (*RoutineRowSelect)(Object*, int) = 0;
int (*RoutineRowIcon)(Object*, int) = 0;
int (*RoutineRowValue)(Object*, int, float*) = 0;
int g_routineRowDestination = -1;
int (*LayerTexRowsCount)() = 0;
std::string (*LayerTexRowText)(int) = 0;
void (*LayerTexRowSelect)(int) = 0;
int (*LayerTexActiveRow)() = 0;
int (*LayerMatRowsCount)() = 0;
std::string (*LayerMatRowText)(int) = 0;
void (*LayerMatRowSelect)(int) = 0;
int (*LayerMatActiveRow)() = 0;
int  (*MixActiveRow)() = 0;
int  (*MixCollapsedRow)(int) = 0;
int  (*MixRowIcon)(int) = 0;

PropList::PropList(const std::string& Name):
    PropertieBase(Name){
    // (eran inicializadores de clase: C++03)
    selectIndex = 0;
    originalIndex = 0;

    listBox = new Card(NULL, 300, 300);
};

// las listas viven lo que su tarjeta: el panel de propiedades se libera con el layout
// (abrir un proyecto) y cada lista dejaba su caja viva
PropList::~PropList(){
    delete listBox;
    listBox = NULL;
}

PropertyType PropList::GetType(){
    return PropertyType::List;
}

extern void RebindMaterialMeshPart(); // Properties.cpp

PropListMeshParts::PropListMeshParts(const std::string& Name):
    PropList(Name){
    mesh = NULL; // (era inicializador de clase: C++03)
    arm = NULL;  // fuente cuando modo == 5 (clips de animacion del esqueleto)
    obj = NULL;  // fuente cuando modo == 11 (stack de constraints del objeto)
    rowsMax = 3;
    scrollRow = 0; scrollOffset = 0.0f;
    mode = 0;    // por defecto: mesh parts (materialsGroup)
    opDelete  = opRename = opUpload = opLower = NULL; opReadOnly = NULL; opChange = NULL;
    opPaste = NULL; opCanPaste = NULL; opAdd = NULL; opDuplicate = NULL;
    minItems  = 0; maxItems = -1; nExtras = 0;
    rowButton = new Button("", -1, false);
    rowRow = -1; rowDestination = -1;
    heightFixed = false; minRows = 0; showEmpty = false; hidden = false; heightPx = 0; handleState = 0; sbState = 0; hoverRow = -1;
    buttonsSide = false; sideButtonsLeft = false;
    sideBtn[0] = new Button("", (int)IconType::arrow, false); sideBtn[0]->iconFlip = 2;   // subir (la flecha, dada vuelta)
    sideBtn[1] = new Button("", (int)IconType::arrow, false);                             // bajar
    sideBtn[2] = new Button("", (int)IconType::list, false);                              // opciones
    sideBtn[3] = sideBtn[4] = NULL;
    for (int k = 0; k < 3; k++) { sideBtn[k]->rowHeight = true; sideBtn[k]->centered = true; }
    sideBtn[0]->help = "Move Up"; sideBtn[1]->help = "Move Down"; sideBtn[2]->help = "Options";
}

// (los creaba el constructor y nadie los liberaba: cuatro botones por lista y por panel, o sea por proyecto abierto)
PropListMeshParts::~PropListMeshParts() {
    delete rowButton;
    for (int i = 0; i < 5; i++) delete sideBtn[i];
}

bool PropListMeshParts::SideEnabled(int k) const {
    if (k == 2 && (opPaste || opAdd)) return true;
    if (k == 3) return opAdd && !(opReadOnly && opReadOnly()) && (maxItems < 0 || ListCount() < maxItems);
    const int n = ListCount();
    if (n <= 0 || selectIndex < 0 || selectIndex >= n) return false;
    if (selectIndex < FixedRows()) return false;
    if (k == 4) return opDelete && n > minItems && !(opReadOnly && opReadOnly());
    const bool moves = Reordenable();
    if (k == 0) return moves && selectIndex > FixedRows();
    if (k == 1) return moves && selectIndex < n - 1;
    return true;
}
int PropListMeshParts::ScrollRight() const { return width - gapGS - borderGS; }
bool PropListMeshParts::ScrollGeo(int* rail, int* grab, int* pos) const {
    const int n = ListCount(), vis = n < RowsHeight() ? n : RowsHeight();
    if (n <= vis || vis <= 0) return false;
    const int track = vis * (RowHeightGS + gapGS) - gapGS;
    int th = track * vis / n; if (th < GlobalScale * 6) th = GlobalScale * 6;
    if (rail) *rail = track; if (grab) *grab = th;
    if (pos) *pos = (int)((track - th) * (std::max)(0.0f, (std::min)(ScrollLimit(), ScrollPosition())) / ScrollLimit());
    return true;
}
void PropListMeshParts::ScrollFromY(int y) {
    int track = 0, th = 0;
    if (!ScrollGeo(&track, &th, NULL)) return;
    const int n = ListCount(), vis = n < RowsHeight() ? n : RowsHeight();
    const int range = track - th;
    int t = y - th / 2; if (t < 0) t = 0; if (t > range) t = range;
    scrollOffset = 0.0f;
    scrollRow = range > 0 ? (t * (n - vis) + range / 2) / range : 0;
    if (scrollRow < 0) scrollRow = 0; if (scrollRow > n - vis) scrollRow = n - vis;
}
float PropListMeshParts::ScrollPosition() const { return scrollRow * (RowHeightGS + gapGS) + scrollOffset; }
float PropListMeshParts::ScrollLimit() const {
    return (float)(std::max)(0, ListCount() - RowsHeight()) * (RowHeightGS + gapGS);
}
void PropListMeshParts::SetScrollPosition(float pixels) {
    const int rowH = (std::max)(1, RowHeightGS + gapGS);
    const float limit = ScrollLimit(), over = rowH * 0.65f;
    pixels = (std::max)(-over, (std::min)(limit + over, pixels));
    scrollRow = (int)floorf((std::max)(0.0f, (std::min)(limit, pixels)) / rowH);
    scrollOffset = pixels - scrollRow * rowH;
}
void PropListMeshParts::DragScroll(float pixels) {
    SetScrollPosition(W3dElasticScrollBy(ScrollPosition(), pixels, 0.0f, ScrollLimit(), (RowHeightGS + gapGS) * 0.65f));
}
bool PropListMeshParts::Overscrolled() const { return ScrollPosition() < 0.0f || ScrollPosition() > ScrollLimit(); }
void PropListMeshParts::SnapScroll() {
    const int rowH = (std::max)(1, RowHeightGS + gapGS);
    SetScrollPosition((std::max)(0.0f, (std::min)(ScrollLimit(), floorf(ScrollPosition() / rowH + 0.5f) * rowH)));
    scrollOffset = 0.0f;
}
int PropListMeshParts::RowHeightPx() const {
    const int rowH = RowHeightGS + gapGS;
    if (heightFixed && heightPx > 0) { const int mn = (minRows > 0 ? minRows : 1) * rowH - gapGS; return heightPx < mn ? mn : heightPx; }
    return RowsHeight() * rowH - gapGS;
}
int PropListMeshParts::RowsHeight() const {
    if (heightFixed && heightPx > 0) {   // (a mano, en pixeles: los renglones ENTEROS que entran)
        const int rowH = RowHeightGS + gapGS;
        const int mn = (minRows > 0 ? minRows : 1) * rowH - gapGS;
        const int f = ((heightPx < mn ? mn : heightPx) + gapGS) / rowH;
        return f < 1 ? 1 : f;
    }
    int f = rowsMax;
    if (f < minRows) f = minRows;
    if (!heightFixed && minRows == 0) { const int n = ListCount(); if (n < f) f = n; }
    return f < 1 ? 1 : f;
}
void PropListMeshParts::SetStackActions(void (*up)(), void (*down)(), void (*remove)(), bool left) {
    buttonsSide = true;
    sideButtonsLeft = left;
    minRows = 3;
    opUpload = up; opLower = down; opDelete = remove;
}

void PropListMeshParts::SetCollectionActions(void (*up)(), void (*down)(), void (*remove)(), void (*add)(), void (*duplicate)()) {
    SetStackActions(up, down, remove);
    opAdd = add;
    opDuplicate = duplicate;
    if (!sideBtn[3]) {
        sideBtn[3] = new Button("", (int)IconType::plus, false);
        sideBtn[4] = new Button("", (int)IconType::trash, false);
        for (int k = 3; k < 5; k++) { sideBtn[k]->rowHeight = true; sideBtn[k]->centered = true; }
        sideBtn[3]->help = "Add"; sideBtn[4]->help = "Delete";
    }
    rowsMax = minRows = 4;
    showEmpty = true;
}

void PropListMeshParts::SetPasteAction(void (*paste)(), bool (*canPaste)()) {
    opPaste = paste;
    opCanPaste = canPaste;
    showEmpty = true;
}

void PropListMeshParts::SetModifierClipboard(void (*copy)(), void (*copyAll)(), void (*paste)(), bool (*canPaste)()) {
    AddExtra("Copy Modifier", copy, IconType::copy, false);
    AddExtra("Copy All Modifiers", copyAll, IconType::copy, false);
    SetPasteAction(paste, canPaste);
}

int PropListMeshParts::SideWidth() const { return buttonsSide ? RowHeightGS + GlobalScale * 4 + gapGS : 0; }
int PropListMeshParts::RowsXOffset() const { return sideButtonsLeft ? SideWidth() : 0; }
int PropListMeshParts::SideButtonX(int buttonWidth) const { return sideButtonsLeft ? 0 : width + SideWidth() - buttonWidth; }
void PropListMeshParts::AddExtra(const char* text, void (*action)(), int icon, bool onlyEdit) {
    if (nExtras >= (int)(sizeof extras / sizeof extras[0])) return;
    extras[nExtras].text = text; extras[nExtras].action = action; extras[nExtras].icon = icon; extras[nExtras].onlyEdit = onlyEdit;
    nExtras++;
}
bool PropListMeshParts::WithTrash() const {
    return opDelete && ListCount() > minItems && !(opReadOnly && opReadOnly());
}
bool PropListMeshParts::Reordenable() const {
    return opUpload && opLower && ListCount() > 1 && !(opReadOnly && opReadOnly());
}
int PropListMeshParts::Handle() { return GlobalScale * 8; }

// la MISMA lista sirve para parts / uv maps / color layers / anim clips / vertex groups /
// UV groups (segun 'modo'). Los dos grupos de pesos son entidades DISTINTAS (ver Mesh.h):
// modo 4 = vertexGroups (por control-point, rig 3D); modo 9 = uvGroups (por corner, rig 2D).
int (*PostRowsCount)() = NULL;
std::string (*PostRowText)(int) = NULL;
void (*PostRowSelect)(int) = NULL;
int (*CurveModRowsCount)() = NULL;
std::string (*CurveModRowText)(int) = NULL;
void (*CurveModRowSelect)(int) = NULL;
int PropListMeshParts::ListCount() const {
    if (mode == 17) return LayerTexRowsCount ? LayerTexRowsCount() : 0;   // las capas de textura del material
    if (mode == 18) return LayerMatRowsCount ? LayerMatRowsCount() : 0;   // las capas de material del mesh part
    if (mode == 16) return CurveModRowsCount ? CurveModRowsCount() : 0;   // los modificadores de la curva activa
    if (mode == 15) return PostRowsCount ? PostRowsCount() : 0;   // la pila de postprocesado
    if (mode == 13) return MixRowsCount ? MixRowsCount() : 0;   // arbol del MIX
    if (mode == 14) return RoutineRowsCount ? RoutineRowsCount(obj) : 0;   // pasos de una rutina
    if (mode == 5) return arm ? (int)arm->animations.size() : 0; // clips de animacion (armature)
    if (mode == 7) return mesh ? (int)mesh->animations.size() : 0; // animaciones del objeto (vertex anims)
    if (mode == 6) return arm ? (int)arm->bones.size() : 0;      // huesos (Pose Mode)
    if (mode == 8) return mesh ? (int)mesh->Arm2DBones().size() : 0; // huesos 2D del ARMATURE 2D ACTIVO
    if (mode == 10) return mesh ? (int)mesh->armatures2d.size() : 0; // ARMATURES 2D del mesh (una malla puede tener varios)
    if (mode == 11) return obj ? obj->ConstraintsCount() : 0;        // constraints: los tiene CUALQUIER objeto, va por 'obj'
    if (mode == 19) return arm ? arm->BoneConstraintsCount() : 0;    // constraints del hueso ACTIVO (Pose Mode)
    if (mode == 12) return (obj && obj->scriptData) ? (int)obj->scriptData->scripts.size() : 0; // scripts lua
    if (!mesh) return 0;
    if (mode == 1) return (int)mesh->uvMaps.size();
    if (mode == 2) return (int)mesh->colorLayers.size();
    if (mode == 3) return (int)mesh->modifiers.size();       // stack de modificadores
    if (mode == 4) return (int)mesh->vertexGroups.size();    // grupos de vertices (huesos del rig 3D)
    if (mode == 9) return (int)mesh->uvGroups.size();        // UV groups (pesos por corner: rig 2D)
    return (int)mesh->materialsGroup.size();
}
std::string PropListMeshParts::ListName(int i) const {
    if (mode == 17) return LayerTexRowText ? LayerTexRowText(i) : std::string();
    if (mode == 18) return LayerMatRowText ? LayerMatRowText(i) : std::string();
    if (mode == 16) return CurveModRowText ? CurveModRowText(i) : std::string();
    if (mode == 15) return PostRowText ? PostRowText(i) : std::string();
    if (mode == 13) return MixRowText ? MixRowText(i) : std::string();
    if (mode == 14) return RoutineRowText ? RoutineRowText(obj, i) : std::string();
    if (mode == 5) return (arm && i >= 0 && i < (int)arm->animations.size()) ? arm->animations[i]->name : std::string();
    if (mode == 7) return (mesh && i >= 0 && i < (int)mesh->animations.size() && mesh->animations[i]) ? mesh->animations[i]->name : std::string();
    if (mode == 6) return (arm && i >= 0 && i < (int)arm->bones.size()) ? arm->bones[i].name : std::string();
    if (mode == 8) return (mesh && i >= 0 && i < (int)mesh->Arm2DBones().size()) ? mesh->Arm2DBones()[i].name : std::string();
    if (mode == 10) return (mesh && i >= 0 && i < (int)mesh->armatures2d.size() && mesh->armatures2d[i]) ? mesh->armatures2d[i]->name : std::string();
    if (mode == 11) return obj ? obj->ConstraintName(i) : std::string(); // (el accesor ya clampea el indice)
    if (mode == 19) return arm ? arm->BoneConstraintName(i) : std::string();
    if (mode == 12) {   // scripts lua: se muestra el NOMBRE DE ARCHIVO (la ruta no entra ni sirve)
        if (!obj || !obj->scriptData) return std::string();
        if (i < 0 || i >= (int)obj->scriptData->scripts.size()) return std::string();
        const std::string& r = obj->scriptData->scripts[i].path;
        size_t s = r.find_last_of("/\\");
        return (s == std::string::npos) ? r : r.substr(s + 1);
    }
    if (!mesh || i < 0) return std::string();
    if (mode == 1) return (i < (int)mesh->uvMaps.size())      ? mesh->uvMaps[i]->name   : std::string();
    if (mode == 2) return (i < (int)mesh->colorLayers.size()) ? mesh->colorLayers[i]->name : std::string();
    if (mode == 3) return mesh->ModifierName(i);         // sin exponer la clase Modifier (metodo del Mesh)
    if (mode == 4) return (i < (int)mesh->vertexGroups.size())? mesh->vertexGroups[i]->name : std::string();
    if (mode == 9) return (i < (int)mesh->uvGroups.size())    ? mesh->uvGroups[i]->name : std::string();
    return (i < (int)mesh->materialsGroup.size())             ? mesh->materialsGroup[i].name : std::string();
}
void PropListMeshParts::SelectBoneRows(int row, bool toggle, bool range) {
    if (!arm || row < 0 || row >= (int)arm->bones.size()) return;
    const int anchor = arm->activeBone >= 0 ? arm->activeBone : row;
    const bool add = !toggle || range || !arm->bones[row].select;
    for (size_t i = 0; i < arm->bones.size(); ++i) {
        W3dBone& b = arm->bones[i];
        const bool hit = (int)i == row || (range && (int)i >= std::min(anchor,row) && (int)i <= std::max(anchor,row));
        if (hit || (!range && !toggle)) {
            b.select = b.selHead = b.selTail = hit && add;
            b.activeTip = 0;
        }
    }
    arm->activeBone = add ? row : -1;
    if (!add) for (size_t i=0; i<arm->bones.size(); ++i) if (arm->bones[i].select) { arm->activeBone=(int)i; break; }
    selectIndex = arm->activeBone;
}

void PropListMeshParts::ListSelect(int i) {
    selectIndex = i;
    if (mode == 17) { if (LayerTexRowSelect) LayerTexRowSelect(i); return; }
    if (mode == 18) { if (LayerMatRowSelect) LayerMatRowSelect(i); return; }
    if (mode == 16) { if (CurveModRowSelect) CurveModRowSelect(i); return; }
    if (mode == 15) { if (PostRowSelect) PostRowSelect(i); return; }
    if (mode == 13) { if (MixRowSelect) MixRowSelect(i); return; }
    if (mode == 14) { if (RoutineRowSelect) RoutineRowSelect(obj, i); return; }
    if (mode == 5) { if (arm){ arm->activeAnim = i;                              // clip: activo + sincroniza la seleccion
                               if (OnSelectAnimClip) OnSelectAnimClip(arm, i); } return; } // app-wide (timeline + Start/End)
    if (mode == 7) { if (mesh && OnSelectAnimVertex) OnSelectAnimVertex(mesh, i); return; } // anim del objeto -> timeline
    if (mode == 6) { SelectBoneRows(i, false, false); return; }
    if (mode == 8) { if (mesh){ // hueso 2D: activo + hueso ENTERO seleccionado (ambas puntas, como el click de cuerpo)
                               for (size_t b=0;b<mesh->Arm2DBones().size();b++){ W3dBone2D& hb = mesh->Arm2DBones()[b];
                                   hb.select = false; hb.selHead = false; hb.selTail = false; }
                               if (i>=0 && i<(int)mesh->Arm2DBones().size()){ W3dBone2D& hb = mesh->Arm2DBones()[i];
                                   hb.select = true; hb.selHead = true; hb.selTail = true; mesh->Arm2DActiveBone() = i; } } return; }
    // armature 2D activo: SIEMPRE por Arm2DSetActive (escribir el indice a mano dejaba el timeline
    // con el Start/End/FPS del clip del rig ANTERIOR -> el Play usaba el rango equivocado y editar
    // el campo End lo escribia en el clip del rig nuevo)
    if (mode == 10) { Arm2DSetActive(mesh, i); return; }
    // constraints: SIEMPRE por SetActiveConstraint (clampea; -1 = ninguno). Elegir uno no
    // recalcula nada -- el stack se evalua al vuelo al dibujar, no hornea geometria.
    if (mode == 11) { if (obj) obj->SetActiveConstraint(i); return; }
    if (mode == 19) { if (arm) arm->SetActiveBoneConstraint(i); return; }
    // scripts lua: elegir uno solo cambia CUAL se muestra abajo (no re-ejecuta nada;
    // el orden de la lista sigue siendo el orden de ejecucion)
    if (mode == 12) { if (obj && obj->scriptData) obj->scriptData->active = i; return; }
    if (!mesh) return;
    if (mode == 1)      { mesh->uvActiveMap = i; mesh->ApplyLayersToRender(); } // re-hornea la UV activa
    else if (mode == 2) { mesh->activeColor = i; mesh->ApplyLayersToRender(); } // re-hornea el color activo
    else if (mode == 3) { mesh->activeModifier = i; }                           // modificadores: solo cambia el activo
    else if (mode == 4) { mesh->activeGroup = i; }                              // grupos de vertices: solo el activo
    else if (mode == 9) { mesh->uvActiveGroup = i; }                            // UV groups: solo el activo
    else RebindMaterialMeshPart();                                              // mesh parts: re-bind material
}

// la ventana sigue a la seleccion (y nunca pasa del final)
void PropListMeshParts::FitWindow(){
    scrollOffset = 0.0f;
    if (ListCount() == 0) { scrollRow = 0; return; }
    int n = ListCount();
    const int height = RowsHeight();
    int visible = n < height ? n : height;
    if (scrollRow > n - visible) scrollRow = n - visible;
    if (scrollRow < 0) scrollRow = 0;
    if (selectIndex >= 0 && selectIndex < scrollRow) scrollRow = selectIndex;
    if (selectIndex >= scrollRow + visible) scrollRow = selectIndex - visible + 1;
};

void PropListMeshParts::RenderPropertiBox(Card* propertiBox){
    if (hidden || (ListCount() == 0 && !showEmpty)) return; // lista vacia: no ocupa fila ni se dibuja (ver Resize)
    w3dEngine::Translatef((GLfloat)(-PropColLabel + RowsXOffset()), 0, 0);
    listBox->Render(false);
    // EL ASA: abajo de la caja, DOS RAYAS finas (la agarradera), un poco mas cortas que la caja, del gris de las lineas de
    // los menus; con el puntero encima, blancas; agarradas, verdes. Arrastrarla (mouse o dedo) agranda o achica la lista
    {
        const GLfloat u = CardUV[5 * 2], v = CardUV[5 * 2 + 1];   // (un texel liso de la tarjeta: sin esquinas)
        const int gs = GlobalScale > 0 ? GlobalScale : 1;
        const int x0 = gs * 3, x1 = listBox->width - gs * 3;
        const int y0 = listBox->height + (Handle() - gs * 3) / 2;
        if (handleState == 2) SetColorID(ColorID::accent, 1.0f);
        else if (handleState == 1) SetColorID(ColorID::white, 1.0f);
        else SetColorID(ColorID::grayLine, 1.0f);
        for (int k = 0; k < 2; k++) {
            const int yy = y0 + k * gs * 2;
            GLshort q[8] = { (GLshort)x0, (GLshort)yy, (GLshort)x1, (GLshort)yy,
                             (GLshort)x0, (GLshort)(yy + gs), (GLshort)x1, (GLshort)(yy + gs) };
            GLfloat uv[8] = { u, v, u, v, u, v, u, v };
            W3dDrawStrip4(q, uv);
        }
        SetColorID(ColorID::background, 1.0f);
    }
    w3dEngine::Translatef((GLfloat)(PropColLabel - RowsXOffset()), listBox->height + gapGS + Handle(), 0);
}

void PropListMeshParts::RenderPropertiBoxBorder(Card* propertiBox){
    if (hidden || (ListCount() == 0 && !showEmpty)) return;
    w3dEngine::Translatef((GLfloat)(-PropColLabel + RowsXOffset()), -listBox->height - gapGS - Handle(), 0);
    listBox->RenderBorder(false);
    w3dEngine::Translatef((GLfloat)(PropColLabel - RowsXOffset()), listBox->height + gapGS + Handle(), 0);
};

void PropListMeshParts::RenderPropertiValue(Card* propertiBox){
    if (hidden || (ListCount() == 0 && !showEmpty)) return;
    w3dEngine::Translatef(0, listBox->height + gapGS + Handle(), 0);
}

void PropListMeshParts::RenderPropertiLabel(Card* propertiBox){
    if (hidden || (ListCount() == 0 && !showEmpty)) return; // lista vacia: sin label/scroll
    w3dEngine::PushMatrix();   // (al final se avanza EXACTO lo que mide la caja: ver abajo)
    {
        int n = ListCount();
        const int height = RowsHeight();
        int visible = n < height ? n : height;
        static std::vector<int> partFaces;
        static std::vector<char> occupiedParts;
        static unsigned countedMesh = 0, countedGeometry = 0;
        static size_t countedLocalFaces = 0;
        if (mode == 0 && mesh && (countedMesh != mesh->serial || countedGeometry != mesh->skinGeomVersion ||
                                 countedLocalFaces != mesh->faces3d.size() || partFaces.size() != (size_t)n)) {
            W3dMeshPartFaceCounts(mesh, partFaces, &occupiedParts);
            countedMesh = mesh->serial;
            countedGeometry = mesh->skinGeomVersion;
            countedLocalFaces = mesh->faces3d.size();
        }
        // Los botones quedan alineados con el borde superior de la caja.
        if (buttonsSide) {
            // APAGADO (no hay a donde mover): el fondo y el borde, oscuros como el fondo del panel; el icono en un gris que
            // se llega a ver. Apagado no se resalta con el puntero
            static const float kOffIcon[4] = { 0.36f, 0.36f, 0.36f, 1.0f };
            const float* background = ColorList[static_cast<int>(ColorID::background)];
            for (int k = 0; k < SideCount(); k++) {
                const bool on = SideEnabled(k);
                sideBtn[k]->tint = on ? NULL : background;
                sideBtn[k]->borderColor = on ? NULL : background;
                sideBtn[k]->textColor   = on ? NULL : kOffIcon;
                if (!on) sideBtn[k]->hover = false;
            }
            const int sep = gapGS;          // (un gap fijo: agrandar la lista no los separa)
            int yb = -GlobalScale;          // (arriba de todo, a la altura del borde de la caja)
            for (int k = 0; k < SideCount(); k++) {
                w3dEngine::PushMatrix();
                w3dEngine::Translatef((GLfloat)(-PropColLabel + gapGS + SideButtonX(sideBtn[k]->width)), (GLfloat)yb, 0);
                sideBtn[k]->Render();
                w3dEngine::PopMatrix();
                yb += sideBtn[k]->height + sep;
            }
            SetColorID(ColorID::grayUI, 1.0f);
        }
        // (las filas NO llevan tacho ni flecha: estaban justo donde se agarra la barrita de scroll y se terminaban borrando
        //  partes. Borrar y cambiar estan en el menu de la fila -click derecho, el boton de opciones- y en los botones)
        const bool trash = false, arrow = false;
        const int wTrash = 0;
        w3dEngine::Translatef((GLfloat)(-PropColLabel + gapGS + gapGS + RowsXOffset()), borderGS, 0);

        const bool hasScroll = n > visible;
        const int textRight = hasScroll ? (std::min)(width - bordersGS, ScrollRight() - W3dScrollbarWidth(false) - GlobalScale) : width - bordersGS;
        w3dEngine::PushMatrix();
        SetColorID(ColorID::grayUI, 1.0f);

        // Durante el deslizamiento una fila puede quedar parcialmente visible.
        // El scissor se acota al interior de esta lista y se restaura para las otras propiedades.
        int first = scrollRow, end = scrollRow + visible;
        int oldClip[4];
        const bool smooth = scrollOffset != 0.0f;
        if (smooth) {
            const int rowH = (std::max)(1, RowHeightGS + gapGS);
            const float pos = ScrollPosition();
            first = (std::max)(0, (int)floorf(pos / rowH));
            end = (std::min)(n, (int)ceilf((pos + RowHeightPx()) / rowH));
            int vp[4]; float mv[16];
            w3dEngine::GetViewport(vp);
            w3dEngine::GetScissor(oldClip);
            w3dEngine::GetMatrix(w3dEngine::ModelView, mv);
            // Properties dibuja con la proyeccion ortografica en ModelView.
            const int top = (int)floorf(vp[1] + (mv[13] + 1.0f) * vp[3] * 0.5f + 0.5f);
            const int clipBottom = (std::max)(oldClip[1], top - RowHeightPx());
            const int clipTop = (std::min)(oldClip[1] + oldClip[3], top);
            w3dEngine::Scissor(oldClip[0], clipBottom, oldClip[2], (std::max)(0, clipTop - clipBottom));
            w3dEngine::Translatef(0, first * rowH - pos, 0);
        }
        for (int i = first; i < end && i < n; ++i){
            if (selectIndex == i || (mode == 6 && arm && arm->bones[i].select)){
                SetColorID(ColorID::accent, 1.0f);
            } else if (hoverRow == i) {
                SetColorID(ColorID::white, 1.0f);   // (el puntero encima: en blanco)
            }
            if (mode == 13) {
                // ARBOL (como el outliner): flecha de plegar + icono en los objetos; en las capas, la LINEA
                // del costado (baja desde la flecha del padre) + icono; el OJO de la capa a la derecha
                int level = MixRowLevel ? MixRowLevel(i) : 0;
                int fold  = MixCollapsedRow ? MixCollapsedRow(i) : -1;
                int ico   = MixRowIcon ? MixRowIcon(i) : (int)IconType::armature;
                w3dEngine::PushMatrix();
                if (level > 0) {
                    // la linea: tapa tambien el hueco entre filas (gapGS) para que se vea continua
                    SetColorID(ColorID::grayUI, 1.0f);
                    w3dEngine::PushMatrix();
                    w3dEngine::Translatef(0, (GLfloat)-gapGS, 0);
                    W3dDrawStrip4(IconLineMesh, IconsUV[static_cast<size_t>(IconType::line)]->uvs);
                    w3dEngine::PopMatrix();
                    W3dDrawStrip4(IconLineMesh, IconsUV[static_cast<size_t>(IconType::line)]->uvs);
                    w3dEngine::Translatef((GLfloat)(IconSizeGS + gapGS), 0, 0);
                } else if (fold >= 0) {
                    SetColorID(selectIndex == i ? ColorID::accent : ColorID::grayUI, 1.0f);
                    W3dDrawStrip4(IconMesh, IconsUV[static_cast<size_t>(fold ? IconType::arrowRight : IconType::arrow)]->uvs);
                    w3dEngine::Translatef((GLfloat)(IconSizeGS + gapGS), 0, 0);
                }
                SetColorID(selectIndex == i ? ColorID::accent : ColorID::grayUI, 1.0f);
                W3dDrawStrip4(IconMesh, IconsUV[static_cast<size_t>(ico)]->uvs);
                w3dEngine::Translatef((GLfloat)(IconSizeGS + gapGS), 0, 0);
                int used = (int)(IconSizeGS + gapGS) * 2;
                RenderBitmapText(ListName(i), textAlign::left, width - bordersGS - used - (int)IconSizeGS - gapGS * 4);
                w3dEngine::PopMatrix();
                int eye = MixRowEye ? MixRowEye(i) : -1;
                if (eye >= 0) {
                    w3dEngine::PushMatrix();
                    w3dEngine::Translatef((GLfloat)(width - (int)IconSizeGS - gapGS * 4), 0, 0);
                    SetColorID(ColorID::grayUI, eye ? 1.0f : 0.45f);
                    W3dDrawStrip4(IconMesh, IconsUV[static_cast<size_t>(eye ? IconType::visible : IconType::hidden)]->uvs);
                    w3dEngine::PopMatrix();
                    SetColorID(selectIndex == i ? ColorID::accent : ColorID::grayUI, 1.0f);
                }
            } else if (mode == 14 && RoutineRowIcon && RoutineRowIcon(obj, i) >= 0) {
                // los PASOS de una rutina: el icono de su grupo (Transform = camara, Fog = niebla...), el texto y A LA
                // DERECHA lo que hace de un vistazo: el checkbox de un on/off o un cuadro con su color
                const int side = CheckboxSide();
                float rgba[4] = { 1, 1, 1, 1 };
                const int value = RoutineRowValue ? RoutineRowValue(obj, i, rgba) : 0;
                w3dEngine::PushMatrix();
                W3dDrawStrip4(IconMesh, IconsUV[static_cast<size_t>(RoutineRowIcon(obj, i))]->uvs);
                w3dEngine::Translatef((GLfloat)(IconSizeGS + gapGS), 0, 0);
                RenderBitmapText(ListName(i), textAlign::left,
                                 width - bordersGS - (int)IconSizeGS - gapGS - (value ? side + gapGS * 5 : 0));
                w3dEngine::PopMatrix();
                if (value) {
                    w3dEngine::PushMatrix();
                    w3dEngine::Translatef((GLfloat)(width - side - gapGS * 4), 0, 0);
                    if (value == 3) DrawSampleColor(side, rgba);
                    else if (value == 2) DrawCheckbox(side, true);
                    else {   // apagado: la caja en un gris tenue (la del panel es del color del fondo: aca no se veia)
                        const float* g = ColorList[static_cast<int>(ColorID::grayUI)];
                        const float* f = ColorList[static_cast<int>(ColorID::background)];
                        float c[4] = { f[0] + (g[0] - f[0]) * 0.3f, f[1] + (g[1] - f[1]) * 0.3f, f[2] + (g[2] - f[2]) * 0.3f, 1.0f };
                        DrawSampleColor(side, c);
                    }
                    w3dEngine::PopMatrix();
                    SetColorID(selectIndex == i ? ColorID::accent : ColorID::grayUI, 1.0f);
                }
                // arrastrando un paso: la linea donde cae (arriba de esta fila)
                if (g_routineRowDestination == i || (g_routineRowDestination == n && i == n - 1)) {
                    static Card* line = NULL;
                    if (!line) line = new Card(NULL, width, GlobalScale * 2);
                    line->Resize(width - bordersGS, GlobalScale * 2);
                    w3dEngine::PushMatrix();
                    w3dEngine::Translatef(0, (GLfloat)(g_routineRowDestination == i ? -gapGS : RowHeightGS), 0);
                    SetColorID(ColorID::accent, 1.0f);
                    line->RenderObject(false);
                    w3dEngine::PopMatrix();
                    SetColorID(selectIndex == i ? ColorID::accent : ColorID::grayUI, 1.0f);
                }
            } else if (mode == 12 && obj && obj->scriptData && i < (int)obj->scriptData->scripts.size()) {
                // los SCRIPTS: el nombre del archivo y A LA DERECHA el OJO (prendido / apagado: el motor no llama a
                // ninguna de sus funciones). Apagado, el nombre y el ojo van tenues. El click en el ojo lo maneja
                // Properties::ClickIn y su cartelito de ayuda PropsHelpIn (Properties.cpp)
                const bool isOn = !obj->scriptData->scripts[i].off;
                const ColorID colText = selectIndex == i ? ColorID::accent : ColorID::grayUI;
                SetColorID(colText, isOn ? 1.0f : 0.45f);
                RenderBitmapText(ListName(i), textAlign::left, width - bordersGS - (int)IconSizeGS - gapGS * 4);
                w3dEngine::PushMatrix();
                w3dEngine::Translatef((GLfloat)(width - (int)IconSizeGS - gapGS * 4), 0, 0);
                SetColorID(ColorID::grayUI, isOn ? 1.0f : 0.45f);
                W3dDrawStrip4(IconMesh, IconsUV[static_cast<size_t>(isOn ? IconType::visible : IconType::hidden)]->uvs);
                w3dEngine::PopMatrix();
                SetColorID(colText, 1.0f);
            } else if (rowRow == i && rowButton && rowButton->editField) {
                // RENOMBRANDO esta fila: el campo de texto en su lugar (el mismo input de los botones "Rename")
                w3dEngine::PushMatrix();
                w3dEngine::Translatef(0, (GLfloat)(-(GlobalScale)), 0);
                rowButton->rowHeight = true;
                rowButton->Resize(width - bordersGS - gapGS * 3);
                rowButton->Render();
                w3dEngine::PopMatrix();
                SetColorID(selectIndex == i ? ColorID::accent : ColorID::grayUI, 1.0f);
            } else if (mode == 2 && mesh && i < (int)mesh->colorLayers.size() && mesh->colorLayers[i]) {
                // El icono indica el dominio de cada capa de color.
                const IconType icon = mesh->colorLayers[i]->perVertex ? IconType::selVertex : IconType::selFace;
                const int iconWidth = IconSizeGS + gapGS;
                w3dEngine::PushMatrix();
                W3dDrawStrip4(IconMesh, IconsUV[static_cast<size_t>(icon)]->uvs);
                w3dEngine::Translatef((GLfloat)iconWidth, 0, 0);
                RenderBitmapText(ListName(i), textAlign::left, (std::max)(0, textRight - iconWidth));
                w3dEngine::PopMatrix();
            } else if (mode==3 && mesh && mesh->modifiers[i]) {
                const int icon=MeshModifierIcon(mesh->modifiers[i]->type);
                w3dEngine::PushMatrix();
                W3dDrawStrip4(IconMesh,IconsUV[icon]->uvs);
                w3dEngine::Translatef((GLfloat)(IconSizeGS+gapGS),0,0);
                RenderBitmapText(ListName(i),textAlign::left,std::max(0,textRight-wTrash-(int)IconSizeGS-gapGS));
                w3dEngine::PopMatrix();
            } else if (mesh && ((mode == 0 && i < (int)partFaces.size()) || (mode == 20 && i > 0))) {
                char value[24] = "-";
                if (mode == 20) {
                    // La fila 0 es la forma original. Los pesos empiezan en la fila 1.
                    const size_t key = (size_t)(i - 1);
                    const float weight = key < mesh->shapeWeights.size() ? mesh->shapeWeights[key] : 0.0f;
                    snprintf(value, sizeof value, "%.4g%%", 100.0 * weight);
                } else {
                    if (partFaces[i] >= 0) snprintf(value, sizeof value, "%d", partFaces[i]);
                    if (!occupiedParts[i]) w3dEngine::Color4f(1.0f, 0.28f, 0.30f, 1.0f);
                }
                const int right = textRight - gapGS;
                const int valueWidth = (int)std::char_traits<char>::length(value) * CharacterWidthGS;
                RenderBitmapText(ListName(i), textAlign::left, std::max(0, right - valueWidth - gapGS));
                w3dEngine::PushMatrix();
                w3dEngine::Translatef((GLfloat)right, 0, 0);
                RenderBitmapText(value, textAlign::right, std::min(right, valueWidth));
                w3dEngine::PopMatrix();
                SetColorID(ColorID::grayUI, 1.0f);
            } else RenderBitmapText(ListName(i), textAlign::left, textRight - wTrash);
            // EL TACHO de la fila (borrarla), a la derecha; y la linea de donde cae una fila que se arrastra
            if ((trash || arrow) && !(rowRow == i && rowButton && rowButton->editField)) {
                const int xT = width - (int)IconSizeGS - gapGS * 4 - (n > visible ? GlobalScale * 4 : 0);
                SetColorID(ColorID::grayUI, 0.7f);
                if (trash) {
                    w3dEngine::PushMatrix();
                    w3dEngine::Translatef((GLfloat)xT, 0, 0);
                    W3dDrawStrip4(IconMesh, IconsUV[static_cast<size_t>(IconType::trash)]->uvs);
                    w3dEngine::PopMatrix();
                }
                if (arrow) {   // (la flecha hacia abajo: cambiar lo de la fila; a la izquierda del tacho)
                    w3dEngine::PushMatrix();
                    w3dEngine::Translatef((GLfloat)(trash ? xT - (int)IconSizeGS - gapGS * 2 : xT), 0, 0);
                    W3dDrawStrip4(IconMesh, IconsUV[static_cast<size_t>(IconType::arrow)]->uvs);
                    w3dEngine::PopMatrix();
                }
                SetColorID(selectIndex == i ? ColorID::accent : ColorID::grayUI, 1.0f);
            }
            if (mode != 14 && rowDestination >= 0 && (rowDestination == i || (rowDestination == n && i == n - 1))) {
                static Card* lineD = NULL;
                if (!lineD) lineD = new Card(NULL, width, GlobalScale * 2);
                lineD->Resize(width - bordersGS, GlobalScale * 2);
                w3dEngine::PushMatrix();
                w3dEngine::Translatef(0, (GLfloat)(rowDestination == i ? -gapGS : RowHeightGS), 0);
                SetColorID(ColorID::accent, 1.0f);
                lineD->RenderObject(false);
                w3dEngine::PopMatrix();
                SetColorID(selectIndex == i ? ColorID::accent : ColorID::grayUI, 1.0f);
            }

            if (selectIndex == i || hoverRow == i || (mode == 6 && arm && arm->bones[i].select)){
                SetColorID(ColorID::grayUI, 1.0f);
            }
            w3dEngine::Translatef(0, RowHeightGS + gapGS, 0);
        }
        if (smooth) w3dEngine::Scissor(oldClip[0], oldClip[1], oldClip[2], oldClip[3]);
        w3dEngine::PopMatrix();
        int track = 0, thumb = 0, at = 0;
        if (ScrollGeo(&track, &thumb, &at))
            W3dDrawScrollbarThumb(ScrollRight(), at, thumb, false, sbState == 1, sbState == 2);
        SetColorID(ColorID::grayUI, 1.0f);
    }
    // (antes se avanzaba lo que ocupaban las filas CON contenido: con renglones en blanco -la lista agrandada, las capas
    //  vacias- los textos de todo lo que venia abajo quedaban corridos para arriba, encima de la caja)
    w3dEngine::PopMatrix();
    w3dEngine::Translatef(0, (GLfloat)(listBox->height + gapGS + Handle()), 0);
}

void PropListMeshParts::button_left(){};
void PropListMeshParts::button_right(){};

bool PropList::Cancel(){
    selectIndex = originalIndex;
    editing = false;
    return editing;
};

bool PropList::EditPropertie(){
    editing = !editing;
    if (editing){
        originalIndex = selectIndex;
    }
    return editing;
};

void PropListMeshParts::button_up(){
    int n = ListCount(); if (n == 0) return;
    int i = selectIndex - 1; if (i < 0) i = n - 1;
    ListSelect(i); FitWindow(); // setea el activo (segun modo) + sigue a la seleccion
};

void PropListMeshParts::button_down(){
    int n = ListCount(); if (n == 0) return;
    int i = selectIndex + 1; if (i >= n) i = 0;
    ListSelect(i); FitWindow();
};

int PropListMeshParts::Resize(int w){
    width = w - bordersGS - SideWidth();
    if (buttonsSide) {
        const int buttonWidth = SideWidth() - gapGS;
        const int buttonHeight = RowHeightGS + GlobalScale * 2;
        for (int k = 0; k < SideCount(); ++k)
            if (sideBtn[k]->width != buttonWidth || sideBtn[k]->height != buttonHeight) sideBtn[k]->Resize(buttonWidth);
    }
    // LISTA VACIA (ej: modificadores sin ninguno): NO ocupa fila (0) y no se dibuja -> queda solo el boton "Add",
    // sin el recuadro aplastado y vacio que parecia un error. Igual que un PropText 'oculto'.
    if (hidden || (ListCount() == 0 && !showEmpty)){ listBox->Resize(w - bordersGS, 0); return 0; }
    int newHeight = bordersGS;
    // los modos uvmaps/colors/anim siguen el ACTIVO de su fuente (selectIndex refleja uvActiveMap/activeColor/etc)
    const int previousSelection = selectIndex;
    if (mesh && mode == 1) selectIndex = mesh->uvActiveMap;
    else if (mesh && mode == 2) selectIndex = mesh->activeColor;
    else if (mesh && mode == 4) selectIndex = mesh->activeGroup;
    else if (mesh && mode == 9) selectIndex = mesh->uvActiveGroup;
    else if (arm && mode == 5) selectIndex = arm->activeAnim;
    else if (mesh && mode == 7 && ActiveAnimVertexOf) selectIndex = ActiveAnimVertexOf(mesh);
    else if (arm && mode == 6) selectIndex = arm->activeBone;
    else if (mesh && mode == 8) selectIndex = mesh->Arm2DActiveBone();
    else if (mesh && mode == 10) selectIndex = mesh->armature2dActive;
    // constraints: la lista sigue al ACTIVO del objeto. Va aca (y no solo en el helper del
    // panel, como los modificadores) porque el stack es POR OBJETO: cambiar de objeto
    // seleccionado tiene que mover el resaltado sin que haga falta tocar ningun boton.
    else if (obj && mode == 11) selectIndex = obj->activeConstraint;
    else if (arm && mode == 19) selectIndex = arm->ActiveBoneConstraint();
    else if (mode == 13) selectIndex = MixActiveRow ? MixActiveRow() : -1;
    else if (mode == 17) selectIndex = LayerTexActiveRow ? LayerTexActiveRow() : -1;
    else if (mode == 18) selectIndex = LayerMatActiveRow ? LayerMatActiveRow() : -1;
    if ((mode == 4 || mode == 6) && selectIndex >= 0 && selectIndex != previousSelection) FitWindow();
    {
        // VENTANA de RowsHeight() renglones (el resto scrollea; si sobran, quedan en blanco)
        int n = ListCount();
        const int height = RowsHeight();
        int visible = n < height ? n : height;
        (void)height;
        newHeight += RowHeightPx();
        if (buttonsSide && opAdd) {
            const int sideHeight = SideCount() * (sideBtn[0]->height + gapGS) - gapGS;
            if (newHeight < sideHeight) newHeight = sideHeight;
        }
        if (scrollRow > n - visible) { scrollRow = n - visible; scrollOffset = 0.0f; }
        if (scrollRow < 0) { scrollRow = 0; scrollOffset = 0.0f; }
        if (n <= visible) scrollOffset = 0.0f;
    }

    listBox->Resize(width, newHeight);

    return newHeight + gapGS + Handle();   // (+ la franja del asa: la linea para agrandar / achicar)
}
