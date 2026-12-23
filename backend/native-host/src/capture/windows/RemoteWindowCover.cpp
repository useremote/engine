// SPDX-License-Identifier: GPL-3.0-or-later
#include "RemoteWindowCover.h"
#include "RemoteWindowRegion.h"
#include "../../input/windows/WinSyntheticPointer.h"

#include <DirectXPackedVector.h>
#include <dwmapi.h>
#include <cmath>
#include <cstring>

namespace mw::native::capture {
namespace {

constexpr int kLabelWidth = 176;
constexpr int kLabelHeight = 28;
constexpr uint8_t kBackground = 28;

struct WindowList
{
    DWORD process;
    std::vector<DesktopRect> rects;
};

BOOL CALLBACK collectProtectedWindow(HWND window, LPARAM data)
{
    auto& list = *reinterpret_cast<WindowList*>(data);
    if (!belongsToProtectedProcess(window, list.process) || !IsWindowVisible(window) || IsIconic(window))
        return TRUE;
    DWORD cloaked = 0;
    if (SUCCEEDED(DwmGetWindowAttribute(window, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) && cloaked)
        return TRUE;
    RECT rect{};
    if (FAILED(DwmGetWindowAttribute(window, DWMWA_EXTENDED_FRAME_BOUNDS, &rect, sizeof(rect))) &&
        !GetWindowRect(window, &rect)) return TRUE;
    list.rects.push_back({rect.left, rect.top, rect.right, rect.bottom});
    return TRUE;
}

float linearSrgb(uint8_t value)
{
    const float srgb = value / 255.f;
    return srgb <= 0.04045f ? srgb / 12.92f : std::pow((srgb + 0.055f) / 1.055f, 2.4f);
}

} // namespace

bool belongsToProtectedProcess(HWND window, DWORD process)
{
    if (!window || !process) return false;
    const HWND root = GetAncestor(window, GA_ROOT);
    DWORD owner = 0;
    GetWindowThreadProcessId(root, &owner);
    return owner == process;
}

std::vector<DesktopRect> protectedWindows(DWORD process)
{
    if (!process) return {};
    const input::ScopedPerMonitorDpi dpi;
    WindowList list{process, {}};
    EnumWindows(collectProtectedWindow, reinterpret_cast<LPARAM>(&list));
    return std::move(list.rects);
}

DesktopRect physicalMonitorRect(HMONITOR monitor)
{
    const input::ScopedPerMonitorDpi dpi;
    MONITORINFO info{};
    info.cbSize = sizeof(info);
    if (!monitor || !GetMonitorInfoW(monitor, &info)) return {};
    const auto& rect = info.rcMonitor;
    return {rect.left, rect.top, rect.right, rect.bottom};
}

bool RemoteWindowCover::prepare(IWindowsCapture& capture, const D3D11_TEXTURE2D_DESC& source,
                                std::string& error)
{
    if (m_Texture && m_Description.Width == source.Width && m_Description.Height == source.Height &&
        m_Description.Format == source.Format &&
        static_cast<ID3D11DeviceContext*>(m_Context.Get()) == capture.context()) return true;

    m_View.Reset();
    m_Texture.Reset();
    m_Context.Reset();
    m_Description = source;
    m_Description.Usage = D3D11_USAGE_DEFAULT;
    m_Description.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    m_Description.CPUAccessFlags = 0;
    m_Description.MiscFlags = 0;
    if (FAILED(capture.context()->QueryInterface(IID_PPV_ARGS(&m_Context))) ||
        FAILED(capture.device()->CreateTexture2D(&m_Description, nullptr, &m_Texture)) ||
        FAILED(capture.device()->CreateRenderTargetView(m_Texture.Get(), nullptr, &m_View))) {
        error = "could not create the capture cover";
        return false;
    }
    return true;
}

bool RemoteWindowCover::prepareLabel(DXGI_FORMAT format, int turn)
{
    if (m_LabelFormat == format && m_LabelTurn == turn) return true;
    const HDC dc = CreateCompatibleDC(nullptr);
    if (!dc) return false;
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = kLabelWidth;
    info.bmiHeader.biHeight = -kLabelHeight;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    void* bitmapPixels = nullptr;
    const HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bitmapPixels, nullptr, 0);
    if (!bitmap) {
        DeleteDC(dc);
        return false;
    }
    const auto previous = SelectObject(dc, bitmap);
    const HFONT font = CreateFontW(-18, 0, 0, 0, FW_MEDIUM, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                   OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                                   DEFAULT_PITCH, L"Segoe UI");
    if (font) SelectObject(dc, font);
    SetTextColor(dc, RGB(238, 238, 238));
    SetBkMode(dc, TRANSPARENT);
    RECT label{0, 0, kLabelWidth, kLabelHeight};
    std::memset(bitmapPixels, kBackground, kLabelWidth * kLabelHeight * 4);
    const bool drawn = DrawTextW(dc, L"Hidden during stream", -1, &label,
                                 DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX) != 0;
    GdiFlush();
    const auto* pixels = static_cast<const uint8_t*>(bitmapPixels);
    const bool hdr = format == DXGI_FORMAT_R16G16B16A16_FLOAT;
    const int stride = hdr ? 8 : 4;
    m_Label.resize(kLabelWidth * kLabelHeight * stride);
    for (int y = 0; y < kLabelHeight; ++y) {
        for (int x = 0; x < kLabelWidth; ++x) {
            int tx, ty;
            panelTexel(x, y, kLabelWidth, kLabelHeight, turn, tx, ty);
            uint8_t* out = m_Label.data() + (ty * ((turn & 1) ? kLabelHeight : kLabelWidth) + tx) * stride;
            const auto grey = pixels[(y * kLabelWidth + x) * 4];
            if (hdr) {
                using DirectX::PackedVector::XMConvertFloatToHalf;
                const auto channel = XMConvertFloatToHalf(linearSrgb(grey));
                const uint16_t rgba[] = {channel, channel, channel, XMConvertFloatToHalf(1.f)};
                std::memcpy(out, rgba, sizeof(rgba));
            } else {
                out[0] = out[1] = out[2] = grey;
                out[3] = 255;
            }
        }
    }
    SelectObject(dc, previous);
    DeleteDC(dc);
    if (font) DeleteObject(font);
    DeleteObject(bitmap);
    if (!drawn) return false;
    m_LabelFormat = format;
    m_LabelTurn = turn;
    return true;
}

bool RemoteWindowCover::apply(DWORD process, IWindowsCapture& capture, ID3D11Texture2D*& output,
                              std::string& error)
{
    if (!process) return true;
    auto windows = protectedWindows(process);
    if (windows.empty()) return true;
    const DesktopRect display = physicalMonitorRect(capture.monitor());
    if (!display.valid()) {
        error = "could not locate the capture cover in physical pixels";
        return false;
    }
    return paint(capture, display, std::move(windows), output, error);
}

bool RemoteWindowCover::paint(IWindowsCapture& capture, const DesktopRect& display,
                              std::vector<DesktopRect> windows, ID3D11Texture2D*& output,
                              std::string& error)
{
    for (auto& rect : windows) rect = intersect(rect, display);
    windows.erase(std::remove_if(windows.begin(), windows.end(),
                                [](const DesktopRect& rect) { return !rect.valid(); }), windows.end());
    if (windows.empty()) return true;

    D3D11_TEXTURE2D_DESC source{};
    output->GetDesc(&source);
    const int turn = capture.turn();
    if (source.Width != UINT((turn & 1) ? display.height() : display.width()) ||
        source.Height != UINT((turn & 1) ? display.width() : display.height())) {
        error = "capture cover coordinates do not match the texture";
        return false;
    }
    if (!prepare(capture, source, error)) return false;
    if (!prepareLabel(source.Format, turn)) {
        error = "could not draw the capture cover label";
        return false;
    }
    m_Context->CopyResource(m_Texture.Get(), output);
    const bool hdr = source.Format == DXGI_FORMAT_R16G16B16A16_FLOAT;
    const float grey = hdr ? linearSrgb(kBackground) : kBackground / 255.f;
    const float fill[] = {grey, grey, grey, 1.f};
    // EnumWindows walks front to back, so the front window's cover and label go on last.
    for (auto it = windows.rbegin(); it != windows.rend(); ++it) {
        const auto rect = textureRegion(*it, display, turn);
        const D3D11_RECT area{rect.left, rect.top, rect.right, rect.bottom};
        m_Context->ClearView(m_View.Get(), fill, &area, 1);
        if (it->width() < kLabelWidth || it->height() < kLabelHeight) continue;
        const int left = it->left + (it->width() - kLabelWidth) / 2;
        const int top = it->top + (it->height() - kLabelHeight) / 2;
        const auto label = textureRegion({left, top, left + kLabelWidth, top + kLabelHeight}, display, turn);
        const D3D11_BOX box{UINT(label.left), UINT(label.top), 0,
                            UINT(label.right), UINT(label.bottom), 1};
        m_Context->UpdateSubresource(m_Texture.Get(), 0, &box, m_Label.data(),
                                     label.width() * (hdr ? 8 : 4), 0);
    }
    output = m_Texture.Get();
    return true;
}

} // namespace mw::native::capture
