#pragma once
#define NOMINMAX
#include <windows.h>
#include <algorithm>
using std::min;
using std::max;
#include <gdiplus.h>
#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

using namespace Gdiplus;

inline int   g_W = 1180, g_H = 800;  
inline float g_time = 0.f;            

inline Color A(Color c, int a) { return Color((BYTE)std::max(0, std::min(255, a)), c.GetR(), c.GetG(), c.GetB()); }

inline Color Mix(Color a, Color b, float t) {
    auto L = [&](int x, int y) { return (BYTE)(x + (y - x) * t); };
    return Color(L(a.GetA(), b.GetA()), L(a.GetR(), b.GetR()), L(a.GetG(), b.GetG()), L(a.GetB(), b.GetB()));
}

inline float Ease(float t) { return t * t * (3.f - 2.f * t); }

inline void Approach(float& v, float target, float k = 0.2f) {
    v += (target - v) * k;
    if (std::fabs(target - v) < 0.002f) v = target;
}

inline std::wstring ToW(const std::string& s) {
    std::wstring w;
    for (unsigned char ch : s) w += (wchar_t)ch;
    return w;
}

inline void RoundPath(GraphicsPath& p, RectF r, float rad) {
    float d = rad * 2.f;
    p.AddArc(r.X, r.Y, d, d, 180, 90);
    p.AddArc(r.GetRight() - d, r.Y, d, d, 270, 90);
    p.AddArc(r.GetRight() - d, r.GetBottom() - d, d, d, 0, 90);
    p.AddArc(r.X, r.GetBottom() - d, d, d, 90, 90);
    p.CloseFigure();
}

inline Font MakeFont(float px, int style = FontStyleRegular) {
    FontFamily ff(L"Segoe UI");
    return Font(&ff, px, style, UnitPixel);
}

inline void Text(Graphics& g, const wchar_t* s, float px, int style, Brush* b, RectF r,
                 StringAlignment h = StringAlignmentNear, StringAlignment v = StringAlignmentNear) {
    Font f = MakeFont(px, style);
    StringFormat sf;
    sf.SetAlignment(h);
    sf.SetLineAlignment(v);
    sf.SetFormatFlags(StringFormatFlagsNoWrap);
    g.DrawString(s, -1, &f, r, &sf, b);
}

inline void Glow(Graphics& g, float cx, float cy, float r, Color c) {
    GraphicsPath p;
    p.AddEllipse(cx - r, cy - r, 2 * r, 2 * r);
    PathGradientBrush b(&p);
    b.SetCenterColor(c);
    Color edge(0, c.GetR(), c.GetG(), c.GetB());
    int n = 1;
    b.SetSurroundColors(&edge, &n);
    g.FillPath(&b, &p);
}

inline void RoundPen(Pen& p) {
    p.SetStartCap(LineCapRound);
    p.SetEndCap(LineCapRound);
    p.SetLineJoin(LineJoinRound);
}

inline void DrawX(Graphics& g, float cx, float cy, float r, Pen& p) {
    g.DrawLine(&p, cx - r, cy - r, cx + r, cy + r);
    g.DrawLine(&p, cx - r, cy + r, cx + r, cy - r);
}
inline void DrawO(Graphics& g, float cx, float cy, float r, Pen& p) {
    g.DrawEllipse(&p, cx - r, cy - r, 2 * r, 2 * r);
}

inline void DrawTitle(Graphics& g, const wchar_t* s, int W, float y, Color c1, Color c2,
                      float halfWidth = 330.f, float px = 54.f) {
    float cx = W / 2.f;
    LinearGradientBrush tb(PointF(cx - halfWidth, 0), PointF(cx + halfWidth, 0), c1, c2);
    Text(g, s, px, FontStyleBold, &tb, RectF(0, y, (REAL)W, 80), StringAlignmentCenter, StringAlignmentCenter);
}


inline void DrawPill(Graphics& g, RectF r, const wchar_t* label, Color c1, Color c2, float t, bool play = false) {
    GraphicsPath p;
    RoundPath(p, r, r.Height / 2.f);
    if (t > 0.01f) {
        for (int k = 3; k >= 1; --k) {
            RectF gr = r;
            gr.Inflate(k * 2.5f, k * 2.5f);
            GraphicsPath gp;
            RoundPath(gp, gr, gr.Height / 2.f);
            SolidBrush gb(A(c1, (int)(14.f * t)));
            g.FillPath(&gb, &gp);
        }
    }
    LinearGradientBrush b(r, A(c1, (int)(70 + 185 * t)), A(c2, (int)(70 + 185 * t)), LinearGradientModeHorizontal);
    g.FillPath(&b, &p);
    Pen bp(Color((int)(60 + 100 * t), 255, 255, 255), 1.2f);
    g.DrawPath(&bp, &p);

    SolidBrush wh(Color(255, 255, 255, 255));
    RectF tr = r;
    if (play) {
        float h = r.Height;
        PointF tri[3] = { PointF(r.X + 18, r.Y + h * 0.31f), PointF(r.X + 18, r.Y + h * 0.69f), PointF(r.X + 28, r.Y + h * 0.5f) };
        g.FillPolygon(&wh, tri, 3);
        tr.X += 22; tr.Width -= 22;
    }
    Text(g, label, 14, FontStyleBold, &wh, tr, StringAlignmentCenter, StringAlignmentCenter);
}


struct Particle {
    float baseX, y, speed, size, alpha, rot, spin, freq, phase;
    bool  isX;
};
inline std::vector<Particle> g_particles;

inline void InitParticles() {
    for (int i = 0; i < 18; ++i) {
        Particle p;
        p.baseX = (float)(rand() % 1400);
        p.y     = (float)(rand() % 900);
        p.speed = 0.25f + (rand() % 50) / 100.f;
        p.size  = 26.f + rand() % 46;
        p.alpha = 14.f + rand() % 22;
        p.rot   = (float)(rand() % 360);
        p.spin  = ((rand() % 100) - 50) / 400.f;
        p.freq  = 0.3f + (rand() % 60) / 100.f;
        p.phase = (float)(rand() % 628) / 100.f;
        p.isX   = rand() % 2 == 0;
        g_particles.push_back(p);
    }
}

inline void UpdateParticles() {
    for (auto& p : g_particles) {
        p.y -= p.speed;
        p.rot += p.spin;
        if (p.y < -80.f) { p.y = (float)g_H + 80.f; p.baseX = (float)(rand() % std::max(1, g_W)); }
    }
}

inline void DrawBackground(Graphics& g, int W, int H) {
    LinearGradientBrush bg(PointF(0, 0), PointF((REAL)W, (REAL)H), Color(255, 8, 11, 26), Color(255, 30, 14, 66));
    g.FillRectangle(&bg, 0, 0, W, H);

    float pulse = 0.5f + 0.5f * std::sin(g_time * 0.8f);
    Glow(g, W * 0.15f, H * 0.2f, 420, Color((int)(70 + 25 * pulse), 0, 150, 255));
    Glow(g, W * 0.88f, H * 0.85f, 480, Color((int)(70 + 25 * (1 - pulse)), 200, 50, 255));
    Glow(g, W * 0.7f, H * 0.1f, 300, Color(40, 255, 80, 150));

    for (auto& p : g_particles) {
        float x = p.baseX + std::sin(g_time * p.freq + p.phase) * 22.f;
        g.TranslateTransform(x, p.y);
        g.RotateTransform(p.rot);
        SolidBrush b(Color((int)p.alpha, 190, 200, 255));
        Text(g, p.isX ? L"X" : L"O", p.size, FontStyleBold, &b,
             RectF(-p.size, -p.size, 2 * p.size, 2 * p.size), StringAlignmentCenter, StringAlignmentCenter);
        g.ResetTransform();
    }
}


struct Screen {
    bool wantsBack = false;                       
    virtual ~Screen() = default;
    virtual void OnResize(int W, int H) {}
    virtual void Update() {}                     
    virtual void Render(Graphics& g, int W, int H) = 0;   
    virtual void OnMouseMove(int x, int y) {}
    virtual void OnClick(int x, int y) {}
    virtual void OnKey(WPARAM key) {}
    virtual bool WantsHand() const { return false; }     
};