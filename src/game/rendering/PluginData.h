#ifndef GAME_PLUGINDATA_H
#define GAME_PLUGINDATA_H

// The file name is made up (the original's isn't known).
// The data the game adds to RenderWare's atomics, clumps and materials (registered in
// GamePlugins.cpp). The names are made up.

struct RpAtomic;
struct RpMaterial;
struct RwSphere;
class CollisionMeshData;
struct MaterialEntry;
class MaterialManager;

// Bits of AtomicData::m_flags
enum {
    ATOMIC_CROSSES_FRUSTUM = 0x1, // needs clipping
    ATOMIC_BILLBOARD = 0x2,
    ATOMIC_BILLBOARD_UPRIGHT = 0x4,     // turns about its up axis only
    ATOMIC_BILLBOARD_KEEPS_SCALE = 0x8,
    ATOMIC_LIT = 0x20,
    ATOMIC_TINTED = 0x40, // by m_tint
    ATOMIC_FADED = 0x80,  // draws with m_fadeMaterialData
    ATOMIC_FOGGED = 0x100,
    ATOMIC_ALPHA_SCALED = 0x200, // by m_alphaScale
    ATOMIC_OWN_MATERIAL = 0x400, // animates a copy of the material
    ATOMIC_POINT_LIT = 0x1000,   // point lights light it directly; no ambient light
    ATOMIC_EMITTER = 0x4000,     // a particle emitter

    ATOMIC_CHANGES_MATERIAL = ATOMIC_TINTED | ATOMIC_FADED | ATOMIC_ALPHA_SCALED
};

// The renderer's passes in the order it creates them (AtomicData::m_pass), named after their names
enum {
    PASS_SKYBOX,
    PASS_DIFFUSE0,
    PASS_DIFFUSE1,
    PASS_DIFFUSE2,
    PASS_DIFFUSE_SKIN,
    PASS_DECAL,
    PASS_FX,
    PASS_DIFFUSE_X, // blended atomics, back to front
    PASS_FX2,
    PASS_FX_DECAL,
    PASS_2D,
    PASS_FLASH
};

// What the game keeps for each atomic
struct AtomicData {
    /* 0x00 */ MaterialEntry* m_material;
    /* 0x04 */ MaterialManager* m_manager;
    /* 0x08 */ float m_spinSpeed;  // of a billboard, degrees a second
    /* 0x0C */ float m_cullRadius; // used instead of the bounding sphere's if not 0
    /* 0x10 */ unsigned short m_flags;
    /* 0x12 */ unsigned short unk12;      // from the model file; only copied and compared
    /* 0x14 */ unsigned char m_pass;      // the renderer's pass that draws it
    /* 0x15 */ unsigned char m_savedPass; // m_pass from before a fade (0xFF for none)
    /* 0x16 */ unsigned char m_alphaScale;
    /* 0x17 */ unsigned char unk17;       // set to 0, never read
    union { // RGBA
        /* 0x18 */ unsigned char m_tint[4];
        /* 0x18 */ int m_tintAll;
    };
    union { // light slots (0xFF for none)
        /* 0x1C */ unsigned char m_lights[4];
        /* 0x1C */ unsigned int m_allLights;
    };
    /* 0x20 */ int m_drawStamp;         // the frame it was last queued in
    /* 0x24 */ int m_fadeMaterialData;  // a material data word
    // The atomic's render callback from before the renderer set its own
    /* 0x28 */ RpAtomic* (*m_renderCallBack)(RpAtomic* atomic);
};

// What the game keeps for each clump
struct ClumpData {
    /* 0x00 */ RwSphere* m_cullSphere; // its atomics are culled by this if not NULL
    /* 0x04 */ CollisionMeshData* m_collisionMesh;
};

// Bits of a material data word that are changed directly (see MaterialData)
enum {
    MATERIAL_LOOPS = 0x40000000,
    MATERIAL_PLAYING = 0x20000000
};

// Where MaterialData's fields start in the word, for the code that reads the word itself
enum {
    MATERIAL_CULL_MODE_SHIFT = 0,
    MATERIAL_SRC_BLEND_SHIFT = 3,
    MATERIAL_DEST_BLEND_SHIFT = 7,
    MATERIAL_ALPHA_FUNC_SHIFT = 11,
    MATERIAL_ALPHA_REF_SHIFT = 15,
    MATERIAL_Z_TEST_SHIFT = 23,
    MATERIAL_ANIM_TYPE_SHIFT = 24,
    MATERIAL_OVERRIDES_CULL_SHIFT = 26,
    MATERIAL_UNK28_SHIFT = 28,  // unk28: its effect is unknown, only compared
    MATERIAL_PLAYING_SHIFT = 29,
    MATERIAL_LOOPED_SHIFT = 30,
    MATERIAL_PER_ATOMIC_SHIFT = 31
};

// What the game keeps for each material: how to draw it (the values are RenderWare render states')
// and how its UV animation plays. The first field is the most significant bit.
struct MaterialData {
    /* 0x00:0 */ unsigned int m_isPerAtomic : 1; // each atomic gets its own copy
    /* 0x00:1 */ unsigned int m_isLooped : 1;
    /* 0x00:2 */ unsigned int m_isPlaying : 1;
    /* 0x00:3 */ unsigned int unk28 : 1;         // set in a few materials; only compared
    /* 0x00:4 */ unsigned int unk27 : 1;         // 0 in all the game's materials; only copied with the rest
    /* 0x00:5 */ unsigned int m_overridesCull : 1; // cull mode 2 when blended
    /* 0x00:6 */ unsigned int m_animType : 2;      // 2: the animation steps between key frames
    /* 0x00:8 */ unsigned int m_zTest : 1;         // render state 6
    /* 0x00:9 */ unsigned int m_alphaRef : 8;      // 0x1E
    /* 0x00:17 */ unsigned int m_alphaFunc : 4;    // 0x1D
    /* 0x00:21 */ unsigned int m_destBlend : 4;    // 0xB
    /* 0x00:25 */ unsigned int m_srcBlend : 4;     // 0xA
    /* 0x00:29 */ unsigned int m_cullMode : 3;     // 0x14
};

// The offsets of the data in an atomic and a material (RenderWare plugin offsets)
extern int g_atomicDataOffset;
extern int g_materialDataOffset;

inline AtomicData* GetAtomicData(void* a_atomic) {
    return (AtomicData*)((char*)a_atomic + g_atomicDataOffset);
}
inline MaterialData* GetMaterialData(void* a_material) {
    return (MaterialData*)((char*)a_material + g_materialDataOffset);
}
// The material data as one word
inline unsigned int* GetMaterialWord(void* a_material) {
    return (unsigned int*)((char*)a_material + g_materialDataOffset);
}
inline unsigned int& GetMaterialFlags(RpMaterial* a_material) {
    return *(unsigned int*)((char*)a_material + g_materialDataOffset);
}

#endif
