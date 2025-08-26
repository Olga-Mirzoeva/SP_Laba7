#include <windows.h>
#include <wingdi.h>
#include <tchar.h>

// ----------------------------
// Настройки шрифта и графики
// ----------------------------

// Цвет
const COLORREF blueColor = RGB(0, 0, 255);
const COLORREF greenColor = RGB(0, 255, 0);

// Параметры для фигур
const int R = 30;   // Радиус круга
const int A = 60;   // Сторона квадрата
const int lineThickness = 2; // Толщина линии

// Имя класса окна
TCHAR szClassName[] = _T("MyWindowClass");

// Глобальная переменная для хранения метафайла
HENHMETAFILE hMetafile = NULL;
int g_dpi = 96;

// ---------------------------------------------------------------------------
// Прототипы функций
// ---------------------------------------------------------------------------
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void RecordMetafile(HWND hwnd);
void PlayMetafile(HWND hwnd, HDC hdc);

// ---------------------------------------------------------------------------
// Точка входа в программу
// ---------------------------------------------------------------------------
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
    LPSTR lpCmdLine, int nCmdShow) {

    WNDCLASSEX wincl;
    wincl.hInstance = hInstance;
    wincl.lpszClassName = szClassName;
    wincl.lpfnWndProc = WndProc;
    wincl.style = CS_DBLCLKS;
    wincl.cbSize = sizeof(WNDCLASSEX);

    wincl.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wincl.hIconSm = LoadIcon(NULL, IDI_APPLICATION);
    wincl.hCursor = LoadCursor(NULL, IDC_ARROW);
    wincl.lpszMenuName = NULL;
    wincl.cbClsExtra = 0;
    wincl.cbWndExtra = 0;
    wincl.hbrBackground = (HBRUSH)COLOR_BACKGROUND;

    if (!RegisterClassEx(&wincl))
        return 0;

    HWND hwnd = CreateWindowEx(
        0,                  // Расширенный стиль окна
        szClassName,        // Имя класса
        _T("Программа вывода текста и графики"),
        WS_OVERLAPPEDWINDOW | CS_OWNDC | CS_VREDRAW | CS_HREDRAW, // Стиль окна
        CW_USEDEFAULT,      // Позиция X
        CW_USEDEFAULT,      // Позиция Y
        800,                // Ширина окна
        600,                // Высота окна
        NULL,                // Родительское окно
        NULL,               // Меню
        hInstance,          // Идентификатор приложения
        NULL                // Дополнительные параметры
    );

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}

// ---------------------------------------------------------------------------
// Функция записи метафайла (создаёт EMF-файл output.emf)
// ---------------------------------------------------------------------------
void RecordMetafile(HWND hwnd) {
    // Получаем контекст окна
    HDC hdcWindow = GetDC(hwnd);

    // Создаём контекст для метафайла
    HDC hdcMeta = CreateEnhMetaFile(hdcWindow, _T("output.emf"), NULL, NULL);
    if (hdcMeta) {
        // ------------------------------------------------
        // 1) Рисуем текст "Мирзоева Ольга Юрьевна"
        // ------------------------------------------------

        // Создаём шрифт: Times New Roman, 28 pt, жирный, зеленый цвет
        LOGFONT lf = { 0 };
        lf.lfHeight = -MulDiv(28, g_dpi, 72); //Высота шрифта
        lf.lfWeight = FW_BOLD; // Жирный стиль
        lstrcpy(lf.lfFaceName, TEXT("Times New Roman")); // Название шрифта
        HFONT hFont = CreateFontIndirect(&lf);

        if (hFont) {
        HFONT hOldFont = (HFONT)SelectObject(hdcMeta, hFont);

        // Настройка параметров текста
        SetTextColor(hdcMeta, greenColor);
        SetBkMode(hdcMeta, TRANSPARENT);

        // Получение размеров клиентской области
            RECT rect;
        GetClientRect(hwnd, &rect);

        // Вывод текста по центру окна
        DrawTextW(
            hdcMeta,
            TEXT("Мирзоева Ольга Юрьевна"),
            -1,
            &rect,
            DT_CENTER | DT_VCENTER | DT_SINGLELINE
        );

        // Восстановление старого шрифта и удаление созданного
        SelectObject(hdcMeta, hOldFont);
        DeleteObject(hFont);
        }

        // ------------------------------------------------
        // 2) Рисуем фигуру: квадрат + половина круга
        // ------------------------------------------------

        // Перо (Pen) для обводки: синий цвет, толщина 2
        HPEN hPen = CreatePen(PS_SOLID, lineThickness, blueColor);
        HPEN hOldPen = (HPEN)SelectObject(hdcMeta, hPen);

        // Кисть (Brush) для квадрата: зелёный цвет + штриховка
        HBRUSH hBrushSquare = CreateHatchBrush(HS_DIAGCROSS, greenColor);
        HBRUSH hOldBrush = (HBRUSH)SelectObject(hdcMeta, hBrushSquare);

        // Координаты для квадрата 60×60
        int rectLeft = 200;
        int rectTop = 200;
        Rectangle(hdcMeta, rectLeft, rectTop, rectLeft + A, rectTop + A);

        // Для круга используем полупрозрачную (или "пустую") кисть,
        // чтобы не было заливки — только обводка красным
        HBRUSH hBrushCircle = CreateHatchBrush(HS_HORIZONTAL, greenColor);
        SelectObject(hdcMeta, hBrushCircle);

        // Радиус = 30, значит диаметр = 60
        // Пусть нижняя часть круга касается верхней стороны квадрата (y = 200)
        // Тогда верхняя граница круга будет y = 200 - R = 170
        // По горизонтали центрируем относительно квадрата
        int circleCenterX = rectLeft + A / 2; // середина квадрата по X =230
        int circleLeft = circleCenterX - R;   // x = 230 - 30 = 200
        int circleTop = rectTop - R;     // y = 200 - 30 = 170
        Pie(hdcMeta, circleLeft, circleTop, circleLeft + 2 * R, circleTop + 2 * R, 260, 200, 200, 200);

        // ------------------------------------------------
        // Освобождаем ресурсы
        // ------------------------------------------------
        SelectObject(hdcMeta, hOldBrush);
        DeleteObject(hBrushSquare);
        // hBrushCircle - stock-объект, не удаляем

        SelectObject(hdcMeta, hOldPen);
        DeleteObject(hPen);

        /*SelectObject(hdcMeta, hOldFont);
        DeleteObject(hFont);*/

        // Завершаем запись метафайла
        hMetafile = CloseEnhMetaFile(hdcMeta);
    }

    ReleaseDC(hwnd, hdcWindow);
}

// ---------------------------------------------------------------------------
// Функция воспроизведения метафайла
// ---------------------------------------------------------------------------
void PlayMetafile(HWND hwnd, HDC hdc) {
    if (hMetafile) {
        RECT rect = {50, 50, 550, 150}; //чтоб не растягивало рисунок на всю клиентскую область окна
        //GetClientRect(hwnd, &rect);

        // Метафайл будет растянут на всю клиентскую область окна
        PlayEnhMetaFile(hdc, hMetafile, &rect);
    }
}

// ---------------------------------------------------------------------------
// Оконная процедура
// ---------------------------------------------------------------------------
LRESULT CALLBACK WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
    case WM_CREATE:
        // При создании окна — сразу записываем метафайл
        RecordMetafile(hwnd);
        break;

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        // Воспроизводим (проигрываем) записанный метафайл
        PlayMetafile(hwnd, hdc);
        EndPaint(hwnd, &ps);
    }
    break;

    case WM_DESTROY:
        // Освобождаем метафайл при закрытии окна
        if (hMetafile) {
            DeleteEnhMetaFile(hMetafile);
            hMetafile = NULL;
        }
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hwnd, message, wParam, lParam);
    }
    return 0;
}