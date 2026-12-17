namespace ImGui
{
	// Drag an end to move it, drag between the ends (or Shift+drag) to move both.
	// CTRL+click to type both values.
	IMGUI_API bool RangeSliderFloat(const char* label, float* v1, float* v2, float v_min, float v_max, const char* format = "%.3f .. %.3f", ImGuiSliderFlags flags = 0);

} // namespace ImGui
