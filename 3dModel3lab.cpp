// 3dModel3lab.cpp
#include "framework.h"
#include "3dModel3lab.h"

#include <vector>
#include <algorithm>
#include <cmath>
#include <cwchar>

#define MAX_LOADSTRING 100
#define MODE_COUNT 6

HINSTANCE hInst;
WCHAR szTitle[MAX_LOADSTRING];
WCHAR szWindowClass[MAX_LOADSTRING];

HBITMAP hOriginal = NULL;
HBITMAP hProcessed = NULL;
HBITMAP hContrasted = NULL;

int width = 0;
int height = 0;

int currentMode = 1;
int lowThreshold = 50;
int highThreshold = 200;

HBITMAP g_modeImages[10] = { NULL };

ATOM MyRegisterClass(HINSTANCE hInstance);
BOOL InitInstance(HINSTANCE, int);
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

void LoadDefaultImage(HWND hWnd);
void CreateDerivedImages(HWND hWnd);
void ApplyContrastStretching(HWND hWnd, int low, int high);
void SetMode(HWND hWnd, int mode);

void DrawAllImagesAndHistograms(HWND hWnd, HDC hdc, RECT clientRect);
void DrawHistogram(HDC hdc, RECT rect, HBITMAP hBmp, int mode);

int GetIntensityForHistogram(COLORREF c, int mode);
void CleanupDerivedImages();

int APIENTRY wWinMain(
    _In_ HINSTANCE hInstance,
    _In_opt_ HINSTANCE hPrevInstance,
    _In_ LPWSTR lpCmdLine,
    _In_ int nCmdShow)
{
    wcscpy_s(szTitle, L"Анализ изображений - Лабораторная работа");
    wcscpy_s(szWindowClass, L"ImageAnalysisClass");

    MyRegisterClass(hInstance);

    if (!InitInstance(hInstance, nCmdShow))
        return FALSE;

    MSG msg;

    while (GetMessage(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}

ATOM MyRegisterClass(HINSTANCE hInstance)
{
    WNDCLASSEXW wcex = {};

    wcex.cbSize = sizeof(WNDCLASSEXW);
    wcex.lpfnWndProc = WndProc;
    wcex.hInstance = hInstance;
    wcex.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszClassName = szWindowClass;
    wcex.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wcex.hIconSm = LoadIcon(nullptr, IDI_APPLICATION);

    return RegisterClassExW(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow)
{
    hInst = hInstance;

    HWND hWnd = CreateWindowW(
        szWindowClass,
        szTitle,
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        0,
        1400,
        950,
        nullptr,
        nullptr,
        hInstance,
        nullptr);

    if (!hWnd)
        return FALSE;

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    LoadDefaultImage(hWnd);

    return TRUE;
}

void LoadDefaultImage(HWND hWnd)
{
    WCHAR fullPath[MAX_PATH];

    GetModuleFileName(NULL, fullPath, MAX_PATH);

    WCHAR* lastSlash = wcsrchr(fullPath, L'\\');

    if (lastSlash)
        *(lastSlash + 1) = L'\0';

    wcscat_s(fullPath, L"road_with_bushes.bmp");

    hOriginal = (HBITMAP)LoadImage(
        NULL,
        fullPath,
        IMAGE_BITMAP,
        0,
        0,
        LR_LOADFROMFILE);

    if (!hOriginal) {
        hOriginal = (HBITMAP)LoadImage(
            NULL,
            L"road_with_bushes.bmp",
            IMAGE_BITMAP,
            0,
            0,
            LR_LOADFROMFILE);
    }

    if (!hOriginal) {
        MessageBox(
            hWnd,
            L"Ошибка: не удалось загрузить road_with_bushes.bmp.\n\n"
            L"Убедитесь, что файл находится в папке с программой.",
            L"Критическая ошибка",
            MB_OK | MB_ICONERROR);

        DestroyWindow(hWnd);
        return;
    }

    BITMAP bm;
    GetObject(hOriginal, sizeof(BITMAP), &bm);

    width = bm.bmWidth;
    height = bm.bmHeight;

    g_modeImages[0] = hOriginal;

    CreateDerivedImages(hWnd);
    SetMode(hWnd, 1);

    InvalidateRect(hWnd, NULL, TRUE);
}

void CleanupDerivedImages()
{
    for (int i = 1; i < 10; i++) {
        if (g_modeImages[i]) {
            DeleteObject(g_modeImages[i]);
            g_modeImages[i] = NULL;
        }
    }

    hContrasted = NULL;
}

int GetIntensityForHistogram(COLORREF c, int mode)
{
    int r = GetRValue(c);
    int g = GetGValue(c);
    int b = GetBValue(c);

    switch (mode) {
    case 0:
        return (r + g + b) / 3;

    case 1:
        return r;

    case 2:
        return r;

    case 3:
        return g;

    case 4:
        return b;

    case 5:
        return r;

    default:
        return (r + g + b) / 3;
    }
}

void CreateDerivedImages(HWND hWnd)
{
    if (!hOriginal)
        return;

    CleanupDerivedImages();

    g_modeImages[0] = hOriginal;

    HDC screenDC = GetDC(hWnd);
    HDC srcDC = CreateCompatibleDC(screenDC);
    HDC dstDC = CreateCompatibleDC(screenDC);

    HBITMAP oldSrc = (HBITMAP)SelectObject(srcDC, hOriginal);

    HBITMAP oldDst = NULL;


    g_modeImages[1] = CreateCompatibleBitmap(screenDC, width, height);
    oldDst = (HBITMAP)SelectObject(dstDC, g_modeImages[1]);

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            COLORREF c = GetPixel(srcDC, x, y);

            int gray = (GetRValue(c) + GetGValue(c) + GetBValue(c)) / 3;

            SetPixel(dstDC, x, y, RGB(gray, gray, gray));
        }
    }


    SelectObject(dstDC, oldDst);

    g_modeImages[2] = CreateCompatibleBitmap(screenDC, width, height);
    oldDst = (HBITMAP)SelectObject(dstDC, g_modeImages[2]);

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            COLORREF c = GetPixel(srcDC, x, y);

            int r = GetRValue(c);

            SetPixel(dstDC, x, y, RGB(r, r, r));
        }
    }


    SelectObject(dstDC, oldDst);

    g_modeImages[3] = CreateCompatibleBitmap(screenDC, width, height);
    oldDst = (HBITMAP)SelectObject(dstDC, g_modeImages[3]);

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            COLORREF c = GetPixel(srcDC, x, y);

            int g = GetGValue(c);

            SetPixel(dstDC, x, y, RGB(g, g, g));
        }
    }


    SelectObject(dstDC, oldDst);

    g_modeImages[4] = CreateCompatibleBitmap(screenDC, width, height);
    oldDst = (HBITMAP)SelectObject(dstDC, g_modeImages[4]);

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            COLORREF c = GetPixel(srcDC, x, y);

            int b = GetBValue(c);

            SetPixel(dstDC, x, y, RGB(b, b, b));
        }
    }

    SelectObject(srcDC, oldSrc);
    SelectObject(dstDC, oldDst);

    DeleteDC(srcDC);
    DeleteDC(dstDC);
    ReleaseDC(hWnd, screenDC);

    ApplyContrastStretching(hWnd, lowThreshold, highThreshold);
}

void ApplyContrastStretching(HWND hWnd, int low, int high)
{
    if (!g_modeImages[1])
        return;

    if (high <= low)
        return;

    if (g_modeImages[5]) {
        DeleteObject(g_modeImages[5]);
        g_modeImages[5] = NULL;
        hContrasted = NULL;
    }

    HDC screenDC = GetDC(hWnd);
    HDC srcDC = CreateCompatibleDC(screenDC);
    HDC dstDC = CreateCompatibleDC(screenDC);

    hContrasted = CreateCompatibleBitmap(screenDC, width, height);
    g_modeImages[5] = hContrasted;

    HBITMAP oldSrc = (HBITMAP)SelectObject(srcDC, g_modeImages[1]);
    HBITMAP oldDst = (HBITMAP)SelectObject(dstDC, hContrasted);

    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            COLORREF c = GetPixel(srcDC, x, y);

            int intensity = GetRValue(c);
            int newIntensity = 0;

            if (intensity <= low) {
                newIntensity = 0;
            }
            else if (intensity >= high) {
                newIntensity = 255;
            }
            else {
                newIntensity = (intensity - low) * 255 / (high - low);
            }

            if (newIntensity < 0)
                newIntensity = 0;

            if (newIntensity > 255)
                newIntensity = 255;

            SetPixel(dstDC, x, y, RGB(newIntensity, newIntensity, newIntensity));
        }
    }

    SelectObject(srcDC, oldSrc);
    SelectObject(dstDC, oldDst);

    DeleteDC(srcDC);
    DeleteDC(dstDC);
    ReleaseDC(hWnd, screenDC);
}

void SetMode(HWND hWnd, int mode)
{
    if (mode < 0 || mode >= MODE_COUNT)
        return;

    currentMode = mode;

    if (hProcessed && hProcessed != hOriginal) {
        DeleteObject(hProcessed);
        hProcessed = NULL;
    }

    if (!g_modeImages[mode])
        return;

    HDC screenDC = GetDC(hWnd);
    HDC srcDC = CreateCompatibleDC(screenDC);
    HDC dstDC = CreateCompatibleDC(screenDC);

    hProcessed = CreateCompatibleBitmap(screenDC, width, height);

    HBITMAP oldSrc = (HBITMAP)SelectObject(srcDC, g_modeImages[mode]);
    HBITMAP oldDst = (HBITMAP)SelectObject(dstDC, hProcessed);

    BitBlt(dstDC, 0, 0, width, height, srcDC, 0, 0, SRCCOPY);

    SelectObject(srcDC, oldSrc);
    SelectObject(dstDC, oldDst);

    DeleteDC(srcDC);
    DeleteDC(dstDC);
    ReleaseDC(hWnd, screenDC);

    InvalidateRect(hWnd, NULL, TRUE);
}

void DrawHistogram(HDC hdc, RECT rect, HBITMAP hBmp, int mode)
{
    if (!hBmp)
        return;

    int counts[256] = { 0 };

    HDC memDC = CreateCompatibleDC(hdc);
    HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, hBmp);


    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            COLORREF c = GetPixel(memDC, x, y);

            int intensity = GetIntensityForHistogram(c, mode);

            if (intensity < 0)
                intensity = 0;

            if (intensity > 255)
                intensity = 255;

            counts[intensity]++;
        }
    }

    SelectObject(memDC, oldBmp);
    DeleteDC(memDC);

    int maxCount = 0;

    for (int i = 0; i < 256; i++) {
        if (counts[i] > maxCount)
            maxCount = counts[i];
    }

    if (maxCount <= 0)
        maxCount = 1;


    HBRUSH bgBrush = CreateSolidBrush(RGB(245, 245, 245));
    FillRect(hdc, &rect, bgBrush);
    DeleteObject(bgBrush);


    HPEN borderPen = CreatePen(PS_SOLID, 1, RGB(0, 0, 0));
    HPEN oldPen = (HPEN)SelectObject(hdc, borderPen);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));

    Rectangle(hdc, rect.left, rect.top, rect.right, rect.bottom);

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(borderPen);


    RECT plotRect;

    plotRect.left = rect.left + 38;
    plotRect.top = rect.top + 12;
    plotRect.right = rect.right - 12;
    plotRect.bottom = rect.bottom - 30;

    int plotW = plotRect.right - plotRect.left;
    int plotH = plotRect.bottom - plotRect.top;

    if (plotW <= 0 || plotH <= 0)
        return;


    HPEN plotPen = CreatePen(PS_SOLID, 1, RGB(120, 120, 120));
    oldPen = (HPEN)SelectObject(hdc, plotPen);

    Rectangle(hdc, plotRect.left, plotRect.top, plotRect.right, plotRect.bottom);

    SelectObject(hdc, oldPen);
    DeleteObject(plotPen);

  
    HPEN gridPen = CreatePen(PS_SOLID, 1, RGB(210, 210, 210));
    oldPen = (HPEN)SelectObject(hdc, gridPen);

    for (int i = 0; i <= 255; i += 32) {
        int x = plotRect.left + i * plotW / 255;

        MoveToEx(hdc, x, plotRect.top, NULL);
        LineTo(hdc, x, plotRect.bottom);
    }

    for (int i = 0; i <= 4; i++) {
        int y = plotRect.bottom - i * plotH / 4;

        MoveToEx(hdc, plotRect.left, y, NULL);
        LineTo(hdc, plotRect.right, y);
    }

    SelectObject(hdc, oldPen);
    DeleteObject(gridPen);


    COLORREF histColor = RGB(0, 0, 255);

    switch (mode) {
    case 2:
        histColor = RGB(255, 0, 0);
        break;

    case 3:
        histColor = RGB(0, 180, 0);
        break;

    case 4:
        histColor = RGB(0, 0, 255);
        break;

    case 5:
        histColor = RGB(255, 0, 0);
        break;

    default:
        histColor = RGB(70, 70, 70);
        break;
    }

    HBRUSH histBrush = CreateSolidBrush(histColor);


    double logMax = std::log((double)maxCount + 1.0);

    for (int i = 0; i < 256; i++) {
        if (counts[i] <= 0)
            continue;

        double logValue = std::log((double)counts[i] + 1.0);

        int barHeight = (int)(logValue * plotH / logMax + 0.5);

        if (barHeight < 1)
            barHeight = 1;

        if (barHeight > plotH)
            barHeight = plotH;

        int x1 = plotRect.left + i * plotW / 256;
        int x2 = plotRect.left + (i + 1) * plotW / 256;

        if (x2 <= x1)
            x2 = x1 + 1;

        RECT barRect;

        barRect.left = x1;
        barRect.right = x2;
        barRect.bottom = plotRect.bottom;
        barRect.top = plotRect.bottom - barHeight;

        FillRect(hdc, &barRect, histBrush);
    }

    DeleteObject(histBrush);

  
    SetBkMode(hdc, TRANSPARENT);

    WCHAR label[16];

    for (int i = 0; i <= 255; i += 64) {
        int x = plotRect.left + i * plotW / 255;

        swprintf_s(label, L"%d", i);
        TextOut(hdc, x - 8, plotRect.bottom + 5, label, (int)wcslen(label));
    }

    TextOut(hdc, rect.left + 5, plotRect.top + plotH / 2 - 8, L"Кол-во", 7);
    TextOut(hdc, plotRect.left + plotW / 2 - 35, rect.bottom - 18, L"Яркость", 8);

  
    if (mode == 5) {
        HPEN redPen = CreatePen(PS_SOLID, 2, RGB(255, 0, 0));
        oldPen = (HPEN)SelectObject(hdc, redPen);

        int xLow = plotRect.left + lowThreshold * plotW / 255;
        int xHigh = plotRect.left + highThreshold * plotW / 255;

        MoveToEx(hdc, xLow, plotRect.top, NULL);
        LineTo(hdc, xLow, plotRect.bottom);

        MoveToEx(hdc, xHigh, plotRect.top, NULL);
        LineTo(hdc, xHigh, plotRect.bottom);

        TextOut(hdc, xLow - 10, plotRect.top + 4, L"n", 1);
        TextOut(hdc, xHigh + 5, plotRect.top + 4, L"c", 1);

        SelectObject(hdc, oldPen);
        DeleteObject(redPen);
    }
}

void DrawAllImagesAndHistograms(HWND hWnd, HDC hdc, RECT clientRect)
{
    if (!hOriginal) {
        TextOut(hdc, 10, 10, L"Изображение не загружено", 23);
        return;
    }

    const WCHAR* labels[MODE_COUNT] = {
        L"Оригинальное изображение",
        L"Grayscale",
        L"R компонент",
        L"G компонент",
        L"B компонент",
        L"Контрастирование"
    };

    int cols = 3;
    int rows = 2;

    int margin = 10;
    int bottomReserve = 40;

    int usableWidth = clientRect.right - clientRect.left;
    int usableHeight = clientRect.bottom - clientRect.top - bottomReserve;

    int cellW = (usableWidth - (cols + 1) * margin) / cols;
    int cellH = (usableHeight - (rows + 1) * margin) / rows;

    for (int mode = 0; mode < MODE_COUNT; mode++) {
        int col = mode % cols;
        int row = mode / cols;

        int cellX = clientRect.left + margin + col * (cellW + margin);
        int cellY = clientRect.top + margin + row * (cellH + margin);

        RECT titleRect;
        titleRect.left = cellX;
        titleRect.top = cellY;
        titleRect.right = cellX + cellW;
        titleRect.bottom = cellY + 22;

        RECT imgRect;
        imgRect.left = cellX;
        imgRect.top = titleRect.bottom + 2;
        imgRect.right = cellX + cellW;
        imgRect.bottom = cellY + cellH / 2;

        RECT histRect;
        histRect.left = cellX;
        histRect.top = imgRect.bottom + 8;
        histRect.right = cellX + cellW;
        histRect.bottom = cellY + cellH;

        SetBkMode(hdc, TRANSPARENT);

        TextOut(
            hdc,
            titleRect.left,
            titleRect.top,
            labels[mode],
            (int)wcslen(labels[mode]));

        if (g_modeImages[mode]) {
            HDC memDC = CreateCompatibleDC(hdc);
            HBITMAP oldBmp = (HBITMAP)SelectObject(memDC, g_modeImages[mode]);

            SetStretchBltMode(hdc, HALFTONE);

            StretchBlt(
                hdc,
                imgRect.left,
                imgRect.top,
                imgRect.right - imgRect.left,
                imgRect.bottom - imgRect.top,
                memDC,
                0,
                0,
                width,
                height,
                SRCCOPY);

            SelectObject(memDC, oldBmp);
            DeleteDC(memDC);

            DrawHistogram(hdc, histRect, g_modeImages[mode], mode);
        }
    }
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_KEYDOWN:
    {
        switch (wParam) {
        case '0':
            SetMode(hWnd, 0);
            break;

        case '1':
            SetMode(hWnd, 1);
            break;

        case '2':
            SetMode(hWnd, 2);
            break;

        case '3':
            SetMode(hWnd, 3);
            break;

        case '4':
            SetMode(hWnd, 4);
            break;

        case '5':
            SetMode(hWnd, 5);
            break;

        case 'Q':
        case 'q':
            if (lowThreshold < highThreshold - 10) {
                lowThreshold += 10;
                ApplyContrastStretching(hWnd, lowThreshold, highThreshold);
                InvalidateRect(hWnd, NULL, TRUE);
            }
            break;

        case 'A':
        case 'a':
            if (lowThreshold > 0) {
                lowThreshold -= 10;
                ApplyContrastStretching(hWnd, lowThreshold, highThreshold);
                InvalidateRect(hWnd, NULL, TRUE);
            }
            break;

        case 'W':
        case 'w':
            if (highThreshold < 255) {
                highThreshold += 10;
                ApplyContrastStretching(hWnd, lowThreshold, highThreshold);
                InvalidateRect(hWnd, NULL, TRUE);
            }
            break;

        case 'S':
        case 's':
            if (highThreshold > lowThreshold + 10) {
                highThreshold -= 10;
                ApplyContrastStretching(hWnd, lowThreshold, highThreshold);
                InvalidateRect(hWnd, NULL, TRUE);
            }
            break;

        case 'D':
        case 'd':
            lowThreshold = 50;
            highThreshold = 200;
            ApplyContrastStretching(hWnd, lowThreshold, highThreshold);
            InvalidateRect(hWnd, NULL, TRUE);
            break;

        case 'C':
        case 'c':
            lowThreshold = 100;
            highThreshold = 150;
            ApplyContrastStretching(hWnd, lowThreshold, highThreshold);
            InvalidateRect(hWnd, NULL, TRUE);
            break;

        case 'V':
        case 'v':
            lowThreshold = 20;
            highThreshold = 235;
            ApplyContrastStretching(hWnd, lowThreshold, highThreshold);
            InvalidateRect(hWnd, NULL, TRUE);
            break;
        }

        break;
    }

    case WM_PAINT:
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);

        RECT rc;
        GetClientRect(hWnd, &rc);

        HBRUSH whiteBrush = CreateSolidBrush(RGB(255, 255, 255));
        FillRect(hdc, &rc, whiteBrush);
        DeleteObject(whiteBrush);

        DrawAllImagesAndHistograms(hWnd, hdc, rc);

        if (currentMode == 5) {
            HFONT font = CreateFont(
                16,
                0,
                0,
                0,
                FW_NORMAL,
                FALSE,
                FALSE,
                FALSE,
                DEFAULT_CHARSET,
                OUT_DEFAULT_PRECIS,
                CLIP_DEFAULT_PRECIS,
                DEFAULT_QUALITY,
                DEFAULT_PITCH | FF_DONTCARE,
                L"Consolas");

            HFONT oldFont = (HFONT)SelectObject(hdc, font);

            SetBkMode(hdc, TRANSPARENT);

            WCHAR infoText[256];

            swprintf_s(
                infoText,
                L"Пороги: нижний = %d, верхний = %d | Q/A - нижний +/-10 | W/S - верхний +/-10 | D - сброс | C - узкий | V - широкий",
                lowThreshold,
                highThreshold);

            TextOut(hdc, 10, rc.bottom - 28, infoText, (int)wcslen(infoText));

            SelectObject(hdc, oldFont);
            DeleteObject(font);
        }

        EndPaint(hWnd, &ps);
        break;
    }

    case WM_DESTROY:
    {
        CleanupDerivedImages();

        if (hProcessed && hProcessed != hOriginal) {
            DeleteObject(hProcessed);
            hProcessed = NULL;
        }

        if (hOriginal) {
            DeleteObject(hOriginal);
            hOriginal = NULL;
        }

        PostQuitMessage(0);
        break;
    }

    default:
        return DefWindowProc(hWnd, msg, wParam, lParam);
    }

    return 0;
}