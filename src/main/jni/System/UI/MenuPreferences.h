#pragma once
#include "MusicPlayer.h"
#include "Logo.h"

namespace menu_preferences {
inline float zoom = 1.f;

inline void Music(JavaVM* vm) {
    static bool enabled = false;
    if (ImGui::Checkbox("Music player", &enabled)) {
        if (enabled) music_player::Init(vm);
        else music_player::Stop();
    }
    if (!enabled) return;
    const auto state = music_player::GetSnapshot();
    ImGui::TextWrapped("%s", state->appFolder.c_str());
    if (ImGui::Button("Rescan")) music_player::Scan();
    if (state->scanning) ImGui::TextUnformatted("Scanning...");
    if (!state->error.empty()) ImGui::TextWrapped("%s", state->error.c_str());
    if (state->tracks.empty()) {
        ImGui::TextWrapped("Add audio files to the Music folder above and rescan.");
        return;
    }
    if (ImGui::Button("Previous")) music_player::Previous();
    ImGui::SameLine();
    if (ImGui::Button(state->playing ? "Pause" : "Play")) music_player::Toggle();
    ImGui::SameLine();
    if (ImGui::Button("Next")) music_player::Next();
    if (state->length > 0) {
        float position = state->position;
        if (ImGui::SliderFloat("Seconds", &position, 0.f, state->length, "%.0f"))
            music_player::Seek(position);
    }
    for (int i = 0; i < static_cast<int>(state->tracks.size()); ++i) {
        ImGui::PushID(i);
        if (ImGui::Selectable(state->tracks[i].title.c_str(), state->current == i))
            music_player::Engine().Queue({music_player::Action::Play,i,0.f,{},state->tracks[i].path});
        ImGui::PopID();
    }
}

inline void Draw(JavaVM* vm) {
    float opacity = GetLogoOpacity(), size = GetLogoSizeMultiplier();
    ImGui::SliderFloat("Menu size", &zoom, .85f, 1.25f, "%.2fx");
    if (ImGui::SliderFloat("Logo opacity", &opacity, .1f, 1.f, "%.2f")) SetLogoOpacity(opacity);
    if (ImGui::SliderFloat("Logo size", &size, .1f, 2.f, "%.2fx")) SetLogoSizeMultiplier(size);
    if (ImGui::Button("Reset sizes and opacity")) {
        zoom = 1.f;
        SetLogoOpacity(1.f);
        SetLogoSizeMultiplier(1.f);
    }
    bool sound = ui_sounds::Enabled();
    if (ImGui::Checkbox("UI sounds", &sound)) {
        ui_sounds::SetEnabled(sound);
        if (sound) ui_sounds::Play(ui_sounds::Cue::ToggleOn);
    }
    float volume = ui_sounds::Gain() * 100.f;
    if (ImGui::SliderFloat("Effects volume", &volume, 0.f, 100.f, "%.0f%%"))
        ui_sounds::SetGain(volume / 100.f);
    if (ImGui::IsItemDeactivatedAfterEdit()) ui_sounds::Play(ui_sounds::Cue::Slider);
    Music(vm);
}
}
