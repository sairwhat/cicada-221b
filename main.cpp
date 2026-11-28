#include <algorithm>
#include <string>

#include <windows.h>
#include <d3d11.h>
#include <dwmapi.h>

#include "imgui.h"
#include "imgui_impl_dx11.h"
#include "imgui_impl_win32.h"

#include "app.h"
#include "assets.h"
#include "theme.h"

static ID3D11Device* g_device = nullptr;
static ID3D11DeviceContext* g_context = nullptr;
static IDXGISwapChain* g_swap_chain = nullptr;
static bool g_swap_chain_occluded = false;
static UINT g_resize_width = 0;
static UINT g_resize_height = 0;
static ID3D11RenderTargetView* g_render_target = nullptr;

static int g_min_client_width = 1100;
static int g_min_client_height = 640;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam,
                                                             LPARAM lParam);

static void createRenderTarget() {
    ID3D11Texture2D* back_buffer = nullptr;
    g_swap_chain->GetBuffer(0, IID_PPV_ARGS(&back_buffer));
    if (back_buffer) {
        g_device->CreateRenderTargetView(back_buffer, nullptr, &g_render_target);
        back_buffer->Release();
    }
}

static void cleanupRenderTarget() {
    if (g_render_target) {
        g_render_target->Release();
        g_render_target = nullptr;
    }
}

static bool createDeviceD3D(HWND hwnd) {
    DXGI_SWAP_CHAIN_DESC description = {};
    description.BufferCount = 2;
    description.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    description.OutputWindow = hwnd;
    description.SampleDesc.Count = 1;
    description.Windowed = TRUE;
    description.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    const D3D_FEATURE_LEVEL levels[2] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0};
    D3D_FEATURE_LEVEL obtained_level = D3D_FEATURE_LEVEL_10_0;
    UINT flags = 0;
#if defined(_DEBUG)
    flags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

    HRESULT result = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags, levels, 2, D3D11_SDK_VERSION,
        &description, &g_swap_chain, &g_device, &obtained_level, &g_context);

    if (result == DXGI_ERROR_UNSUPPORTED) {
        result = D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_WARP, nullptr, flags, levels, 2, D3D11_SDK_VERSION,
            &description, &g_swap_chain, &g_device, &obtained_level, &g_context);
    }

#if defined(_DEBUG)
    if (FAILED(result)) {
        flags &= ~static_cast<UINT>(D3D11_CREATE_DEVICE_DEBUG);
        result = D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, flags, levels, 2, D3D11_SDK_VERSION,
            &description, &g_swap_chain, &g_device, &obtained_level, &g_context);
    }
#endif

    if (result != S_OK) {
        return false;
    }

    createRenderTarget();
    return true;
}

static void cleanupDeviceD3D() {
    cleanupRenderTarget();
    if (g_swap_chain) {
        g_swap_chain->Release();
        g_swap_chain = nullptr;
    }
    if (g_context) {
        g_context->Release();
        g_context = nullptr;
    }
    if (g_device) {
        g_device->Release();
        g_device = nullptr;
    }
}

static LRESULT WINAPI windowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
    if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wparam, lparam)) {
        return true;
    }

    switch (msg) {
        case WM_SIZE:
            if (wparam == SIZE_MINIMIZED) {
                return 0;
            }
            g_resize_width = static_cast<UINT>(LOWORD(lparam));
            g_resize_height = static_cast<UINT>(HIWORD(lparam));
            return 0;
        case WM_SYSCOMMAND:
            if ((wparam & 0xFFF0) == SC_KEYMENU) {
                return 0;
            }
            break;
        case WM_GETMINMAXINFO: {
            RECT minimum = {0, 0, g_min_client_width, g_min_client_height};
            AdjustWindowRect(&minimum, WS_OVERLAPPEDWINDOW, FALSE);
            auto* info = reinterpret_cast<MINMAXINFO*>(lparam);
            info->ptMinTrackSize.x = minimum.right - minimum.left;
            info->ptMinTrackSize.y = minimum.bottom - minimum.top;
            return 0;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            break;
    }
    return DefWindowProcW(hwnd, msg, wparam, lparam);
}

static std::wstring widen(const std::string& value) {
    if (value.empty()) {
        return {};
    }
    const int size = MultiByteToWideChar(CP_UTF8, 0, value.c_str(), -1, nullptr, 0);
    if (size <= 0) {
        return {};
    }
    std::wstring result(static_cast<std::size_t>(size), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, value.c_str(), -1, result.data(), size);
    result.resize(static_cast<std::size_t>(size - 1));
    return result;
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR command_line, int) {
    ImGui_ImplWin32_EnableDpiAwareness();

    Theme theme = loadTheme(app_paths::file("config/ui.json").string());

    POINT origin = {0, 0};
    HMONITOR monitor = MonitorFromPoint(origin, MONITOR_DEFAULTTOPRIMARY);
    const float dpi_scale = ImGui_ImplWin32_GetDpiScaleForMonitor(monitor);

    RECT work_area = {};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work_area, 0);
    const float work_width = static_cast<float>(work_area.right - work_area.left);
    const float work_height = static_cast<float>(work_area.bottom - work_area.top);

    float ui_scale = std::min({dpi_scale,
                               (work_width - 80.0f) / static_cast<float>(theme.app.design_width),
                               (work_height - 110.0f) / static_cast<float>(theme.app.design_height)});
    ui_scale = std::max(0.80f, ui_scale);

    const int client_width =
        std::max(900, static_cast<int>(static_cast<float>(theme.app.design_width) * ui_scale));
    const int client_height =
        std::max(560, static_cast<int>(static_cast<float>(theme.app.design_height) * ui_scale));
    g_min_client_width = static_cast<int>(static_cast<float>(theme.app.min_width) * ui_scale);
    g_min_client_height = static_cast<int>(static_cast<float>(theme.app.min_height) * ui_scale);

    WNDCLASSEXW window_class = {};
    window_class.cbSize = sizeof(window_class);
    window_class.style = CS_CLASSDC;
    window_class.lpfnWndProc = windowProc;
    window_class.hInstance = instance;
    window_class.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    window_class.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    window_class.lpszClassName = L"Cicada221BWindow";
    RegisterClassExW(&window_class);

    RECT frame = {0, 0, client_width, client_height};
    AdjustWindowRect(&frame, WS_OVERLAPPEDWINDOW, FALSE);
    const int window_width = frame.right - frame.left;
    const int window_height = frame.bottom - frame.top;
    const int window_x = work_area.left + (static_cast<int>(work_width) - window_width) / 2;
    const int window_y = work_area.top + (static_cast<int>(work_height) - window_height) / 2;

    const std::wstring title = widen(theme.app.title);
    HWND hwnd = CreateWindowW(window_class.lpszClassName, title.c_str(), WS_OVERLAPPEDWINDOW,
                              window_x, window_y, window_width, window_height, nullptr, nullptr,
                              instance, nullptr);
    if (!hwnd) {
        MessageBoxW(nullptr, L"Could not create the application window.", L"Cicada 221B",
                    MB_ICONERROR);
        return 1;
    }

    BOOL dark_title = TRUE;
    if (FAILED(DwmSetWindowAttribute(hwnd, 20, &dark_title, sizeof(dark_title)))) {
        DwmSetWindowAttribute(hwnd, 19, &dark_title, sizeof(dark_title));
    }

    if (!createDeviceD3D(hwnd)) {
        cleanupDeviceD3D();
        DestroyWindow(hwnd);
        UnregisterClassW(window_class.lpszClassName, instance);
        MessageBoxW(nullptr, L"Could not initialize Direct3D 11.", L"Cicada 221B", MB_ICONERROR);
        return 1;
    }

    ShowWindow(hwnd, SW_SHOWDEFAULT);
    UpdateWindow(hwnd);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr;
    ImGui::StyleColorsDark();
    applyThemeStyle(theme, ui_scale);

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_device, g_context);

    std::string arguments = command_line ? command_line : "";
    std::string start_page = "login";
    if (arguments.find("register") != std::string::npos ||
        arguments.find("signup") != std::string::npos) {
        start_page = "register";
    }

    App app;
    if (!app.initialize(g_device, g_context, ui_scale, std::move(theme), start_page)) {
        MessageBoxW(nullptr, L"Could not initialize the application.", L"Cicada 221B",
                    MB_ICONERROR);
    }

    bool done = false;
    while (!done) {
        MSG message = {};
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
            if (message.message == WM_QUIT) {
                done = true;
            }
        }
        if (done) {
            break;
        }

        if (g_swap_chain_occluded &&
            g_swap_chain->Present(0, DXGI_PRESENT_TEST) == DXGI_STATUS_OCCLUDED) {
            Sleep(10);
            continue;
        }
        g_swap_chain_occluded = false;

        if (g_resize_width != 0 && g_resize_height != 0) {
            cleanupRenderTarget();
            g_swap_chain->ResizeBuffers(0, g_resize_width, g_resize_height, DXGI_FORMAT_UNKNOWN, 0);
            g_resize_width = 0;
            g_resize_height = 0;
            createRenderTarget();
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        app.frame();

        ImGui::Render();
        const float clear_color[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        g_context->OMSetRenderTargets(1, &g_render_target, nullptr);
        g_context->ClearRenderTargetView(g_render_target, clear_color);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        const HRESULT present = g_swap_chain->Present(1, 0);
        g_swap_chain_occluded = present == DXGI_STATUS_OCCLUDED;
    }

    app.shutdown();
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    cleanupDeviceD3D();
    DestroyWindow(hwnd);
    UnregisterClassW(window_class.lpszClassName, instance);
    return 0;
}
