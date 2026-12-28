// The file name is made up (the original's isn't known).
// The passes' base class: sets a material's render states, and changes a material for one atomic
// (tint, alpha, fade) and puts it back. The names are made up.
#include "game/rendering/RenderPass.h"
#include "game/rendering/WorldRenderer.h"
#include "game/rendering/RenderWareUtil.h"
#include "engine/rendering/RwMaterial.h"
#include "engine/rendering/RwGeometry.h"
#include "engine/objects/RpClump.h"

extern "C" {
void RwCameraBeginUpdate(RwCamera* camera);
void RwCameraEndUpdate(RwCamera* camera);
int RpMatFXMaterialGetEffects(RpMaterial* material);
float RpMatFXMaterialGetEnvMapCoefficient(RpMaterial* material);
RpMaterial* RpMatFXMaterialSetEnvMapCoefficient(RpMaterial* material, float coefficient);
}

// The material the render states were last set for (WorldRenderer.cpp)
extern RpMaterial* g_stateMaterial;

// 0x801771DC
void RenderPass::Reset() {
}

// 0x801771E0
RenderPass::RenderPass(WorldRenderer* a_renderer, int a_type, int a_flags) {
    m_renderer = a_renderer;
    m_type = a_type;
    m_flags = a_flags;
    m_name = "";
}

// 0x80177250
RenderPass::~RenderPass() {
}

// 0x801772B4
// A nudged pass restarts the camera's update with the depth nudged, without writing z
void RenderPass::BeginDraw() {
    if (m_flags & PASS_FLAG_NUDGED) {
        RwCamera* camera = m_renderer->m_camera;
        RwCameraEndUpdate(camera);
        BeginNudgedUpdate(camera);
        SetRenderState(8, 0);
    }
}

// 0x80177314
void RenderPass::EndDraw() {
    if (m_flags & PASS_FLAG_NUDGED) {
        SetRenderState(8, 1);
        RwCamera* camera = m_renderer->m_camera;
        EndNudgedUpdate(camera);
        RwCameraBeginUpdate(camera);
    }
}

static inline void SetFogEnabled(int& a_fog, int a_value) {
    a_fog = a_value;
    SetRenderState(0xE, a_value);
}

// 0x80177378
bool RenderPass::SetMaterialStates(RpMaterial* a_material, RpAtomic* a_atomic) {
    if (g_stateMaterial == a_material && a_material != 0) {
        return false;
    }
    int zTest = 1;
    int zWrite = 1;
    int fog = 0;
    int dest = 2;
    int source;
    if (a_atomic != 0) {
        AtomicData* data = GetAtomicPluginData(a_atomic);
        if (data->m_flags & ATOMIC_EMITTER) {
            zWrite = 0;
            SetRenderState(0x1D, 8);
        }
        SetFogEnabled(fog, (data->m_flags & ATOMIC_FOGGED) != 0);
    }
    if (a_material != 0) {
        // Fields of MaterialData, read from the whole word
        const unsigned int* flags = GetMaterialWord(a_material);
        int alphaFunc = (*flags >> MATERIAL_ALPHA_FUNC_SHIFT) & 0xF;
        zTest = (*flags >> MATERIAL_Z_TEST_SHIFT) & 1;
        SetRenderState(0x1D, alphaFunc);
        if (alphaFunc != 8) {
            SetRenderState(0x1E, (*flags >> MATERIAL_ALPHA_REF_SHIFT) & 0xFF);
        }
        dest = (*flags >> MATERIAL_DEST_BLEND_SHIFT) & 0xF;
        source = (*flags >> MATERIAL_SRC_BLEND_SHIFT) & 0xF;
        int cull = *flags & 7;
        if (dest == 1) {
            zWrite = 1;
            SetRenderState(0xC, 0);
        } else {
            zWrite = 0;
            SetRenderState(0xC, 1);
            if ((*flags >> MATERIAL_OVERRIDES_CULL_SHIFT) & 1) {
                cull = 2;
            }
        }
        SetRenderState(0xA, source);
        SetRenderState(0xB, dest);
        SetRenderState(0x14, cull);
    }
    SetRenderState(6, zTest);
    SetRenderState(8, zWrite);
    if (fog != 0) {
        unsigned int color = dest == 2 ? 0 : m_renderer->m_fogColor; // black for additive blending
        if (color != m_renderer->m_currentFogColor) {
            m_renderer->m_currentFogColor = color;
            SetRenderState(0xF, color);
        }
    }
    g_stateMaterial = a_material;
    return true;
}

// 0x801775A8
void RenderPass::ChangeMaterial(MaterialChange* a_change) {
    AtomicData* data = GetAtomicData(a_change->m_atomic);
    RpMaterial* material = a_change->m_atomic->geometry->matList.materials[0];
    unsigned int* word = GetMaterialWord(material);
    if (a_change->m_isApplying != 0) {
        a_change->m_color[0] = material->color.red;
        a_change->m_color[1] = material->color.green;
        a_change->m_color[2] = material->color.blue;
        a_change->m_color[3] = material->color.alpha;
        if (data->m_flags & ATOMIC_TINTED) {
            material->color.red = data->m_tint[0];
            material->color.green = data->m_tint[1];
            material->color.blue = data->m_tint[2];
            material->color.alpha = data->m_tint[3];
        }
        if (data->m_flags & ATOMIC_ALPHA_SCALED) {
            unsigned int alpha = material->color.alpha * data->m_alphaScale;
            material->color.alpha = alpha / 255;
        }
        if (data->m_flags & ATOMIC_FADED) {
            a_change->m_materialData = *word;
            *word = data->m_fadeMaterialData;
        }
        if (RpMatFXMaterialGetEffects(material) == 2) {
            a_change->m_envCoefficient = RpMatFXMaterialGetEnvMapCoefficient(material);
            RpMatFXMaterialSetEnvMapCoefficient(
                material,
                (a_change->m_envCoefficient * (float)material->color.alpha) / (255.0f * (float)a_change->m_color[3]));
        }
    } else {
        material->color.red = a_change->m_color[0];
        material->color.green = a_change->m_color[1];
        material->color.blue = a_change->m_color[2];
        material->color.alpha = a_change->m_color[3];
        if (data->m_flags & ATOMIC_FADED) {
            *word = a_change->m_materialData;
        }
        if (RpMatFXMaterialGetEffects(material) == 2) {
            RpMatFXMaterialSetEnvMapCoefficient(material, a_change->m_envCoefficient);
        }
    }
}
