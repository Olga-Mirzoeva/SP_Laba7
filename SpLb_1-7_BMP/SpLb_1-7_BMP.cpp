#include <windows.h>
#include <stdio.h>
#include "resource.h"

LRESULT CALLBACK ChildWndProc(HWND, UINT, WPARAM, LPARAM);

// Регистрация класса дочернего окна
void RegisterChildClass(HINSTANCE hInstance) {
    WNDCLASSEX wc = { 0 };
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = ChildWndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"ChildWindowClass";
    RegisterClassEx(&wc);
}

// Процедура дочернего окна
LRESULT CALLBACK ChildWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        SetWindowLongPtr(hWnd, GWLP_USERDATA, 0);
        break;

    case WM_SETBITMAP: {
        HBITMAP hOld = (HBITMAP)GetWindowLongPtr(hWnd, GWLP_USERDATA);
        if (hOld) DeleteObject(hOld);
        SetWindowLongPtr(hWnd, GWLP_USERDATA, (LONG_PTR)wParam);
        InvalidateRect(hWnd, NULL, TRUE);
        return 0;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        HBITMAP hBitmap = (HBITMAP)GetWindowLongPtr(hWnd, GWLP_USERDATA);

        if (hBitmap) {
            HDC hMemDC = CreateCompatibleDC(hdc);
            SelectObject(hMemDC, hBitmap);

            BITMAP bm;
            GetObject(hBitmap, sizeof(BITMAP), &bm);

            RECT rc;
            GetClientRect(hWnd, &rc); // Получаем текущие размеры окна

            // Вычисляем соотношение сторон
            float imageRatio = (float)bm.bmWidth / bm.bmHeight;
            float windowRatio = (float)rc.right / rc.bottom;

            int destWidth, destHeight;

            if (windowRatio > imageRatio) {
                // Окно шире, чем изображение → подгоняем по высоте
                destHeight = rc.bottom;
                destWidth = (int)(destHeight * imageRatio);
            }
            else {
                // Окно уже → подгоняем по ширине
                destWidth = rc.right;
                destHeight = (int)(destWidth / imageRatio);
            }

            // Центрируем изображение
            int x = (rc.right - destWidth) / 2;
            int y = (rc.bottom - destHeight) / 2;

            StretchBlt(hdc, x, y, destWidth, destHeight,
                hMemDC, 0, 0, bm.bmWidth, bm.bmHeight, SRCCOPY);

            DeleteDC(hMemDC);
        }
        EndPaint(hWnd, &ps);
        return 0;
    }

    case WM_DESTROY: {
        HBITMAP hBitmap = (HBITMAP)GetWindowLongPtr(hWnd, GWLP_USERDATA);
        if (hBitmap) DeleteObject(hBitmap);
        break;
    }

    default:
        return DefWindowProc(hWnd, msg, wParam, lParam);
    }
    return 0;
}

// Процедура главного окна
LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        CreateWindowW(L"BUTTON", L"Load Image",
            WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
            10, 10, 100, 30, hWnd, (HMENU)IDC_LOAD_BUTTON,
            ((LPCREATESTRUCT)lParam)->hInstance, NULL);

        CreateWindowW(L"ChildWindowClass", NULL,
            WS_CHILD | WS_VISIBLE | WS_BORDER,
            0, 50, 800, 500, hWnd, (HMENU)IDC_IMAGE_VIEW,
            ((LPCREATESTRUCT)lParam)->hInstance, NULL);

        // Загрузка изображения из ресурсов
        HBITMAP hBmp = LoadBitmap(
            ((LPCREATESTRUCT)lParam)->hInstance,
            MAKEINTRESOURCE(IDB_IMAGE)
        );
        if (hBmp) {
            SendDlgItemMessage(hWnd, IDC_IMAGE_VIEW,
                WM_SETBITMAP, (WPARAM)hBmp, 0);
        }
        break;
    }

    case WM_COMMAND: {
        if (LOWORD(wParam) == IDC_LOAD_BUTTON) {
            OPENFILENAMEW ofn = { 0 };
            wchar_t szFile[MAX_PATH] = { 0 };

            ofn.lStructSize = sizeof(OPENFILENAMEW);
            ofn.hwndOwner = hWnd;
            ofn.lpstrFile = szFile;
            ofn.nMaxFile = MAX_PATH;
            ofn.lpstrFilter = L"Images (*.bmp)\0*.bmp\0All Files\0*.*\0";
            ofn.nFilterIndex = 1;
            ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

            if (GetOpenFileNameW(&ofn)) {
                HBITMAP hBmp = (HBITMAP)LoadImageW(
                    NULL,
                    szFile,
                    IMAGE_BITMAP,
                    0,
                    0,
                    LR_LOADFROMFILE | LR_CREATEDIBSECTION
                );

                if (!hBmp) {
                    DWORD dwError = GetLastError();
                    wchar_t errMsg[256];

                    // Безопасное форматирование
                    swprintf_s(
                        errMsg,
                        _countof(errMsg),
                        L"Error 0x%08X: Failed to load image",
                        dwError
                    );

                    MessageBoxW(hWnd, errMsg, L"Error", MB_ICONERROR);
                    break;
                }

                SendDlgItemMessageW(hWnd, IDC_IMAGE_VIEW, WM_SETBITMAP, (WPARAM)hBmp, 0);
            }
        }
        break;
    }

    case WM_SIZE: {
        HWND hChild = GetDlgItem(hWnd, IDC_IMAGE_VIEW);
        if (hChild) {
            RECT rc;
            GetClientRect(hWnd, &rc);
            SetWindowPos(hChild, NULL, 0, 50,
                rc.right, rc.bottom - 50, SWP_NOZORDER);
        }
        break;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProcW(hWnd, msg, wParam, lParam);
    }
    return 0;
}

// Точка входа
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
    LPSTR lpCmdLine, int nCmdShow) {
    RegisterChildClass(hInstance);

    WNDCLASSEXW wc = { 0 };
    wc.cbSize = sizeof(WNDCLASSEXW);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = L"MainWindowClass";
    RegisterClassExW(&wc);

    HWND hWnd = CreateWindowExW(0, L"MainWindowClass", L"Image Viewer",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT,
        800, 600, NULL, NULL, hInstance, NULL);

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}