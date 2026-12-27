#ifndef W3D_MESH_MODIFIER_ICON_H
#define W3D_MESH_MODIFIER_ICON_H
#include "icons.h"
#include "edit/Modifier.h"
inline int MeshModifierIcon(int type) {
    switch (type) {
        case ModifierType::SubdivisionSurface: return IconType::circle;
        case ModifierType::Mirror: return IconType::mirror;
        case ModifierType::Array: return IconType::array;
        case ModifierType::Wireframe: return IconType::mesh;
        case ModifierType::Curve: return IconType::curve;
        case ModifierType::Screw: return IconType::screw;
        case ModifierType::Displace: return IconType::falloff_custom;
        case ModifierType::CullingTri: return IconType::camera;
        case ModifierType::Decimate: return IconType::autoMerge;
        case ModifierType::Armature: return IconType::armature;
        default: return IconType::modifier;
    }
}
#endif
