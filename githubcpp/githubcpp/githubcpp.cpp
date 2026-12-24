#ifndef UNICODE
#define UNICODE
#endif
#include <windows.h>
#include <windowsx.h>
#include <cstdlib>
#include <ctime>

const int N = 9;        // 9x9 tahta
const int MAYIN = 10;   // mayin sayisi
const int HUCRE = 40;   // hucre boyu (piksel)

bool mayin[N][N], acik[N][N], bayrak[N][N];
bool basladi, bitti;
int acilan;

void sifirla() {
    ZeroMemory(mayin, sizeof(mayin));
    ZeroMemory(acik, sizeof(acik));
    ZeroMemory(bayrak, sizeof(bayrak));
    basladi = bitti = false;
    acilan = 0;
}

bool icerde(int s, int k) { return s >= 0 && s < N && k >= 0 && k < N; }

// Ilk tiklanan hucreye mayin konmaz
void yerlestir(int ilkS, int ilkK) {
    for (int n = 0; n < MAYIN; ) {
        int s = rand() % N, k = rand() % N;
        if (mayin[s][k] || (s == ilkS && k == ilkK)) continue;
        mayin[s][k] = true;
        n++;
    }
}

int komsu(int s, int k) {
    int say = 0;
    for (int i = -1; i <= 1; i++)
        for (int j = -1; j <= 1; j++)
            if (icerde(s + i, k + j) && mayin[s + i][k + j]) say++;
    return say;
}

// Komsusunda mayin yoksa cevresini de acar (ozyineleme)
void ac(int s, int k) {
    if (!icerde(s, k) || acik[s][k] || bayrak[s][k]) return;
    acik[s][k] = true;
    acilan++;
    if (komsu(s, k) == 0)
        for (int i = -1; i <= 1; i++)
            for (int j = -1; j <= 1; j++)
                ac(s + i, k + j);
}

void ciz(HDC dc) {
    SetBkMode(dc, TRANSPARENT);
    COLORREF renk[9] = { 0, RGB(0,0,255), RGB(0,128,0), RGB(255,0,0), RGB(0,0,128),
                        RGB(128,0,0), RGB(0,128,128), 0, RGB(96,96,96) };
    for (int s = 0; s < N; s++)
        for (int k = 0; k < N; k++) {
            RECT r = { k * HUCRE, s * HUCRE, (k + 1) * HUCRE, (s + 1) * HUCRE };
            bool goster = acik[s][k] || (bitti && mayin[s][k]);
            FillRect(dc, &r, GetSysColorBrush(goster ? COLOR_WINDOW : COLOR_BTNFACE));
            DrawEdge(dc, &r, goster ? BDR_SUNKENOUTER : EDGE_RAISED, BF_RECT);

            wchar_t yazi[2] = L"";
            COLORREF c = 0;
            if (goster && mayin[s][k]) yazi[0] = L'*';
            else if (goster && komsu(s, k) > 0) {
                yazi[0] = (wchar_t)(L'0' + komsu(s, k));
                c = renk[komsu(s, k)];
            }
            else if (bayrak[s][k]) {
                yazi[0] = L'F';
                c = RGB(200, 0, 0);
            }
            SetTextColor(dc, c);
            DrawTextW(dc, yazi, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
}

LRESULT CALLBACK pencereIslemi(HWND h, UINT mesaj, WPARAM wp, LPARAM lp) {
    switch (mesaj) {
    case WM_LBUTTONDOWN:
    case WM_RBUTTONDOWN: {
        int k = GET_X_LPARAM(lp) / HUCRE, s = GET_Y_LPARAM(lp) / HUCRE;
        if (bitti || !icerde(s, k) || acik[s][k]) return 0;

        if (mesaj == WM_RBUTTONDOWN) {
            bayrak[s][k] = !bayrak[s][k];
        }
        else if (!bayrak[s][k]) {
            if (!basladi) { yerlestir(s, k); basladi = true; }
            if (mayin[s][k]) bitti = true;
            else ac(s, k);
        }
        InvalidateRect(h, NULL, FALSE);
        UpdateWindow(h);

        bool kazandi = acilan == N * N - MAYIN;
        if (bitti || kazandi) {
            bitti = true;
            MessageBoxW(h, kazandi ? L"Kazand\u0131n!" : L"May\u0131na bast\u0131n!",
                L"Oyun bitti", MB_OK);
            sifirla();
            InvalidateRect(h, NULL, FALSE);
        }
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(h, &ps);
        ciz(dc);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(h, mesaj, wp, lp);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int goster) {
    srand((unsigned)time(NULL));
    sifirla();

    WNDCLASSW wc = {};
    wc.lpfnWndProc = pencereIslemi;
    wc.hInstance = hInst;
    wc.lpszClassName = L"MayinTarlasi";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    RegisterClassW(&wc);

    DWORD stil = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT r = { 0, 0, N * HUCRE, N * HUCRE };
    AdjustWindowRect(&r, stil, FALSE);
    HWND h = CreateWindowW(wc.lpszClassName, L"May\u0131n Tarlas\u0131", stil,
        CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top,
        NULL, NULL, hInst, NULL);
    ShowWindow(h, goster);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}