// ============================================================================
//  PyramidScreen.h  -  Pyramid Tic-Tac-Toe drawn inside the launcher window.
//  Game logic is untouched (Pyramid.h / Pyramid.cpp / BoardGame_Framework.h).
// ============================================================================
#pragma once
#include <array>
#include <memory>
#include <string>

#include "ArcadeUI.h"
#include "BoardGame_Framework.h"
#include "Pyramid.h"

class PyramidScreen : public Screen {
    struct Cell { RectF rect; float hover = 0.f; float pop = 1.f; char shown = ' '; };
    struct Btn  { RectF rect; float hover = 0.f; };

    Color c1 = Color(255, 255, 140, 0);     // theme (same colors as the menu card)
    Color c2 = Color(255, 255, 70, 110);

    Cell cell_[3][5];
    Btn  back_, btnAI_, btn2P_, btnAgain_, btnMenu_;
    RectF panel_;
    std::unique_ptr<bgf::GameEngine<char>> game_;
    bool  vsAI_ = true;
    int   aiWait_ = 0;
    float overlay_ = 0.f;
    int   mx_ = -1000, my_ = -1000;

    static bool Valid(int r, int c) { return c >= 2 - r && c <= 2 + r; }
    bool Over() const { return game_->get_status() != bgf::GameStatus::IN_PROGRESS; }
    bool HumanTurn() const {
        return !Over() && game_->get_current_player().get_type() == bgf::PlayerType::HUMAN;
    }
    static Color MarkColor(char ch, int a = 255) {
        return ch == 'X' ? Color(a, 0, 210, 255) : Color(a, 255, 90, 190);
    }

    // ---------------------------------------------------------------- game
    void NewGame(bool ai) {
        vsAI_ = ai;
        aiWait_ = 0;
        overlay_ = 0.f;
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 5; ++c) { cell_[r][c].shown = ' '; cell_[r][c].pop = 1.f; cell_[r][c].hover = 0.f; }

        auto board = std::make_shared<PyramidXOBoard>();
        auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
        std::shared_ptr<bgf::Player<char>> p2;
        if (ai) p2 = std::make_shared<PyramidXOPlayer>("Smart AI", 'O');
        else    p2 = std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);

        game_ = std::make_unique<bgf::GameEngine<char>>(board, std::array{ p1, p2 }, nullptr);
    }

    void SyncMarks() {
        const auto m = game_->get_board().get_display_matrix();
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 5; ++c) {
                if (!Valid(r, c)) continue;
                char ch = (m[r][c] == 'X' || m[r][c] == 'O') ? m[r][c] : ' ';
                Cell& cl = cell_[r][c];
                if (ch != cl.shown) { cl.shown = ch; cl.pop = (ch == ' ') ? 1.f : 0.f; }
                if (cl.pop < 1.f) cl.pop = std::min(1.f, cl.pop + 0.07f);
            }
    }

    // ---------------------------------------------------------------- drawing
    static void DrawMark(Graphics& g, char ch, float cx, float cy, float r, int alpha) {
        if (r < 1.f || alpha <= 0) return;
        Color col = MarkColor(ch, alpha);
        Glow(g, cx, cy, r * 2.4f, A(col, alpha / 4));
        Pen p(col, std::max(4.f, r * 0.30f));
        RoundPen(p);
        if (ch == 'X') DrawX(g, cx, cy, r, p);
        else           DrawO(g, cx, cy, r, p);
    }

public:
    PyramidScreen() {
        NewGame(true);
        OnResize(g_W, g_H);
    }

    void OnResize(int W, int H) override {
        float cx = W / 2.f, gap = 10.f;

        float hAvail = H - 310.f;
        float cs = std::min((hAvail - 2 * gap) / 3.f, (W - 120.f - 4 * gap) / 5.f);
        cs = std::max(60.f, std::min(150.f, cs));
        float boardH = 3 * cs + 2 * gap;
        float top = 185.f + std::max(0.f, (hAvail - boardH) / 2.f);
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 5; ++c)
                cell_[r][c].rect = RectF(cx + (c - 2) * (cs + gap) - cs / 2.f, top + r * (cs + gap), cs, cs);

        back_.rect   = RectF(30.f, 30.f, 130.f, 40.f);
        btnAI_.rect  = RectF(cx - 215.f, (REAL)H - 100.f, 205.f, 42.f);
        btn2P_.rect  = RectF(cx + 10.f,  (REAL)H - 100.f, 205.f, 42.f);

        panel_ = RectF(cx - 230.f, H / 2.f - 125.f, 460.f, 250.f);
        btnAgain_.rect = RectF(cx - 210.f, H / 2.f + 45.f, 200.f, 44.f);
        btnMenu_.rect  = RectF(cx + 10.f,  H / 2.f + 45.f, 200.f, 44.f);
    }

    void OnMouseMove(int x, int y) override { mx_ = x; my_ = y; }

    void Update() override {
        SyncMarks();
        bool over = Over();
        bool human = HumanTurn();

        // hover animations
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 5; ++c) {
                if (!Valid(r, c)) continue;
                Cell& cl = cell_[r][c];
                bool on = human && cl.shown == ' ' && cl.rect.Contains((REAL)mx_, (REAL)my_);
                Approach(cl.hover, on ? 1.f : 0.f);
            }
        Approach(back_.hover,  (!over && back_.rect.Contains((REAL)mx_, (REAL)my_)) ? 1.f : 0.f);
        Approach(btnAI_.hover, (!over && btnAI_.rect.Contains((REAL)mx_, (REAL)my_)) ? 1.f : 0.f);
        Approach(btn2P_.hover, (!over && btn2P_.rect.Contains((REAL)mx_, (REAL)my_)) ? 1.f : 0.f);
        Approach(btnAgain_.hover, (over && btnAgain_.rect.Contains((REAL)mx_, (REAL)my_)) ? 1.f : 0.f);
        Approach(btnMenu_.hover,  (over && btnMenu_.rect.Contains((REAL)mx_, (REAL)my_)) ? 1.f : 0.f);
        Approach(overlay_, over ? 1.f : 0.f, 0.12f);

        // computer / AI plays after a short "thinking" pause
        if (!over && !human) {
            if (aiWait_ <= 0) aiWait_ = 28;
            else if (--aiWait_ == 0) game_->step_ai();
        } else {
            aiWait_ = 0;
        }
    }

    void OnClick(int x, int y) override {
        if (Over()) {
            if (overlay_ < 0.6f) return;
            if (btnAgain_.rect.Contains((REAL)x, (REAL)y)) NewGame(vsAI_);
            else if (btnMenu_.rect.Contains((REAL)x, (REAL)y)) wantsBack = true;
            return;
        }
        if (back_.rect.Contains((REAL)x, (REAL)y))  { wantsBack = true; return; }
        if (btnAI_.rect.Contains((REAL)x, (REAL)y)) { NewGame(true);  return; }
        if (btn2P_.rect.Contains((REAL)x, (REAL)y)) { NewGame(false); return; }

        if (!HumanTurn()) return;
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 5; ++c) {
                if (!Valid(r, c)) continue;
                if (cell_[r][c].shown == ' ' && cell_[r][c].rect.Contains((REAL)x, (REAL)y)) {
                    char sym = game_->get_current_player().get_symbol();
                    game_->submit_move(bgf::Move<char>(r, c, sym));
                    return;
                }
            }
    }

    void OnKey(WPARAM key) override {
        if (key == 'R' || key == 'N') NewGame(vsAI_);
    }

    bool WantsHand() const override {
        if (Over())
            return btnAgain_.rect.Contains((REAL)mx_, (REAL)my_) || btnMenu_.rect.Contains((REAL)mx_, (REAL)my_);
        if (back_.rect.Contains((REAL)mx_, (REAL)my_) || btnAI_.rect.Contains((REAL)mx_, (REAL)my_) ||
            btn2P_.rect.Contains((REAL)mx_, (REAL)my_)) return true;
        if (HumanTurn())
            for (int r = 0; r < 3; ++r)
                for (int c = 0; c < 5; ++c)
                    if (Valid(r, c) && cell_[r][c].shown == ' ' && cell_[r][c].rect.Contains((REAL)mx_, (REAL)my_))
                        return true;
        return false;
    }

    // ---------------------------------------------------------------- render
    void Render(Graphics& g, int W, int H) override {
        float cx = W / 2.f;
        bool over = Over();

        // header
        DrawTitle(g, L"PYRAMID", W, 18.f, c1, c2, 170.f);
        SolidBrush sub(Color(255, 150, 162, 205));
        Text(g, L"Tic-Tac-Toe on a pyramid", 17, FontStyleRegular, &sub,
             RectF(0, 92, (REAL)W, 26), StringAlignmentCenter, StringAlignmentCenter);

        // back button
        DrawPill(g, back_.rect, L"\u2190  Menu", c1, c2, Ease(back_.hover));

        // status pill
        {
            char cur = game_->get_current_player().get_symbol();
            Color accent = over ? c1 : MarkColor(cur);
            RectF sp(cx - 170.f, 130.f, 340.f, 38.f);
            GraphicsPath p;
            RoundPath(p, sp, 19.f);
            SolidBrush fb(Color(40, 255, 255, 255));
            g.FillPath(&fb, &p);
            Pen bp(A(accent, 200), 1.6f);
            g.DrawPath(&bp, &p);
            std::wstring t = over ? std::wstring(L"Game over")
                                  : std::wstring(L"Turn:  ") + ToW(game_->get_current_player().get_name());
            SolidBrush wb(Color(255, 255, 255, 255));
            Text(g, t.c_str(), 18, FontStyleBold, &wb, sp, StringAlignmentCenter, StringAlignmentCenter);
        }

        // pyramid
        bool human = HumanTurn();
        char cur = game_->get_current_player().get_symbol();
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 5; ++c) {
                if (!Valid(r, c)) continue;
                const Cell& cl = cell_[r][c];
                float t = Ease(cl.hover);
                RectF rc = cl.rect;
                rc.Inflate(3.f * t, 3.f * t);
                rc.Y -= 3.f * t;

                if (t > 0.01f) {
                    for (int k = 4; k >= 1; --k) {
                        RectF gr = rc;
                        gr.Inflate(k * 3.f, k * 3.f);
                        GraphicsPath gp;
                        RoundPath(gp, gr, rc.Width * 0.18f + k * 3.f);
                        SolidBrush gb(A(c1, (int)(14.f * t)));
                        g.FillPath(&gb, &gp);
                    }
                }

                GraphicsPath p;
                RoundPath(p, rc, rc.Width * 0.18f);
                LinearGradientBrush b(rc, Color(255, 30, 36, 72), Color(255, 17, 20, 44), LinearGradientModeVertical);
                g.FillPath(&b, &p);
                Pen bp(Mix(Color(80, 255, 255, 255), A(c1, 255), t), 1.4f + 1.4f * t);
                g.DrawPath(&bp, &p);

                float mcx = rc.X + rc.Width / 2.f, mcy = rc.Y + rc.Height / 2.f;
                float rad = rc.Width * 0.25f;
                if (cl.shown != ' ') {
                    float s = Ease(cl.pop);
                    float overshoot = 1.f + 0.18f * std::sin(3.14159265f * cl.pop);
                    DrawMark(g, cl.shown, mcx, mcy, rad * s * overshoot, (int)(255 * std::min(1.f, cl.pop * 2.f)));
                } else if (human && t > 0.02f) {
                    DrawMark(g, cur, mcx, mcy, rad, (int)(70 * t));   // ghost preview of your move
                }
            }

        // mode buttons
        DrawPill(g, btnAI_.rect,  L"Human vs AI", c1, c2, std::max(Ease(btnAI_.hover),  vsAI_ ? 0.7f : 0.f));
        DrawPill(g, btn2P_.rect,  L"2 Players",   c1, c2, std::max(Ease(btn2P_.hover), !vsAI_ ? 0.7f : 0.f));

        SolidBrush fb(Color(255, 110, 120, 160));
        Text(g, L"Click a cell to play   |   R = restart   |   Esc = back to menu", 13, FontStyleRegular, &fb,
             RectF(0, (REAL)H - 42, (REAL)W, 24), StringAlignmentCenter, StringAlignmentCenter);

        // game-over overlay
        if (overlay_ > 0.01f) {
            float ov = Ease(overlay_);
            SolidBrush dim(Color((int)(170 * ov), 5, 7, 20));
            g.FillRectangle(&dim, 0, 0, W, H);

            RectF pr = panel_;
            pr.Y += (1.f - ov) * 30.f;
            GraphicsPath pp;
            RoundPath(pp, pr, 24.f);
            LinearGradientBrush pb(pr, Color((int)(255 * ov), 30, 36, 72), Color((int)(255 * ov), 17, 20, 44), LinearGradientModeVertical);
            g.FillPath(&pb, &pp);
            Pen pbd(A(c1, (int)(255 * ov)), 2.f);
            g.DrawPath(&pbd, &pp);

            SolidBrush gray(Color((int)(255 * ov), 150, 162, 205));
            Text(g, L"GAME OVER", 14, FontStyleBold, &gray, RectF(pr.X, pr.Y + 28, pr.Width, 22),
                 StringAlignmentCenter, StringAlignmentCenter);

            std::wstring msg = ToW(game_->get_status_message());
            LinearGradientBrush mb(PointF(pr.X + 60, 0), PointF(pr.GetRight() - 60, 0), A(c1, (int)(255 * ov)), A(c2, (int)(255 * ov)));
            Text(g, msg.c_str(), 38, FontStyleBold, &mb, RectF(pr.X, pr.Y + 62, pr.Width, 60),
                 StringAlignmentCenter, StringAlignmentCenter);

            if (overlay_ > 0.6f) {
                DrawPill(g, btnAgain_.rect, L"Play Again", c1, c2, Ease(btnAgain_.hover), true);
                DrawPill(g, btnMenu_.rect,  L"Menu",       c1, c2, Ease(btnMenu_.hover));
            }
        }
    }
};
