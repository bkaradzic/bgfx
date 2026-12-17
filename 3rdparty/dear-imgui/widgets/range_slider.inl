namespace ImGui
{

enum RangeSliderPart
{
    RangeSliderPart_None,
    RangeSliderPart_Min,
    RangeSliderPart_Max,
    RangeSliderPart_Both,
    RangeSliderPart_Either,
};

struct RangeSliderDrag
{
    RangeSliderPart part;
    bool            jumped;
    float           mouse;
    float           value[2];
    float           offset[2];
};

static RangeSliderDrag s_rangeSliderDrag;

static const float RangeSliderSlack = 3.0f;

static RangeSliderPart RangeSliderPartAt(float x, const ImRect& grab_min, const ImRect& grab_max)
{
    const float slack = RangeSliderSlack;
    const float lower = grab_min.GetCenter().x;
    const float upper = grab_max.GetCenter().x;

    if (x < grab_min.Min.x - slack)
        return RangeSliderPart_Min;

    if (x > grab_max.Max.x + slack)
        return RangeSliderPart_Max;

    if (lower == upper)
        return RangeSliderPart_Either;

    if (lower + slack >= upper - slack)
        return x < (lower + upper) * 0.5f ? RangeSliderPart_Min : RangeSliderPart_Max;

    return x <= lower + slack ? RangeSliderPart_Min
        :  x >= upper - slack ? RangeSliderPart_Max
        :  RangeSliderPart_Both
        ;
}

static int RangeSliderParse(const char* text, float* out, int max)
{
    int num = 0;

    while (*text != 0 && num < max)
    {
        if (text[0] == '.' && text[1] == '.')
        {
            text += 2;
            continue;
        }

        char* end = NULL;
        const float value = (float)strtod(text, &end);

        if (end == text)
        {
            ++text;
            continue;
        }

        if (value == value && ImAbs(value) < FLT_MAX)
            out[num++] = value;

        text = end;
    }

    return num;
}

bool RangeSliderFloat(const char* label, float* v1, float* v2, float v_min, float v_max, const char* format, ImGuiSliderFlags flags)
{
    ImGuiWindow* window = GetCurrentWindow();
    if (window->SkipItems)
        return false;

    IM_ASSERT((flags & ImGuiSliderFlags_Vertical) == 0);

    ImGuiContext& g = *GImGui;
    const ImGuiStyle& style = g.Style;
    const ImGuiID id = window->GetID(label);
    const float w = CalcItemWidth();

    const ImVec2 label_size = CalcTextSize(label, NULL, true);
    const ImRect frame_bb(window->DC.CursorPos, window->DC.CursorPos + ImVec2(w, label_size.y + style.FramePadding.y * 2.0f));
    const ImRect total_bb(frame_bb.Min, frame_bb.Max + ImVec2(label_size.x > 0.0f ? style.ItemInnerSpacing.x + label_size.x : 0.0f, 0.0f));

    const bool temp_input_allowed = (flags & ImGuiSliderFlags_NoInput) == 0;
    ItemSize(total_bb, style.FramePadding.y);
    if (!ItemAdd(total_bb, id, &frame_bb, temp_input_allowed ? ImGuiItemFlags_Inputable : 0))
        return false;

    if (format == NULL)
        format = "%.3f .. %.3f";

    char value_format[16];
    ImFormatString(value_format, IM_COUNTOF(value_format), "%%.%df", ImParseFormatPrecision(format, 3));

    const bool read_only = (g.LastItemData.ItemFlags & ImGuiItemFlags_ReadOnly) || (flags & ImGuiSliderFlags_ReadOnly);
    const bool hovered   = ItemHoverable(frame_bb, id, g.LastItemData.ItemFlags);
    bool just_activated = false;
    bool temp_input_is_active = temp_input_allowed && TempInputIsActive(id);
    if (!temp_input_is_active)
    {
        const bool clicked = hovered && IsMouseClicked(0, ImGuiInputFlags_None, id);
        const bool make_active = clicked || g.NavActivateId == id;
        if (clicked)
            SetKeyOwner(ImGuiKey_MouseLeft, id);
        if (make_active && temp_input_allowed)
            if ((clicked && g.IO.KeyCtrl) || (g.NavActivateId == id && (g.NavActivateFlags & ImGuiActivateFlags_PreferInput)))
                temp_input_is_active = true;

        if (make_active && !temp_input_is_active)
        {
            SetActiveID(id, window);
            SetFocusID(id, window);
            FocusWindow(window);
            g.ActiveIdUsingNavDirMask |= (1 << ImGuiDir_Left) | (1 << ImGuiDir_Right);
            just_activated = true;
        }
    }

    if (temp_input_is_active)
    {
        char buf[64];
        ImFormatString(buf, IM_COUNTOF(buf), value_format, *v1);
        const int len = (int)strlen(buf);
        buf[len] = ' ';
        ImFormatString(buf + len + 1, IM_COUNTOF(buf) - len - 1, value_format, *v2);

        g.LastItemData.ItemFlags |= ImGuiItemFlags_NoMarkEdited;
        g.LastItemData.ItemFlags &= ~ImGuiItemFlags_LiveEditOnInputText;
        const bool typed = TempInputText(frame_bb, id, label, buf, IM_COUNTOF(buf), ImGuiInputTextFlags_AutoSelectAll);
        g.LastItemData.ItemFlags &= ~ImGuiItemFlags_NoMarkEdited;

        float value[2];
        const int num = typed && !read_only ? RangeSliderParse(buf, value, 2) : 0;
        if (num == 0)
            return false;

        if (num == 1)
            value[1] = value[0];

        if (value[0] > value[1])
            ImSwap(value[0], value[1]);

        if (flags & ImGuiSliderFlags_ClampOnInput)
        {
            value[0] = ImClamp(value[0], v_min, v_max);
            value[1] = ImClamp(value[1], v_min, v_max);
        }

        if (value[0] == *v1 && value[1] == *v2)
            return false;

        *v1 = value[0];
        *v2 = value[1];
        MarkItemEdited(id);
        return true;
    }

    // Inactive id: SliderBehavior() only computes the grab.
    const auto grab_of = [&](float value)
    {
        ImRect grab_bb;
        SliderBehavior(frame_bb, ~id, ImGuiDataType_Float, &value, &v_min, &v_max, value_format, flags, &grab_bb);
        return grab_bb;
    };

    // Active id: SliderBehavior() computes the value under the mouse.
    const auto value_at = [&](float x)
    {
        const float offset    = g.SliderGrabClickOffset;
        const bool  activated = g.ActiveIdIsJustActivated;
        g.SliderGrabClickOffset   = g.IO.MousePos.x - x;
        g.ActiveIdIsJustActivated = false;

        ImRect grab_bb;
        float  value = v_min;
        SliderBehavior(frame_bb, id, ImGuiDataType_Float, &value, &v_min, &v_max, value_format, flags, &grab_bb);

        g.SliderGrabClickOffset   = offset;
        g.ActiveIdIsJustActivated = activated;
        return value;
    };

    const auto round_value = [&](float value)
    {
        if (flags & ImGuiSliderFlags_NoRoundToFormat)
            return value;

        char buf[64];
        ImFormatString(buf, IM_COUNTOF(buf), value_format, value);
        return (float)ImAtof(buf);
    };

    RangeSliderDrag& drag = s_rangeSliderDrag;
    const float mouse = g.IO.MousePos.x;
    float value[2] = { *v1, *v2 };

    if (g.ActiveId == id && g.ActiveIdSource == ImGuiInputSource_Mouse)
    {
        if (just_activated)
        {
            const ImRect grab[2] = { grab_of(*v1), grab_of(*v2) };
            drag.part     = g.IO.KeyShift ? RangeSliderPart_Both : RangeSliderPartAt(mouse, grab[0], grab[1]);
            drag.mouse    = mouse;
            drag.value[0] = *v1;
            drag.value[1] = *v2;

            for (int n = 0; n < 2; n++)
                drag.offset[n] = mouse - grab[n].GetCenter().x;

            const bool before = drag.part == RangeSliderPart_Min && mouse < grab[0].Min.x - RangeSliderSlack;
            const bool after  = drag.part == RangeSliderPart_Max && mouse > grab[1].Max.x + RangeSliderSlack;
            drag.jumped = before || after;

            if (drag.jumped)
                drag.offset[before ? 0 : 1] = 0.0f;
        }

        if (!g.IO.MouseDown[0])
        {
            ClearActiveID();
        }
        else if (!read_only)
        {
            const float grab_at[2] = { mouse - drag.offset[0], mouse - drag.offset[1] };

            // Not moved: keep the exact value, not the rounded one.
            const bool moved = drag.jumped || mouse != drag.mouse;

            if (drag.part == RangeSliderPart_Either && moved)
            {
                const float at = value_at(grab_at[0]);
                drag.part = at < value[0] ? RangeSliderPart_Min
                    : at > value[1] ? RangeSliderPart_Max
                    : drag.part
                    ;
            }

            switch (drag.part)
            {
            case RangeSliderPart_Min:
                value[0] = moved ? ImMin(value_at(grab_at[0]), value[1]) : drag.value[0];
                break;

            case RangeSliderPart_Max:
                value[1] = moved ? ImMax(value_at(grab_at[1]), value[0]) : drag.value[1];
                break;

            case RangeSliderPart_Both:
                value[0] = drag.value[0];
                value[1] = drag.value[1];

                if (moved)
                {
                    // Clamp the delta, so that the range keeps its width at the limits.
                    const float at_min = drag.mouse - drag.offset[0];
                    const float at_max = drag.mouse - drag.offset[1];
                    const float lo     = ImMin(grab_of(v_min).GetCenter().x - at_min, 0.0f);
                    const float hi     = ImMax(grab_of(v_max).GetCenter().x - at_max, 0.0f);
                    const float delta  = ImClamp(mouse - drag.mouse, lo, hi);

                    value[0] = value_at(at_min + delta);
                    value[1] = (flags & ImGuiSliderFlags_Logarithmic)
                        ? value_at(at_max + delta)
                        : ImMin(round_value(value[0] + (drag.value[1] - drag.value[0])), v_max)
                        ;
                    value[1] = ImMax(value[0], value[1]);
                }
                break;

            default:
                break;
            }
        }
    }
    else if (g.ActiveId == id)
    {
        ImRect grab_bb;
        float  lower = *v1;

        if (SliderBehavior(frame_bb, id, ImGuiDataType_Float, &lower, &v_min, &v_max, value_format, flags, &grab_bb))
        {
            const float delta = ImMin(lower - *v1, ImMax(v_max - *v2, 0.0f));
            value[0] = round_value(*v1 + delta);
            value[1] = round_value(*v2 + delta);
        }
    }

    const bool value_changed = value[0] != *v1 || value[1] != *v2;
    if (value_changed)
    {
        *v1 = value[0];
        *v2 = value[1];
        MarkItemEdited(id);
    }

    const bool active = g.ActiveId == id;
    RenderNavCursor(frame_bb, id);
    RenderFrame(frame_bb.Min, frame_bb.Max, GetColorU32(active ? ImGuiCol_FrameBgActive : hovered ? ImGuiCol_FrameBgHovered : ImGuiCol_FrameBg), true, style.FrameRounding);

    const ImRect grab[2] = { grab_of(*v1), grab_of(*v2) };
    if (grab[0].Max.x > grab[0].Min.x)
    {
        const RangeSliderPart part = active ? (g.ActiveIdSource == ImGuiInputSource_Mouse ? drag.part : RangeSliderPart_Both)
            : !hovered || read_only ? RangeSliderPart_None
            : g.IO.KeyShift ? RangeSliderPart_Both
            : RangeSliderPartAt(mouse, grab[0], grab[1])
            ;
        const bool both = part == RangeSliderPart_Both;
        const bool lit[2] =
        {
            both || part == RangeSliderPart_Either || part == RangeSliderPart_Min,
            both || part == RangeSliderPart_Either || part == RangeSliderPart_Max,
        };

        const float lower = ImFloor(grab[0].GetCenter().x) - 1.0f;
        const float upper = ImFloor(grab[1].GetCenter().x) + 1.0f;
        const ImU32 color[2] =
        {
            GetColorU32(lit[0] ? ImGuiCol_SliderGrabActive : ImGuiCol_SliderGrab),
            GetColorU32(lit[1] ? ImGuiCol_SliderGrabActive : ImGuiCol_SliderGrab),
        };

        window->DrawList->AddRectFilled(ImVec2(lower, grab[0].Min.y), ImVec2(upper, grab[1].Max.y), GetColorU32(both ? ImGuiCol_SliderGrabActive : ImGuiCol_SliderGrab, 0.45f));
        window->DrawList->AddRectFilled(grab[0].Min, ImVec2(lower, grab[0].Max.y), color[0], style.GrabRounding, ImDrawFlags_RoundLeft);
        window->DrawList->AddRectFilled(ImVec2(upper, grab[1].Min.y), grab[1].Max, color[1], style.GrabRounding, ImDrawFlags_RoundRight);

        if (part != RangeSliderPart_None && (hovered || active))
            SetMouseCursor(both ? ImGuiMouseCursor_Hand : ImGuiMouseCursor_ResizeEW);
    }

    char value_buf[128];
    const char* value_buf_end = value_buf + ImFormatString(value_buf, IM_COUNTOF(value_buf), format, *v1, *v2);
    RenderTextClipped(frame_bb.Min, frame_bb.Max, value_buf, value_buf_end, NULL, ImVec2(0.5f, 0.5f));

    if (label_size.x > 0.0f)
        RenderText(ImVec2(frame_bb.Max.x + style.ItemInnerSpacing.x, frame_bb.Min.y + style.FramePadding.y), label);

    IMGUI_TEST_ENGINE_ITEM_INFO(id, label, g.LastItemData.StatusFlags | (temp_input_allowed ? ImGuiItemStatusFlags_Inputable : 0));
    return value_changed;
}

} // namespace ImGui
