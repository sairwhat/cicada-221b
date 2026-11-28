#include "assets.h"

#include <fstream>
#include <vector>

#include <windows.h>
#include <commdlg.h>
#include <d3d11.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

namespace app_paths {

namespace {

bool looksLikeProject(const std::filesystem::path& path) {
    std::error_code ec;
    return std::filesystem::exists(path / "assets" / "logo-wordmark.png", ec);
}

std::filesystem::path detectRoot() {
    std::error_code ec;
    const std::filesystem::path cwd = std::filesystem::current_path(ec);
    if (!ec && looksLikeProject(cwd)) {
        return cwd;
    }

    wchar_t buffer[MAX_PATH] = {};
    if (GetModuleFileNameW(nullptr, buffer, MAX_PATH) > 0) {
        std::filesystem::path exe_dir = std::filesystem::path(buffer).parent_path();
        std::filesystem::path candidate = exe_dir;
        for (int i = 0; i < 4; ++i) {
            if (looksLikeProject(candidate)) {
                return candidate;
            }
            if (!candidate.has_parent_path()) {
                break;
            }
            candidate = candidate.parent_path();
        }
    }

    return std::filesystem::path(CICADA_PROJECT_ROOT);
}

} // namespace

const std::filesystem::path& root() {
    static const std::filesystem::path path = detectRoot();
    return path;
}

std::filesystem::path file(const std::string& relative) {
    return root() / fromUtf8(relative);
}

std::filesystem::path fromUtf8(const std::string& value) {
    return std::filesystem::path(std::u8string(value.begin(), value.end()));
}

} // namespace app_paths

Texture loadTexture(ID3D11Device* device, const std::filesystem::path& path) {
    Texture texture;
    if (!device) {
        return texture;
    }

    std::ifstream input(path, std::ios::binary);
    if (!input.is_open()) {
        return texture;
    }
    std::vector<unsigned char> bytes((std::istreambuf_iterator<char>(input)),
                                     std::istreambuf_iterator<char>());
    if (bytes.empty()) {
        return texture;
    }

    int width = 0;
    int height = 0;
    int channels = 0;
    stbi_uc* pixels = stbi_load_from_memory(bytes.data(),
                                           static_cast<int>(bytes.size()),
                                           &width, &height, &channels, 4);
    if (!pixels || width <= 0 || height <= 0) {
        if (pixels) {
            stbi_image_free(pixels);
        }
        return texture;
    }

    D3D11_TEXTURE2D_DESC desc = {};
    desc.Width = static_cast<UINT>(width);
    desc.Height = static_cast<UINT>(height);
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_IMMUTABLE;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA initial = {};
    initial.pSysMem = pixels;
    initial.SysMemPitch = static_cast<UINT>(width * 4);

    ID3D11Texture2D* gpu_texture = nullptr;
    if (SUCCEEDED(device->CreateTexture2D(&desc, &initial, &gpu_texture)) && gpu_texture) {
        D3D11_SHADER_RESOURCE_VIEW_DESC view = {};
        view.Format = desc.Format;
        view.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        view.Texture2D.MipLevels = 1;
        if (SUCCEEDED(device->CreateShaderResourceView(gpu_texture, &view, &texture.srv))) {
            texture.width = width;
            texture.height = height;
        }
        gpu_texture->Release();
    }

    stbi_image_free(pixels);
    return texture;
}

void releaseTexture(Texture& texture) {
    if (texture.srv) {
        texture.srv->Release();
    }
    texture = Texture{};
}

std::string pickImageFile() {
    wchar_t filename[MAX_PATH] = {};
    OPENFILENAMEW dialog = {};
    dialog.lStructSize = sizeof(dialog);
    dialog.lpstrFilter =
        L"Images\0*.png;*.jpg;*.jpeg;*.bmp;*.tga\0All files\0*.*\0";
    dialog.lpstrFile = filename;
    dialog.nMaxFile = MAX_PATH;
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
    dialog.lpstrTitle = L"Choose a profile picture";

    if (!GetOpenFileNameW(&dialog)) {
        return {};
    }

    int size = WideCharToMultiByte(CP_UTF8, 0, filename, -1, nullptr, 0, nullptr, nullptr);
    if (size <= 0) {
        return {};
    }
    std::string result(static_cast<std::size_t>(size - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, filename, -1, result.data(), size, nullptr, nullptr);
    return result;
}

namespace {

std::string utf8FromWide(const std::wstring& value) {
    if (value.empty()) {
        return {};
    }
    const int size = WideCharToMultiByte(CP_UTF8, 0, value.c_str(),
                                         static_cast<int>(value.size()), nullptr, 0, nullptr,
                                         nullptr);
    if (size <= 0) {
        return {};
    }
    std::string result(static_cast<std::size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, value.c_str(), static_cast<int>(value.size()),
                        result.data(), size, nullptr, nullptr);
    return result;
}

} // namespace

std::vector<std::string> pickDocumentFiles() {
    std::vector<wchar_t> filename(32768, L'\0');
    OPENFILENAMEW dialog = {};
    dialog.lStructSize = sizeof(dialog);
    dialog.lpstrFilter =
        L"Documents and images\0"
        L"*.pdf;*.doc;*.docx;*.txt;*.rtf;*.odt;*.md;*.csv;*.xls;*.xlsx;*.ppt;*.pptx;"
        L"*.png;*.jpg;*.jpeg;*.gif;*.bmp;*.webp\0"
        L"Documents\0*.pdf;*.doc;*.docx;*.txt;*.rtf;*.odt;*.md;*.csv;*.xls;*.xlsx;*.ppt;*.pptx\0"
        L"Images\0*.png;*.jpg;*.jpeg;*.gif;*.bmp;*.webp\0"
        L"All files\0*.*\0";
    dialog.lpstrFile = filename.data();
    dialog.nMaxFile = static_cast<DWORD>(filename.size());
    dialog.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR |
                   OFN_ALLOWMULTISELECT | OFN_EXPLORER;
    dialog.lpstrTitle = L"Attach files to your post";

    if (!GetOpenFileNameW(&dialog)) {
        return {};
    }

    std::vector<std::string> results;
    const wchar_t* cursor = filename.data();
    const std::wstring first(cursor);
    cursor += first.size() + 1;

    if (*cursor == L'\0') {
        // A single selection stores the full path in the first slot.
        results.push_back(utf8FromWide(first));
        return results;
    }

    // A multiple selection stores the directory followed by each file name.
    while (*cursor != L'\0') {
        const std::wstring name(cursor);
        cursor += name.size() + 1;
        const std::filesystem::path path = std::filesystem::path(first) / name;
        results.push_back(utf8FromWide(path.wstring()));
    }
    return results;
}
