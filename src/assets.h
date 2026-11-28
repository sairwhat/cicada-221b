#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "imgui.h"

struct ID3D11Device;
struct ID3D11ShaderResourceView;

namespace app_paths {

// Locates the project root regardless of whether the app was started from
// CLion, the build folder, or next to a deployed assets folder.
const std::filesystem::path& root();
std::filesystem::path file(const std::string& relative);
std::filesystem::path fromUtf8(const std::string& value);

} // namespace app_paths

struct Texture {
    ID3D11ShaderResourceView* srv = nullptr;
    int width = 0;
    int height = 0;

    bool valid() const { return srv != nullptr; }
    ImTextureID id() const { return static_cast<ImTextureID>(reinterpret_cast<intptr_t>(srv)); }
};

Texture loadTexture(ID3D11Device* device, const std::filesystem::path& path);
void releaseTexture(Texture& texture);

// Plays the Windows file picker and returns a UTF-8 path, or an empty string.
std::string pickImageFile();

// Plays a multi-select Windows file picker for post attachments. Returns UTF-8
// paths; an empty vector means the dialog was cancelled.
std::vector<std::string> pickDocumentFiles();
