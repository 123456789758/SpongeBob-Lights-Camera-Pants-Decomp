// The file name is made up (the original's isn't known).
// The HUD's overlay layout: two bars for widescreen shots, a heading with up to three button prompts
// and the message shown when the controller can't be read. The names are made up.

#include "game/ui/OverlayLayout.h"
#include "game/ui/widgets/TextWidget.h"
#include "game/ui/widgets/TextureWidget.h"
#include "engine/macros.h"

// The buttons' places in their textures (u0, v0, u1, v1)
static const float s_acceptUV[4] = {0.0f, 0.0f, 0.5f, 0.5f};
static const float s_backUV[4] = {0.5f, 0.0f, 1.0f, 0.5f};
static const float s_browseUV[4] = {0.0f, 0.0f, 1.0f, 1.0f};
static const float s_unusedUV[4] = {0.0f, 0.0f, 0.5f, 0.5f};
static const float s_zoomOutUV[4] = {0.5f, 0.0f, 1.0f, 0.5f};
static const float s_rotateUV[4] = {0.0f, 0.5f, 1.0f, 1.0f};
static const float s_clearUV[4] = {0.5f, 0.0f, 1.0f, 0.5f};
static const float s_humanUV[4] = {0.0f, 0.0f, 0.5f, 0.5f};
static const float s_comUV[4] = {0.0f, 0.5f, 0.5f, 1.0f};
static const float s_barSize[2] = {670.0f, 84.0f};
static const float s_iconSize[2] = {32.0f, 32.0f};

static inline void SetIconUV(TextureWidget* a_icon, const float* a_uv)
{
    a_icon->SetTextureUV(a_uv[0], a_uv[1], a_uv[2], a_uv[3], 0.0f, 3);
}

const char* g_overlayFont = "sbhud.fon";

const char* g_padErrorTextIds[8] = {
    "999-218", "999-219", "999-220", "999-221", "999-222", "999-223", "999-224", "999-227",
};

inline TextureWidget* OverlayLayout::AddSprite(const String& a_name)
{
    TextureWidget* widget = new TextureWidget(a_name);
    InsertWidget(widget, -1);
    widget->Init();
    return widget;
}

inline TextWidget* OverlayLayout::AddText(const String& a_name)
{
    TextWidget* widget = new TextWidget(a_name);
    InsertWidget(widget, -1);
    widget->Init();
    return widget;
}

// 0x80260A60
OverlayLayout::OverlayLayout(const String& a_name) : DisplayLayout(a_name), m_headingParent(0), m_headingText(0)
{
    m_isHeadingVisible = false;
    m_padErrorText = 0;
    m_padErrorBackground = 0;
#if AVOID_UB
    // otherwise unset until the bars are first shown or hidden, and a script can ask before that
    m_areBarsVisible = false;
#endif
}

// 0x80260AD4
OverlayLayout::~OverlayLayout()
{
}

// 0x80260B34
bool OverlayLayout::Init()
{
    m_topBar = AddSprite("widescreen_top");
    m_topBar->SetTexture("tex_hud_black");
    m_topBar->SetTextureUV(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3);
    m_topBar->m_justify = JT_TOP_CENTER;
    m_topBar->SetDimensions(s_barSize[0], s_barSize[1]);
    m_topBar->m_useLayout = false;
    m_topBar->SetPosition(0.5f, -0.25f, 0.0f, 3);
    m_topBar->SetAlpha(0.0f, 0.0f);

    m_bottomBar = AddSprite("widescreen_bottom");
    m_topBar->CopyTo(m_bottomBar);
    m_bottomBar->SetPosition(0.5f, 1.25f, 0.0f, 3);
    m_bottomBar->m_justify = JT_BOTTOM_CENTER;

    m_headingParent = AddWidget("OverlayHeadingParent", WT_DUMMY, -1);
    m_headingParent->m_useLayout = false;

    m_headingText = AddText("OverlayHeadingLabel");
    m_headingText->m_useLayout = false;
    m_headingText->SetPosRelativeToParent(true, true);
    m_headingText->SetPosition(0.0f, 0.0f, 0.0f, 3);
    m_headingText->SetParentAnchor(0.5f, 0.25f);
    m_headingText->m_justify = JT_TOP_CENTER;
    m_headingText->SetAlpha(0.0f, 0.0f);
    m_headingText->SetFont(g_overlayFont);
    m_headingParent->AttachChild(m_headingText);
    m_headingParent->m_justify = JT_TOP_CENTER;
    m_headingParent->SetPosition(0.5f, 0.0f, 0.0f, 3);

    for (int i = 0; i < ARRAY_SIZE(m_prompts); i++) {
        m_prompts[i].m_button = PROMPT_NONE;
        String number;
        number.Format("%d", i);
        m_prompts[i].m_parent = AddWidget(String("parent_") + number, WT_DUMMY, -1);
        m_prompts[i].m_parent->m_useLayout = false;
        m_prompts[i].m_label = AddText(String("label_") + number);
        m_prompts[i].m_label->m_useLayout = false;
        m_prompts[i].m_label->SetPosRelativeToParent(true, true);
        m_prompts[i].m_label->SetPosition(0.0f, 0.0f, 0.0f, 3);
        m_prompts[i].m_label->SetParentAnchor(0.0f, 0.85f);
        m_prompts[i].m_label->m_justify = JT_BOTTOM_LEFT;
        m_prompts[i].m_label->SetAlpha(0.0f, 0.0f);
        m_prompts[i].m_label->SetFont(g_overlayFont);
        m_prompts[i].m_label->SetVisible(false);
        m_prompts[i].m_icon = AddSprite(String("icon_") + number);
        m_prompts[i].m_icon->SetDimensions(s_iconSize[0], s_iconSize[1]);
        m_prompts[i].m_icon->m_useLayout = false;
        m_prompts[i].m_icon->SetPosRelativeToParent(true, true);
        m_prompts[i].m_icon->SetPosition(0.0f, 0.0f, 0.0f, 3);
        m_prompts[i].m_icon->m_justify = JT_BOTTOM_RIGHT;
        m_prompts[i].m_icon->SetParentAnchor(1.0f, 1.0f);
        m_prompts[i].m_icon->SetAlpha(0.0f, 0.0f);
        m_prompts[i].m_icon->SetVisible(false);
        m_prompts[i].m_parent->AttachChild(m_prompts[i].m_label);
        m_prompts[i].m_parent->AttachChild(m_prompts[i].m_icon);

        Vector2 size;
        const Vector2& text = m_prompts[i].m_label->m_extents;
        const Vector2& icon = m_prompts[i].m_icon->m_extents;
        float height = Greater(text.y, icon.y);
        float width = text.x + icon.x;
        size.y = height;
        size.x = width;
        m_prompts[i].m_parent->SetExtents(&size);
    }

    m_prompts[0].m_parent->m_justify = JT_BOTTOM_LEFT;
    m_prompts[0].m_parent->SetPosition(0.08f, 1.0f, 0.0f, 3);
    m_prompts[1].m_parent->m_justify = JT_BOTTOM_CENTER;
    m_prompts[1].m_parent->SetPosition(0.5f, 1.0f, 0.0f, 3);
    m_prompts[2].m_parent->m_justify = JT_BOTTOM_RIGHT;
    m_prompts[2].m_parent->SetPosition(0.92f, 1.0f, 0.0f, 3);

    m_padErrorBackground = (TextureWidget*)AddWidget("PadErrorBG", WT_TEXTURE, -1);
    if (m_padErrorBackground != 0) {
        m_padErrorBackground->SetTexture("tex_hud_black");
        m_padErrorBackground->SetTextureUV(0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 3);
        m_padErrorBackground->m_justify = JT_MIDDLE_CENTER;
        m_padErrorBackground->m_useLayout = false;
        m_padErrorBackground->SetPosition(0.5f, 0.5f, 0.0f, 3);
        m_padErrorBackground->SetVisible(false);
    }

    m_padErrorText = (TextWidget*)AddWidget("NoPadError", WT_TEXT, -1);
    m_padErrorText->m_useLayout = false;
    m_padErrorText->SetPosition(0.5f, 0.5f, 0.0f, 3);
    m_padErrorText->m_justify = JT_MIDDLE_CENTER;
    m_padErrorText->SetFont(g_overlayFont);
    SetWidgetColor(m_padErrorText, 0xFF, 0xFF, 0, 0);
    m_padErrorText->m_style = 4;
    m_padErrorText->SetCharSpacing(2);
    m_padErrorText->SetVisible(false);

    bool ok = DisplayLayout::Init();
    SetOverlayStyle(OT_NONE);
    return ok;
}

// 0x80261430
void OverlayLayout::SetButtonPrompt(int a_place, int a_prompt)
{
    m_prompts[a_place].m_button = a_prompt;
    m_overlayStyle = OT_CUSTOM;
    m_prompts[a_place].m_icon->SetDimensions(s_iconSize[0], s_iconSize[1]);
    switch (a_prompt) {
    default:
        m_prompts[a_place].m_label->SetAlpha(0.0f, 0.25f);
        m_prompts[a_place].m_icon->SetAlpha(0.0f, 0.25f);
        return;
    case PROMPT_ACCEPT:
        m_prompts[a_place].m_label->SetTextId("999-200");
        m_prompts[a_place].m_icon->SetTexture("tx8_fe_buttons");
        SetIconUV(m_prompts[a_place].m_icon, s_acceptUV);
        break;
    case PROMPT_CONTINUE:
        m_prompts[a_place].m_label->SetTextId("999-201");
        m_prompts[a_place].m_icon->SetTexture("tx8_fe_buttons");
        SetIconUV(m_prompts[a_place].m_icon, s_acceptUV);
        break;
    case PROMPT_YES:
        m_prompts[a_place].m_label->SetTextId("999-202");
        m_prompts[a_place].m_icon->SetTexture("tx8_fe_buttons");
        SetIconUV(m_prompts[a_place].m_icon, s_acceptUV);
        break;
    case PROMPT_SKIP:
        m_prompts[a_place].m_label->SetTextId("999-203");
        m_prompts[a_place].m_icon->SetTexture("tx8_fe_buttons");
        SetIconUV(m_prompts[a_place].m_icon, s_acceptUV);
        break;
    case PROMPT_BACK:
        m_prompts[a_place].m_label->SetTextId("999-205");
        m_prompts[a_place].m_icon->SetTexture("tx8_fe_buttons");
        SetIconUV(m_prompts[a_place].m_icon, s_backUV);
        break;
    case PROMPT_CANCEL:
        m_prompts[a_place].m_label->SetTextId("999-204");
        m_prompts[a_place].m_icon->SetTexture("tx8_fe_buttons");
        SetIconUV(m_prompts[a_place].m_icon, s_backUV);
        break;
    case PROMPT_NO:
        m_prompts[a_place].m_label->SetTextId("999-206");
        m_prompts[a_place].m_icon->SetTexture("tx8_fe_buttons");
        SetIconUV(m_prompts[a_place].m_icon, s_backUV);
        break;
    case PROMPT_BROWSE:
        m_prompts[a_place].m_label->SetTextId("999-207");
        m_prompts[a_place].m_icon->SetTexture("tx8_hud_dpad");
        SetIconUV(m_prompts[a_place].m_icon, s_browseUV);
        break;
    case PROMPT_ZOOM_IN:
        m_prompts[a_place].m_label->SetTextId("999-213");
        m_prompts[a_place].m_icon->SetTexture("tx8_fe_buttons");
        SetIconUV(m_prompts[a_place].m_icon, s_acceptUV);
        break;
    case PROMPT_ZOOM_OUT:
        m_prompts[a_place].m_label->SetTextId("999-214");
        m_prompts[a_place].m_icon->SetTexture("tx8_fe_buttons");
        SetIconUV(m_prompts[a_place].m_icon, s_zoomOutUV);
        break;
    case PROMPT_ROTATE:
        m_prompts[a_place].m_label->SetTextId("999-215");
        m_prompts[a_place].m_icon->SetTexture("tx8_hud_arrow_lr");
        SetIconUV(m_prompts[a_place].m_icon, s_rotateUV);
        m_prompts[a_place].m_icon->SetDimensions(42.0f, 26.0f);
        break;
    case PROMPT_CLEAR:
        m_prompts[a_place].m_label->SetTextId("999-192");
        m_prompts[a_place].m_icon->SetTexture("tx8_fe_buttons");
        SetIconUV(m_prompts[a_place].m_icon, s_clearUV);
        break;
    case PROMPT_HUMAN:
        m_prompts[a_place].m_label->SetTextId("999-190");
        m_prompts[a_place].m_icon->SetTexture("tx8_fe_buttons");
        SetIconUV(m_prompts[a_place].m_icon, s_humanUV);
        break;
    case PROMPT_COM:
        m_prompts[a_place].m_label->SetTextId("999-191");
        m_prompts[a_place].m_icon->SetTexture("tx8_fe_buttons");
        SetIconUV(m_prompts[a_place].m_icon, s_comUV);
        break;
    }
    m_prompts[a_place].m_label->SetVisible(true);
    m_prompts[a_place].m_icon->SetVisible(true);
    m_prompts[a_place].m_label->SetAlpha(1.0f, 0.25f);
    m_prompts[a_place].m_icon->SetAlpha(1.0f, 0.25f);

    Vector2 size;
    const Vector2& text = m_prompts[a_place].m_label->m_extents;
    const Vector2& icon = m_prompts[a_place].m_icon->m_extents;
    float height = Greater(text.y, icon.y);
    float width = 1.25f * icon.x + text.x;
    size.y = height;
    size.x = width;
    m_prompts[a_place].m_parent->SetExtents(&size);
}

// 0x80261D30
void OverlayLayout::SetOverlayStyle(int a_style)
{
    switch (a_style) {
    default:
        SetButtonPrompt(0, PROMPT_NONE);
        SetButtonPrompt(1, PROMPT_NONE);
        SetButtonPrompt(2, PROMPT_NONE);
        break;
    case OT_CUSTOM:
        break;
    case OT_ACCEPT:
        SetButtonPrompt(0, PROMPT_NONE);
        SetButtonPrompt(1, PROMPT_ACCEPT);
        SetButtonPrompt(2, PROMPT_NONE);
        break;
    case OT_CONTINUE:
        SetButtonPrompt(0, PROMPT_NONE);
        SetButtonPrompt(1, PROMPT_CONTINUE);
        SetButtonPrompt(2, PROMPT_NONE);
        break;
    case OT_SKIP:
        SetButtonPrompt(0, PROMPT_NONE);
        SetButtonPrompt(1, PROMPT_SKIP);
        SetButtonPrompt(2, PROMPT_NONE);
        break;
    case OT_BACK:
        SetButtonPrompt(0, PROMPT_NONE);
        SetButtonPrompt(1, PROMPT_BACK);
        SetButtonPrompt(2, PROMPT_NONE);
        break;
    case OT_CANCEL:
        SetButtonPrompt(0, PROMPT_NONE);
        SetButtonPrompt(1, PROMPT_CANCEL);
        SetButtonPrompt(2, PROMPT_NONE);
        break;
    case OT_BACK_ACCEPT:
        SetButtonPrompt(0, PROMPT_BACK);
        SetButtonPrompt(1, PROMPT_NONE);
        SetButtonPrompt(2, PROMPT_ACCEPT);
        break;
    case OT_BACK_CONTINUE:
        SetButtonPrompt(0, PROMPT_BACK);
        SetButtonPrompt(1, PROMPT_NONE);
        SetButtonPrompt(2, PROMPT_CONTINUE);
        break;
    case OT_CANCEL_ACCEPT:
        SetButtonPrompt(0, PROMPT_CANCEL);
        SetButtonPrompt(1, PROMPT_NONE);
        SetButtonPrompt(2, PROMPT_ACCEPT);
        break;
    case OT_BROWSE_ACCEPT:
        SetButtonPrompt(0, PROMPT_BROWSE);
        SetButtonPrompt(1, PROMPT_NONE);
        SetButtonPrompt(2, PROMPT_ACCEPT);
        break;
    case OT_BROWSE_BACK_ACCEPT:
        SetButtonPrompt(0, PROMPT_BROWSE);
        SetButtonPrompt(1, PROMPT_BACK);
        SetButtonPrompt(2, PROMPT_ACCEPT);
        break;
    case OT_BROWSE_BACK:
        SetButtonPrompt(0, PROMPT_BROWSE);
        SetButtonPrompt(1, PROMPT_BACK);
        SetButtonPrompt(2, PROMPT_NONE);
        break;
    case OT_BROWSE_BACK_ZOOMIN:
        SetButtonPrompt(0, PROMPT_BROWSE);
        SetButtonPrompt(1, PROMPT_BACK);
        SetButtonPrompt(2, PROMPT_ZOOM_IN);
        break;
    case OT_ROTATE_ZOOMOUT:
        SetButtonPrompt(0, PROMPT_ROTATE);
        SetButtonPrompt(1, PROMPT_NONE);
        SetButtonPrompt(2, PROMPT_ZOOM_OUT);
        break;
    case OT_ZOOMOUT:
        SetButtonPrompt(0, PROMPT_NONE);
        SetButtonPrompt(1, PROMPT_NONE);
        SetButtonPrompt(2, PROMPT_ZOOM_OUT);
        break;
    case OT_BROWSE_CLEAR_ACCEPT:
        SetButtonPrompt(0, PROMPT_BROWSE);
        SetButtonPrompt(1, PROMPT_CLEAR);
        SetButtonPrompt(2, PROMPT_ACCEPT);
        break;
    case OT_CLEAR:
        SetButtonPrompt(0, PROMPT_NONE);
        SetButtonPrompt(1, PROMPT_CLEAR);
        SetButtonPrompt(2, PROMPT_NONE);
        break;
    case OT_CLEAR_ACCEPT:
        SetButtonPrompt(0, PROMPT_CLEAR);
        SetButtonPrompt(1, PROMPT_NONE);
        SetButtonPrompt(2, PROMPT_ACCEPT);
        break;
    case OT_PLAYER_RECONFIG:
        SetButtonPrompt(0, PROMPT_BACK);
        SetButtonPrompt(1, PROMPT_HUMAN);
        SetButtonPrompt(2, PROMPT_COM);
        break;
    case OT_PLAYER_RECONFIG_NO_BACK:
        SetButtonPrompt(0, PROMPT_HUMAN);
        SetButtonPrompt(1, PROMPT_NONE);
        SetButtonPrompt(2, PROMPT_COM);
        break;
    case OT_PLAYER_RECONFIG_NO_HUMAN:
        SetButtonPrompt(0, PROMPT_BACK);
        SetButtonPrompt(1, PROMPT_NONE);
        SetButtonPrompt(2, PROMPT_COM);
        break;
    }
    if (a_style == 0) {
        m_visible = false;
    } else {
        m_visible = true;
    }
    m_overlayStyle = a_style;
}

// 0x80262194
void OverlayLayout::SetOverLayPadErrorMessage(bool a_show, int a_message)
{
    if (m_padErrorText != 0) {
        m_padErrorText->SetVisible(a_show);
        if (m_padErrorBackground != 0) {
            m_padErrorBackground->SetVisible(a_show);
        }
        if (a_show) {
            m_padErrorText->SetTextId(g_padErrorTextIds[a_message]);
            if (m_padErrorBackground != 0) {
                Vector2 size;
                float width = 0.1f;
                float height = 0.1f;
                width += m_padErrorText->m_extents.x;
                height += m_padErrorText->m_extents.y + m_verticalSpacing;
                size.x = width;
                size.y = height;
                m_padErrorBackground->SetExtents(&size);
            }
        }
    }
}

// 0x802622A0
bool OverlayLayout::IsOverLayPadErrorMessageVisible()
{
    if (m_padErrorText != 0) {
        return m_padErrorText->m_isVisible;
    }
    return false;
}

// 0x802622BC
void OverlayLayout::SetWidescreenBarsVisible(bool a_show, float a_time)
{
    m_areBarsVisible = a_show;
    if (m_areBarsVisible) {
        m_topBar->SetPosition(0.5f, -0.1f, a_time, 3);
        m_bottomBar->SetPosition(0.5f, 1.1f, a_time, 3);
        m_topBar->SetAlpha(1.0f, a_time);
        m_bottomBar->SetAlpha(1.0f, a_time);
    } else {
        m_topBar->SetPosition(0.5f, -0.25f, a_time, 3);
        m_bottomBar->SetPosition(0.5f, 1.25f, a_time, 3);
        m_topBar->SetAlpha(0.0f, a_time);
        m_bottomBar->SetAlpha(0.0f, a_time);
    }
}

// 0x802623AC
void OverlayLayout::SetHeadingVisible(bool a_show, float a_time)
{
    m_isHeadingVisible = a_show;
    if (m_isHeadingVisible) {
        m_headingText->SetAlpha(1.0f, a_time);
    } else {
        m_headingText->SetAlpha(0.0f, a_time);
    }
}
