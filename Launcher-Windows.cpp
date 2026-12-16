#include "ArcadeUI.h"
#include "PyramidScreen.h"
#include "AllScreens.h"

#include <shellapi.h>
#include <ctime>
#include <functional>
#include <memory>

#ifdef _MSC_VER
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#endif


enum class Icon { XO, SUS, Four, Grid4, Pyramid, Numerical, Memory, Infinity, Five, Word, Misere, Diamond };

struct GameInfo {
    const wchar_t* name;
    const wchar_t* desc;
    const char*    exe;
    Color          c1, c2;
    Icon           icon;
    std::function<std::unique_ptr<Screen>()> make;   // empty = fall back to launching the .exe
    float          hover = 0.f;   // 0..1 animated
    RectF          rect;          // set by Layout()
};

static std::vector<GameInfo> g_games;
static std::unique_ptr<Screen> g_screen;    // the game currently open (null = menu)
static int  g_hover = -1;
static bool g_tracking = false;

static const float kMargin = 60.f, kGap = 24.f, kHeader = 165.f, kFooter = 60.f;

// ----------------------------------------------------------------------------
//  Little preview icon for every game (drawn with shapes, no image files)
// ----------------------------------------------------------------------------
static void DrawIcon(Graphics& g, Icon ic, RectF ir) {
    float s  = std::min(ir.Width, ir.Height) * 0.68f;
    float cx = ir.X + ir.Width / 2, cy = ir.Y + ir.Height / 2;
    float x0 = cx - s / 2, y0 = cy - s / 2;

    Pen grid(Color(210, 255, 255, 255), std::max(2.f, s * 0.04f));
    RoundPen(grid);
    Pen mark(Color(255, 255, 255, 255), std::max(3.f, s * 0.06f));
    RoundPen(mark);
    SolidBrush white(Color(255, 255, 255, 255));
    SolidBrush soft(Color(55, 255, 255, 255));

    auto gridLines = [&](int n) {
        float c = s / n;
        for (int i = 1; i < n; ++i) {
            g.DrawLine(&grid, x0 + i * c, y0, x0 + i * c, y0 + s);
            g.DrawLine(&grid, x0, y0 + i * c, x0 + s, y0 + i * c);
        }
    };
    auto marks = [&](int n, const char* pat) {
        float c = s / n;
        for (int r = 0; r < n; ++r)
            for (int k = 0; k < n; ++k) {
                float mx = x0 + (k + .5f) * c, my = y0 + (r + .5f) * c;
                char ch = pat[r * n + k];
                if (ch == 'X') DrawX(g, mx, my, c * 0.24f, mark);
                else if (ch == 'O') DrawO(g, mx, my, c * 0.24f, mark);
            }
    };

    switch (ic) {
    case Icon::XO:
        gridLines(3);
        marks(3, "XO..X.O.X");
        break;

    case Icon::Grid4:
        gridLines(4);
        marks(4, "X..O.X....O.O..X");
        break;

    case Icon::Numerical: {
        gridLines(3);
        const char* d = "2.9.5.4.7";
        float c = s / 3;
        for (int r = 0; r < 3; ++r)
            for (int k = 0; k < 3; ++k)
                if (d[r * 3 + k] != '.') {
                    wchar_t t[2] = { (wchar_t)d[r * 3 + k], 0 };
                    Text(g, t, c * 0.62f, FontStyleBold, &white,
                         RectF(x0 + k * c, y0 + r * c, c, c), StringAlignmentCenter, StringAlignmentCenter);
                }
        break;
    }

    case Icon::SUS: {
        float w = s / 3.3f, gap = (s - 3 * w) / 2;
        const wchar_t* L[3] = { L"S", L"U", L"S" };
        for (int i = 0; i < 3; ++i) {
            RectF r(x0 + i * (w + gap), cy - w / 2, w, w);
            GraphicsPath p;
            RoundPath(p, r, w * 0.22f);
            SolidBrush f(Color(i == 1 ? 95 : 55, 255, 255, 255));
            g.FillPath(&f, &p);
            Pen bp(Color(200, 255, 255, 255), 2.f);
            g.DrawPath(&bp, &p);
            Text(g, L[i], w * 0.72f, FontStyleBold, &white, r, StringAlignmentCenter, StringAlignmentCenter);
        }
        break;
    }

    case Icon::Four: {
        RectF br(x0 - 10, y0 - 10, s + 20, s + 20);
        GraphicsPath p;
        RoundPath(p, br, 14);
        SolidBrush f(Color(70, 255, 255, 255));
        g.FillPath(&f, &p);
        const char* pat[4] = { "....", "..Y.", ".RYR", "RYRY" };
        float c = s / 4, d = c * 0.78f;
        for (int r = 0; r < 4; ++r)
            for (int k = 0; k < 4; ++k) {
                Color col = pat[r][k] == 'R' ? Color(255, 255, 90, 90)
                          : pat[r][k] == 'Y' ? Color(255, 255, 214, 10)
                          : Color(60, 255, 255, 255);
                SolidBrush cb(col);
                g.FillEllipse(&cb, x0 + (k + .5f) * c - d / 2, y0 + (r + .5f) * c - d / 2, d, d);
            }
        break;
    }

    case Icon::Pyramid: {
        const char* rows[3] = { "X", "O.X", "X.O.O" };
        float c = s / 5.2f, gp = c * 0.12f;
        float totalH = 3 * c + 2 * gp, ty = cy - totalH / 2;
        for (int r = 0; r < 3; ++r) {
            int n = 2 * r + 1;
            float rowW = n * c + (n - 1) * gp, rx = cx - rowW / 2;
            for (int k = 0; k < n; ++k) {
                RectF cr(rx + k * (c + gp), ty + r * (c + gp), c, c);
                GraphicsPath p;
                RoundPath(p, cr, c * 0.2f);
                g.FillPath(&soft, &p);
                Pen bp(Color(190, 255, 255, 255), 2.f);
                g.DrawPath(&bp, &p);
                char ch = rows[r][k];
                float mx = cr.X + c / 2, my = cr.Y + c / 2;
                Pen mp(Color(255, 255, 255, 255), std::max(2.5f, c * 0.1f));
                RoundPen(mp);
                if (ch == 'X') DrawX(g, mx, my, c * 0.24f, mp);
                else if (ch == 'O') DrawO(g, mx, my, c * 0.24f, mp);
            }
        }
        break;
    }

    case Icon::Memory: {
        float c = s / 3, pad = c * 0.07f;
        const char* pat = "??O?X????";
        for (int r = 0; r < 3; ++r)
            for (int k = 0; k < 3; ++k) {
                RectF cr(x0 + k * c + pad, y0 + r * c + pad, c - 2 * pad, c - 2 * pad);
                GraphicsPath p;
                RoundPath(p, cr, c * 0.16f);
                g.FillPath(&soft, &p);
                Pen bp(Color(170, 255, 255, 255), 2.f);
                g.DrawPath(&bp, &p);
                char ch = pat[r * 3 + k];
                float mx = cr.X + cr.Width / 2, my = cr.Y + cr.Height / 2;
                if (ch == '?')
                    Text(g, L"?", c * 0.55f, FontStyleBold, &white, cr, StringAlignmentCenter, StringAlignmentCenter);
                else if (ch == 'X') DrawX(g, mx, my, c * 0.2f, mark);
                else if (ch == 'O') DrawO(g, mx, my, c * 0.2f, mark);
            }
        break;
    }

    case Icon::Infinity: {
        Pen ip(Color(255, 255, 255, 255), std::max(4.f, s * 0.085f));
        RoundPen(ip);
        std::vector<PointF> pts;
        const int N = 140;
        float a = s * 0.52f;
        for (int i = 0; i <= N; ++i) {
            float th = 2.f * 3.14159265f * i / N;
            float sn = std::sin(th), cs = std::cos(th), d = 1.f + sn * sn;
            pts.push_back(PointF(cx + a * cs / d, cy + a * 1.15f * sn * cs / d));
        }
        g.DrawLines(&ip, pts.data(), (INT)pts.size());
        break;
    }

    case Icon::Five: gridLines(5); marks(5, "X...O.O...X.O....O.....X."); break;
    case Icon::Word: gridLines(3); marks(3, "CAT...DOG"); break;
    case Icon::Misere: gridLines(3); marks(3, "OX..X.O.. "); break;
    case Icon::Diamond: {
        const char* pat[5]={"..X..",".O.O.","X...X",".O.O.","..X.."};
        float c=s/5.f; for(int r=0;r<5;r++)for(int k=0;k<5;k++)if(pat[r][k]!='.') {float mx=x0+(k+.5f)*c,my=y0+(r+.5f)*c;if(pat[r][k]=='X')DrawX(g,mx,my,c*.2f,mark);else DrawO(g,mx,my,c*.2f,mark);} break;
    }
    }
}

// ----------------------------------------------------------------------------
//  Layout / hit testing (menu)
// ----------------------------------------------------------------------------
static void Layout(int W, int H) {
    g_W = W; g_H = H;
    const int cols = 4;
    int rows = (int)((g_games.size() + cols - 1) / cols);
    float cw = (W - 2 * kMargin - (cols - 1) * kGap) / cols;
    float ch = (H - kHeader - kFooter - (rows - 1) * kGap) / (float)rows;
    for (size_t i = 0; i < g_games.size(); ++i) {
        int r = (int)i / cols, c = (int)i % cols;
        g_games[i].rect = RectF(kMargin + c * (cw + kGap), kHeader + r * (ch + kGap), cw, ch);
    }
}

static int HitTest(int x, int y) {
    for (size_t i = 0; i < g_games.size(); ++i)
        if (g_games[i].rect.Contains((REAL)x, (REAL)y)) return (int)i;
    return -1;
}

// ----------------------------------------------------------------------------
//  Rendering (menu)
// ----------------------------------------------------------------------------
static void DrawCard(Graphics& g, GameInfo& gi, int index) {
    float t = Ease(gi.hover);
    RectF r = gi.rect;
    r.Inflate(4.f * t, 4.f * t);
    r.Y -= 7.f * t;

    // glow under hovered card
    if (t > 0.01f) {
        for (int k = 7; k >= 1; --k) {
            RectF gr = r;
            gr.Inflate(k * 3.5f, k * 3.5f);
            GraphicsPath gp;
            RoundPath(gp, gr, 24 + k * 3.5f);
            SolidBrush gb(A(gi.c1, (int)(16.f * t)));
            g.FillPath(&gb, &gp);
        }
    }

    // card body
    GraphicsPath body;
    RoundPath(body, r, 22);
    LinearGradientBrush bb(r, Color(255, 26, 31, 62), Color(255, 15, 18, 40), LinearGradientModeVertical);
    g.FillPath(&bb, &body);
    Pen border(Mix(Color(70, 255, 255, 255), A(gi.c1, 255), t), 1.4f + 1.2f * t);
    g.DrawPath(&border, &body);

    // icon panel
    RectF ir(r.X + 14, r.Y + 14, r.Width - 28, r.Height * 0.34f);
    GraphicsPath ip;
    RoundPath(ip, ir, 16);
    LinearGradientBrush ib(ir, A(gi.c1, (int)(150 + 80 * t)), A(gi.c2, (int)(150 + 80 * t)), LinearGradientModeForwardDiagonal);
    g.FillPath(&ib, &ip);
    DrawIcon(g, gi.icon, ir);

    // shortcut badge
    wchar_t num[2] = { (wchar_t)(L'1' + index), 0 };
    SolidBrush nb(Color(190, 255, 255, 255));
    Text(g, num, 13, FontStyleBold, &nb, RectF(ir.X + 10, ir.Y + 6, 24, 20));

    // title + description
    SolidBrush wh(Color(255, 255, 255, 255)), gr(Color(255, 150, 160, 195));
    float ty = ir.GetBottom() + 8;
    Text(g, gi.name, 20, FontStyleBold, &wh, RectF(r.X + 20, ty, r.Width - 30, 25));
    Text(g, gi.desc, 12, FontStyleRegular, &gr, RectF(r.X + 20, ty + 25, r.Width - 30, 17));

    // PLAY pill
    RectF pill(r.X + 20, r.GetBottom() - 34, 104, 26);
    GraphicsPath pp;
    RoundPath(pp, pill, 13);
    LinearGradientBrush pb(pill, A(gi.c1, (int)(70 + 185 * t)), A(gi.c2, (int)(70 + 185 * t)), LinearGradientModeHorizontal);
    g.FillPath(&pb, &pp);
    SolidBrush pt(Color(255, 255, 255, 255));
    PointF tri[3] = { PointF(pill.X + 18, pill.Y + 7), PointF(pill.X + 18, pill.Y + 19), PointF(pill.X + 27, pill.Y + 13) };
    g.FillPolygon(&pt, tri, 3);
    Text(g, L"PLAY", 12, FontStyleBold, &pt, RectF(pill.X + 33, pill.Y, 66, pill.Height), StringAlignmentNear, StringAlignmentCenter);
}

static void Render(Graphics& g, int W, int H) {
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);

    DrawBackground(g, W, H);              // same background for the menu and every game

    if (g_screen) {                       // a game is open: it draws everything else
        g_screen->Render(g, W, H);
        return;
    }

    // title
    float cx = W / 2.f;
    LinearGradientBrush tb(PointF(cx - 330, 0), PointF(cx + 330, 0), Color(255, 0, 210, 255), Color(255, 255, 90, 190));
    Text(g, L"BOARD GAME ARCADE", 54, FontStyleBold, &tb, RectF(0, 28, (REAL)W, 80), StringAlignmentCenter, StringAlignmentCenter);
    SolidBrush sub(Color(255, 150, 162, 205));
    Text(g, L"Pick a game and start playing  -  2 players or vs Smart AI", 18, FontStyleRegular, &sub,
         RectF(0, 104, (REAL)W, 30), StringAlignmentCenter, StringAlignmentCenter);

    // accent line under header
    LinearGradientBrush ln(PointF(cx - 90, 0), PointF(cx + 90, 0), Color(0, 0, 210, 255), Color(0, 255, 90, 190));
    REAL pos[3] = { 0.f, 0.5f, 1.f };
    Color cols[3] = { Color(0, 0, 210, 255), Color(255, 140, 140, 255), Color(0, 255, 90, 190) };
    ln.SetInterpolationColors(cols, pos, 3);
    g.FillRectangle(&ln, cx - 90, 138.f, 180.f, 3.f);

    for (size_t i = 0; i < g_games.size(); ++i) DrawCard(g, g_games[i], (int)i);

    // footer
    SolidBrush fb(Color(255, 110, 120, 160));
    Text(g, L"CS213  -  Assignment 3  -  Faculty of Computers & AI, Cairo University", 13, FontStyleRegular, &fb,
         RectF(kMargin, (REAL)H - 42, (REAL)W / 2 + 120, 24), StringAlignmentNear, StringAlignmentCenter);
    Text(g, L"Click a card or press 1-9, 0, Q, W   |   Esc to exit", 13, FontStyleRegular, &fb,
         RectF((REAL)W / 2, (REAL)H - 42, (REAL)W / 2 - kMargin, 24), StringAlignmentFar, StringAlignmentCenter);
}

// ----------------------------------------------------------------------------
//  Opening a game: inside this window if it has a Screen, otherwise its .exe
// ----------------------------------------------------------------------------
static void Launch(HWND hwnd, int i) {
    if (i < 0 || i >= (int)g_games.size()) return;

    if (g_games[i].make) {
        g_screen = g_games[i].make();
        g_screen->OnResize(g_W, g_H);
        g_hover = -1;
        return;
    }

    char path[MAX_PATH];
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string dir = path;
    dir = dir.substr(0, dir.find_last_of("\\/") + 1);
    std::string exe = dir + g_games[i].exe;

    if (GetFileAttributesA(exe.c_str()) == INVALID_FILE_ATTRIBUTES) {
        std::string msg = std::string("Could not find ") + g_games[i].exe +
                          "\n\nBuild that game and put its .exe in the same folder as the launcher.";
        MessageBoxA(hwnd, msg.c_str(), "Game not found", MB_OK | MB_ICONINFORMATION);
        return;
    }
    ShellExecuteA(hwnd, "open", exe.c_str(), nullptr, dir.c_str(), SW_SHOWNORMAL);
}

// ----------------------------------------------------------------------------
//  Window procedure
// ----------------------------------------------------------------------------
LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        SetTimer(hwnd, 1, 16, nullptr);
        return 0;

    case WM_SIZE:
        if (LOWORD(lParam) > 0 && HIWORD(lParam) > 0) {
            Layout(LOWORD(lParam), HIWORD(lParam));
            if (g_screen) g_screen->OnResize(g_W, g_H);
        }
        return 0;

    case WM_GETMINMAXINFO: {
        auto* mm = (MINMAXINFO*)lParam;
        mm->ptMinTrackSize.x = 1000;
        mm->ptMinTrackSize.y = 760;
        return 0;
    }

    case WM_TIMER: {
        g_time += 0.016f;
        UpdateParticles();
        if (g_screen) {
            g_screen->Update();
            if (g_screen->wantsBack) g_screen.reset();      // back to the menu
        } else {
            for (size_t i = 0; i < g_games.size(); ++i) {
                float target = ((int)i == g_hover) ? 1.f : 0.f;
                g_games[i].hover += (target - g_games[i].hover) * 0.2f;
                if (std::fabs(target - g_games[i].hover) < 0.002f) g_games[i].hover = target;
            }
        }
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }

    case WM_MOUSEMOVE: {
        int x = LOWORD(lParam), y = HIWORD(lParam);
        if (g_screen) g_screen->OnMouseMove(x, y);
        else          g_hover = HitTest(x, y);
        if (!g_tracking) {
            TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, hwnd, 0 };
            TrackMouseEvent(&tme);
            g_tracking = true;
        }
        return 0;
    }

    case WM_MOUSELEAVE:
        g_hover = -1;
        g_tracking = false;
        if (g_screen) g_screen->OnMouseMove(-1000, -1000);
        return 0;

    case WM_SETCURSOR:
        if (LOWORD(lParam) == HTCLIENT) {
            bool hand = g_screen ? g_screen->WantsHand() : (g_hover >= 0);
            SetCursor(LoadCursor(nullptr, hand ? IDC_HAND : IDC_ARROW));
            return TRUE;
        }
        break;

    case WM_LBUTTONUP: {
        int x = LOWORD(lParam), y = HIWORD(lParam);
        if (g_screen) {
            g_screen->OnClick(x, y);
        } else {
            int h = HitTest(x, y);
            if (h >= 0) Launch(hwnd, h);
        }
        return 0;
    }

    case WM_KEYDOWN:
        if (wParam == VK_ESCAPE) {
            if (g_screen) g_screen.reset();        // Esc inside a game = back to menu
            else DestroyWindow(hwnd);              // Esc in the menu = exit
        }
        else if (g_screen) g_screen->OnKey(wParam);
        else if (wParam >= '1' && wParam <= '9') Launch(hwnd, (int)(wParam - '1'));
        else if (wParam == '0') Launch(hwnd, 9);
        else if (wParam == 'Q') Launch(hwnd, 10);
        else if (wParam == 'W') Launch(hwnd, 11);
        return 0;

    case WM_ERASEBKGND:
        return 1;

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        int W = rc.right, H = rc.bottom;
        if (W > 0 && H > 0) {
            HDC mem = CreateCompatibleDC(dc);
            HBITMAP bmp = CreateCompatibleBitmap(dc, W, H);
            HGDIOBJ old = SelectObject(mem, bmp);
            {
                Graphics g(mem);
                Render(g, W, H);
            }
            BitBlt(dc, 0, 0, W, H, mem, 0, 0, SRCCOPY);
            SelectObject(mem, old);
            DeleteObject(bmp);
            DeleteDC(mem);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_DESTROY:
        KillTimer(hwnd, 1);
        g_screen.reset();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

// ----------------------------------------------------------------------------
//  Entry point
// ----------------------------------------------------------------------------
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    GdiplusStartupInput gsi;
    ULONG_PTR token;
    GdiplusStartup(&token, &gsi, nullptr);
    srand((unsigned)time(nullptr));

    // ---- Edit this table: name, description, exe (fallback), colors, icon, Screen factory ----
    using Factory = std::function<std::unique_ptr<Screen>()>;
    auto add = [&](const wchar_t* n, const wchar_t* d, const char* exe, Color c1, Color c2, Icon ic,
                   Factory mk = nullptr) {
        GameInfo gi;
        gi.name = n; gi.desc = d; gi.exe = exe; gi.c1 = c1; gi.c2 = c2; gi.icon = ic; gi.make = mk;
        g_games.push_back(gi);
    };
    add(L"X-O", L"Classic 3x3 - beat the AI", "XO-Windows.exe", Color(255,0,198,255), Color(255,0,114,255), Icon::XO,
        [] { return std::unique_ptr<Screen>(new XOScreen()); });
    add(L"SUS", L"Form S-U-S, score points", "", Color(255,255,78,160), Color(255,160,80,255), Icon::SUS, MakeSUSScreen);
    add(L"Four in a Row", L"Connect four in a column", "", Color(255,255,196,0), Color(255,255,80,80), Icon::Four, MakeFourScreen);
    add(L"4x4 Tic-Tac-Toe", L"Slide pieces, align three", "", Color(255,0,230,150), Color(255,0,160,200), Icon::Grid4, Make4x4Screen);
    add(L"Pyramid", L"Tic-Tac-Toe on a pyramid", "", Color(255,255,140,0), Color(255,255,70,110), Icon::Pyramid,
        [] { return std::unique_ptr<Screen>(new PyramidScreen()); });
    add(L"Numerical", L"Numbers that sum to 15", "", Color(255,140,100,255), Color(255,60,130,255), Icon::Numerical, MakeNumericalScreen);
    add(L"Memory", L"Hidden marks - remember!", "", Color(255,170,230,60), Color(255,30,190,120), Icon::Memory, MakeMemoryScreen);
    add(L"Infinity", L"Old marks vanish over time", "", Color(255,230,70,255), Color(255,60,200,255), Icon::Infinity, MakeInfinityScreen);
    add(L"5 x 5", L"Build the most three-in-a-row", "", Color(255,0,230,150), Color(255,0,160,200), Icon::Five, Make5x5Screen);
    add(L"Word Tic-Tac-Toe", L"Make a valid three-letter word", "", Color(255,255,140,0), Color(255,255,70,110), Icon::Word, MakeWordScreen);
    add(L"Misere", L"Avoid making three in a row", "", Color(255,230,70,255), Color(255,60,200,255), Icon::Misere, MakeMisereScreen);
    add(L"Diamond", L"Complete two lines at once", "", Color(255,255,80,160), Color(255,140,90,255), Icon::Diamond, MakeDiamondScreen);

    InitParticles();

    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "ArcadeLauncher";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    RegisterClassA(&wc);

    // pick a size that fits the screen, centered
    RECT work;
    SystemParametersInfoA(SPI_GETWORKAREA, 0, &work, 0);
    int cw = std::min(1180, (int)(work.right - work.left) - 60);
    int ch = std::min(800, (int)(work.bottom - work.top) - 80);
    RECT wr = { 0, 0, cw, ch };
    DWORD style = WS_OVERLAPPEDWINDOW;
    AdjustWindowRect(&wr, style, FALSE);
    int ww = wr.right - wr.left, wh = wr.bottom - wr.top;
    int px = work.left + ((work.right - work.left) - ww) / 2;
    int py = work.top + ((work.bottom - work.top) - wh) / 2;

    HWND hwnd = CreateWindowA("ArcadeLauncher", "Board Game Arcade", style, px, py, ww, wh,
                              nullptr, nullptr, hInstance, nullptr);
    RECT rc;
    GetClientRect(hwnd, &rc);
    Layout(rc.right, rc.bottom);

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    GdiplusShutdown(token);
    return 0;
}
