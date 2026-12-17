// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "IWindowsCapture.h"
#include <d3d11_1.h>
#include <wrl/client.h>

namespace mw::native::capture {

bool belongsToProtectedProcess(HWND window, DWORD process);
std::vector<DesktopRect> protectedWindows(DWORD process);
DesktopRect physicalMonitorRect(HMONITOR monitor);

class RemoteWindowCover
{
public:
    // On success output is either the borrowed source or the owned, masked copy.
    bool apply(DWORD process, IWindowsCapture& capture, ID3D11Texture2D*& output,
               std::string& error);
    bool paint(IWindowsCapture& capture, const DesktopRect& display, std::vector<DesktopRect> windows,
               ID3D11Texture2D*& output, std::string& error);

private:
    bool prepare(IWindowsCapture& capture, const D3D11_TEXTURE2D_DESC& source, std::string& error);
    bool prepareLabel(DXGI_FORMAT format, int turn);

    Microsoft::WRL::ComPtr<ID3D11DeviceContext1> m_Context;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> m_Texture;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> m_View;
    D3D11_TEXTURE2D_DESC m_Description{};
    int m_LabelTurn = -1;
    DXGI_FORMAT m_LabelFormat = DXGI_FORMAT_UNKNOWN;
    std::vector<uint8_t> m_Label;
};

} // namespace mw::native::capture
