#pragma once
#include <array>
#include <memory>
#include <string>
#include "ArcadeUI.h"
#include "BoardGame_Framework.h"
#include "XO_Game.h"

class XOScreen : public Screen {
    std::unique_ptr<bgf::GameEngine<char>> game_;
    RectF cells_[3][3], back_, ai_, two_, again_, menu_, panel_;
    float hover_[3][3]{};
    float overlay_ = 0.f;
    int mx_ = -1000, my_ = -1000, wait_ = 0;
    bool vsAI_ = true;
    Color c1_ = Color(255, 0, 198, 255), c2_ = Color(255, 0, 114, 255);
    bool over() const { return game_->get_status() != bgf::GameStatus::IN_PROGRESS; }
    bool human() const { return !over() && game_->get_current_player().get_type() == bgf::PlayerType::HUMAN; }
    void newGame(bool ai) {
        vsAI_ = ai; wait_ = 0; overlay_ = 0;
        auto b = std::make_shared<XOBoard>();
        auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);
        std::shared_ptr<bgf::Player<char>> p2 = ai
            ? std::static_pointer_cast<bgf::Player<char>>(std::make_shared<XOMinimaxPlayer>("Smart AI", 'O'))
            : std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);
        game_ = std::make_unique<bgf::GameEngine<char>>(b, std::array{p1,p2}, nullptr);
    }
public:
    XOScreen() { newGame(true); OnResize(g_W,g_H); }
    void OnResize(int W,int H) override {
        float cx=W/2.f, cs=std::min(145.f,(H-330.f)/3.f), gap=10.f, left=cx-(3*cs+2*gap)/2.f, top=190.f;
        for(int r=0;r<3;r++) for(int c=0;c<3;c++) cells_[r][c]=RectF(left+c*(cs+gap),top+r*(cs+gap),cs,cs);
        back_=RectF(30,30,130,40); ai_=RectF(cx-215,H-100,205,42); two_=RectF(cx+10,H-100,205,42);
        panel_=RectF(cx-230,H/2.f-125,460,250); again_=RectF(cx-210,H/2.f+45,200,44); menu_=RectF(cx+10,H/2.f+45,200,44);
    }
    void OnMouseMove(int x,int y) override { mx_=x; my_=y; }
    void Update() override {
        bool done=over();
        for(int r=0;r<3;r++) for(int c=0;c<3;c++) Approach(hover_[r][c],(!done&&human()&&cells_[r][c].Contains((REAL)mx_,(REAL)my_))?1.f:0.f);
        Approach(overlay_,done?1.f:0.f,.12f);
        if(!done&&!human()) { if(wait_<=0) wait_=25; else if(--wait_==0) game_->step_ai(); } else wait_=0;
    }
    void OnClick(int x,int y) override {
        if(over()) { if(overlay_<.6f)return; if(again_.Contains((REAL)x,(REAL)y))newGame(vsAI_); else if(menu_.Contains((REAL)x,(REAL)y))wantsBack=true; return; }
        if(back_.Contains((REAL)x,(REAL)y)){wantsBack=true;return;}
        if(ai_.Contains((REAL)x,(REAL)y)){newGame(true);return;}
        if(two_.Contains((REAL)x,(REAL)y)){newGame(false);return;}
        if(!human())return;
        for(int r=0;r<3;r++)for(int c=0;c<3;c++)if(cells_[r][c].Contains((REAL)x,(REAL)y)){
            char s=game_->get_current_player().get_symbol(); game_->submit_move(bgf::Move<char>(r,c,s)); return;
        }
    }
    void OnKey(WPARAM k) override { if(k=='R'||k=='N')newGame(vsAI_); }
    bool WantsHand() const override { if(over())return again_.Contains((REAL)mx_,(REAL)my_)||menu_.Contains((REAL)mx_,(REAL)my_); if(back_.Contains((REAL)mx_,(REAL)my_)||ai_.Contains((REAL)mx_,(REAL)my_)||two_.Contains((REAL)mx_,(REAL)my_))return true; for(int r=0;r<3;r++)for(int c=0;c<3;c++)if(human()&&cells_[r][c].Contains((REAL)mx_,(REAL)my_))return true; return false; }
    void Render(Graphics& g,int W,int H) override {
        DrawTitle(g,L"X - O",W,18, c1_,c2_,170);
        SolidBrush muted(Color(255,150,162,205)); Text(g,L"Classic Tic-Tac-Toe",17,FontStyleRegular,&muted,RectF(0,92,W,26),StringAlignmentCenter,StringAlignmentCenter);
        DrawPill(g,back_,L"\u2190  Menu",c1_,c2_,0);
        std::wstring status=over()?L"Game over":std::wstring(L"Turn: ")+ToW(game_->get_current_player().get_name());
        SolidBrush white(Color(255,255,255,255)); Text(g,status.c_str(),19,FontStyleBold,&white,RectF(W/2.f-180,130,360,38),StringAlignmentCenter,StringAlignmentCenter);
        auto m=game_->get_board().get_display_matrix();
        for(int r=0;r<3;r++)for(int c=0;c<3;c++){
            RectF rc=cells_[r][c]; float t=Ease(hover_[r][c]); rc.Inflate(3*t,3*t);
            GraphicsPath p; RoundPath(p,rc,18); LinearGradientBrush b(rc,Color(255,31,39,75),Color(255,15,20,44),LinearGradientModeVertical); g.FillPath(&b,&p); Pen edge(Mix(Color(90,255,255,255),A(c1_,255),t),1.5f); g.DrawPath(&edge,&p);
            wchar_t mark[2]={(wchar_t)m[r][c],0}; if(m[r][c]=='X'||m[r][c]=='O')Text(g,mark,65,FontStyleBold,&white,rc,StringAlignmentCenter,StringAlignmentCenter);
        }
        DrawPill(g,ai_,L"Human vs Smart AI",c1_,c2_,vsAI_?.7f:0.f); DrawPill(g,two_,L"2 Players",c1_,c2_,!vsAI_?.7f:0.f);
        Text(g,L"Click a cell to play  |  R = restart  |  Esc = menu",13,FontStyleRegular,&muted,RectF(0,H-42,W,24),StringAlignmentCenter,StringAlignmentCenter);
        if(overlay_>.01f){float a=Ease(overlay_);SolidBrush dim(Color((int)(175*a),4,6,18));g.FillRectangle(&dim,0,0,W,H);GraphicsPath p;RoundPath(p,panel_,22);SolidBrush fill(Color(245,25,32,65));g.FillPath(&fill,&p);Pen edge(A(c1_,255),2);g.DrawPath(&edge,&p);std::wstring msg=ToW(game_->get_status_message());Text(g,L"GAME OVER",15,FontStyleBold,&muted,RectF(panel_.X,panel_.Y+25,panel_.Width,25),StringAlignmentCenter,StringAlignmentCenter);Text(g,msg.c_str(),32,FontStyleBold,&white,RectF(panel_.X,panel_.Y+65,panel_.Width,60),StringAlignmentCenter,StringAlignmentCenter);if(overlay_>.6f){DrawPill(g,again_,L"Play Again",c1_,c2_,0,true);DrawPill(g,menu_,L"Menu",c1_,c2_,0);}}
    }
};
