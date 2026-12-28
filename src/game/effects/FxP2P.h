#ifndef GAME_FXP2P_H
#define GAME_FXP2P_H

#include "engine/EngineTypes.h"
#include "engine/util/ObjectArray.h"
#include "engine/text/TextRenderer.h"
#include "engine/objects/GameObject.h"
#include "game/effects/FxEffect.h"

// The file name is made up (the original's isn't known).
// The point-to-point effect (FxP2P.cpp): lines of points from a start to an end, drawn as ribbons,
// for ropes, lines, beams and lightning. The names are made up; unknown ones keep their addresses.

struct RwTexture;

// Which way a line's ribbon faces
enum RibbonFacing { RIBBON_UPRIGHT = 0, RIBBON_FACING_LINE = 1, RIBBON_FACING_SEGMENTS = 2 };

// How far each line's ends may be moved from the effect's
struct LineSpread {
    /* 0x00 */ float m_across;
    /* 0x04 */ float m_up;
};

// A point on a line: RenderWare's vector, set from the engine's
struct FxP2PPoint : public RwV3d {
    FxP2PPoint& operator=(const Vector3& a_vector) {
        x = a_vector.x;
        y = a_vector.y;
        z = a_vector.z;
        return *this;
    }
};

class FxP2P : public FxEffect {
public:
    FxP2P();
    virtual ~FxP2P();
    virtual FxEffect* Clone();
    // 0x800A9004
    virtual int GetType() { return 1; }
    virtual void Update(float a_dt);
    virtual void Draw();
    virtual bool Read(RwStream* a_stream, bool a_unused);

    // Makes room for the lines and their points
    void Allocate();
    // Set how many lines there are, and how many segments each has
    void SetLineCount(unsigned int a_lineCount);
    void SetSegmentCount(int a_segmentCount);
    // Set where it starts and ends
    void SetStart(const RwV3d* a_start);
    void SetEnd(const RwV3d* a_end);
    // Sets the colors at the start and the end, and how much they vary at random
    void SetColors(const RwRGBA* a_startColor, const RwRGBA* a_endColor, const RwRGBA* a_colorJitter);
    void SetTexture(RwTexture* a_texture);
    // Moves each line's ends by random amounts up to a_spread
    void SpreadLines(const LineSpread* a_spread);
    // The points of a line
    FxP2PPoint* GetPoints(int a_line);

    // The points of each line (one more than the segments)
    /* 0x08 */ ObjectArray<Array<FxP2PPoint> > m_lines;
    /* 0x18 */ RwV3d m_start;
    /* 0x24 */ RwV3d m_end;
    // Where each line starts and ends
    /* 0x30 */ Array<FxP2PPoint> m_lineStarts;
    /* 0x40 */ Array<FxP2PPoint> m_lineEnds;
    /* 0x50 */ LineSpread m_spread;
    // How far the points are jittered along each of m_axes
    /* 0x58 */ RwV3d m_jitter;
    /* 0x64 */ int m_lineCount;
    /* 0x68 */ int m_segmentCount;
    // The ribbon's width at its start and end, and how much of the texture lies along it
    /* 0x6C */ float m_startWidth;
    /* 0x70 */ float m_endWidth;
    /* 0x74 */ float m_textureRepeat;
    // The texture's scrolling
    /* 0x78 */ float m_scrollSpeed;
    /* 0x7C */ float m_scrollSpan;
    /* 0x80 */ RwRGBA m_startColor;
    /* 0x84 */ RwRGBA m_endColor;
    /* 0x88 */ RwRGBA m_colorJitter;  // how much the colors vary
    // Made from the start and end; the points are jittered along them
    /* 0x8C */ RwMatrixTag m_axes;
    /* 0xCC */ RwTexture* m_texture;
    /* 0xD0 */ int m_srcBlend;
    /* 0xD4 */ int m_destBlend;
    /* 0xD8:0 */ unsigned char m_facing : 2;  // a RibbonFacing
    /* 0xD8:2 */ unsigned char m_axesDirty : 1;
    /* 0xD8:3 */ unsigned char m_keepPoints : 1;  // keeps the points as they are
    /* 0xDC */ float m_textureOffset;                   // where along the texture it starts
};

#endif
