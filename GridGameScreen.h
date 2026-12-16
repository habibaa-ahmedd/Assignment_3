#pragma once
#include "ArcadeUI.h"
#include "BoardGame_Framework.h"
#include <functional>
#include <memory>
#include <string>
#include <type_traits>

template<class T, class BoardT, class AIT>
class GridGameScreen : public Screen {
    using Engine = bgf::GameEngine<T>;
    using BoardPtr = std::shared_ptr<BoardT>;
    std::unique_ptr<Engine> game_;
    std::function<BoardPtr()> boardFactory_;
    std::wstring title_;
    int rows_, cols_, mode_;
    T first_, second_;
    Color c1_, c2_;
    RectF cells_[8][8], back_, ai_, two_, again_, menu_, panel_;
    float hover_[8][8]{};
    float overlay_=0.f;
    int mx_=-1000,my_=-1000,wait_=0,selectedR_=-1,selectedC_=-1;
    char typed_='A'; int typedNumber_=1;
    bool vsAI_=true;
    bool over() const { return game_->get_status()!=bgf::GameStatus::IN_PROGRESS; }
    bool human() const { return !over() && game_->get_current_player().get_type()==bgf::PlayerType::HUMAN; }
    void newGame(bool ai) {
        vsAI_=ai; wait_=0; overlay_=0; selectedR_=selectedC_=-1;
        auto b=boardFactory_();
        auto p1=std::make_shared<bgf::Player<T>>("Player 1",first_,bgf::PlayerType::HUMAN);
        std::shared_ptr<bgf::Player<T>> p2=ai
            ? std::static_pointer_cast<bgf::Player<T>>(std::make_shared<AIT>("Smart AI",second_))
            : std::make_shared<bgf::Player<T>>("Player 2",second_,bgf::PlayerType::HUMAN);
        game_=std::make_unique<Engine>(b,std::array{p1,p2},nullptr);
    }
    bool inside(int r,int c,int x,int y) const { return cells_[r][c].Contains((REAL)x,(REAL)y); }
    bool validCell(int r,int c) const { return mode_!=5 || (std::abs(r-2)+std::abs(c-2)<=2); }
    void submitCell(int r,int c) {
        T sym=game_->get_current_player().get_symbol();
        if(mode_==1) { game_->submit_move(bgf::Move<T>(0,c,sym)); return; }
        if(mode_==2) {
            auto m=game_->get_board().get_display_matrix();
            if(selectedR_<0) { if(m[r][c]==sym){selectedR_=r;selectedC_=c;} return; }
            for(const auto& mv:game_->get_board().get_valid_moves(sym))
                if(mv.get_x()==r&&mv.get_y()==c&&mv.has_origin()&&*mv.get_from_x()==selectedR_&&*mv.get_from_y()==selectedC_) {
                    game_->submit_move(mv); selectedR_=selectedC_=-1; return;
                }
            if(m[r][c]==sym){selectedR_=r;selectedC_=c;} else {selectedR_=selectedC_=-1;}
            return;
        }
        if(mode_==3) { game_->submit_move(bgf::Move<T>(r,c,(T)typed_)); return; }
        if(mode_==4) { if((typedNumber_%2)!=(int(sym%2))){ MessageBeep(MB_ICONWARNING); return; } game_->submit_move(bgf::Move<T>(r,c,(T)typedNumber_)); return; }
        game_->submit_move(bgf::Move<T>(r,c,sym));
    }
public:
    GridGameScreen(std::wstring title,int rows,int cols,int mode,T first,T second,
                   std::function<BoardPtr()> factory,Color a,Color b)
        :boardFactory_(std::move(factory)),title_(std::move(title)),rows_(rows),cols_(cols),mode_(mode),first_(first),second_(second),c1_(a),c2_(b) {
        newGame(true); OnResize(g_W,g_H);
    }
    void OnResize(int W,int H) override {
        float cx=W/2.f, maxW=std::min(760.f,(float)W-150.f), maxH=(float)H-320.f;
        float cs=std::min((maxW-(cols_-1)*9.f)/cols_,(maxH-(rows_-1)*9.f)/rows_);
        cs=std::max(36.f,std::min(112.f,cs)); float gap=9.f;
        float left=cx-(cols_*cs+(cols_-1)*gap)/2.f, top=175.f;
        for(int r=0;r<rows_;++r)for(int c=0;c<cols_;++c)cells_[r][c]=RectF(left+c*(cs+gap),top+r*(cs+gap),cs,cs);
        back_=RectF(30,30,130,40); ai_=RectF(cx-215,H-100,205,42); two_=RectF(cx+10,H-100,205,42);
        panel_=RectF(cx-230,H/2.f-125,460,250); again_=RectF(cx-210,H/2.f+45,200,44); menu_=RectF(cx+10,H/2.f+45,200,44);
    }
    void OnMouseMove(int x,int y) override { mx_=x;my_=y; }
    void Update() override {
        auto m=game_->get_board().get_display_matrix();
        for(int r=0;r<rows_;++r)for(int c=0;c<cols_;++c) {
            if(!validCell(r,c)){hover_[r][c]=0;continue;}
            bool empty=(m[r][c]==T{} || m[r][c]==' ' || m[r][c]==0);
            bool can=human() && (mode_==1 ? true : mode_==2 ? (!empty?m[r][c]==game_->get_current_player().get_symbol():selectedR_>=0) : empty);
            Approach(hover_[r][c],can&&inside(r,c,mx_,my_)?1.f:0.f);
        }
        Approach(overlay_,over()?1.f:0.f,.12f);
        if(!over()&&!human()){if(wait_<=0)wait_=22;else if(--wait_==0)game_->step_ai();}else wait_=0;
    }
    void OnClick(int x,int y) override {
        if(over()){if(overlay_<.6f)return;if(again_.Contains((REAL)x,(REAL)y))newGame(vsAI_);else if(menu_.Contains((REAL)x,(REAL)y))wantsBack=true;return;}
        if(back_.Contains((REAL)x,(REAL)y)){wantsBack=true;return;}
        if(ai_.Contains((REAL)x,(REAL)y)){newGame(true);return;}
        if(two_.Contains((REAL)x,(REAL)y)){newGame(false);return;}
        if(!human())return;
        for(int r=0;r<rows_;++r)for(int c=0;c<cols_;++c)if(validCell(r,c)&&inside(r,c,x,y)){submitCell(r,c);return;}
    }
    void OnKey(WPARAM k) override { if(k=='R'||k=='N')newGame(vsAI_); if(mode_==3&&k>='A'&&k<='Z')typed_=(char)k; if(mode_==4&&k>='1'&&k<='9')typedNumber_=(int)(k-'0'); }
    bool WantsHand() const override { if(over())return again_.Contains((REAL)mx_,(REAL)my_)||menu_.Contains((REAL)mx_,(REAL)my_);if(back_.Contains((REAL)mx_,(REAL)my_)||ai_.Contains((REAL)mx_,(REAL)my_)||two_.Contains((REAL)mx_,(REAL)my_))return true;for(int r=0;r<rows_;++r)for(int c=0;c<cols_;++c)if(validCell(r,c)&&hover_[r][c]>.1f)return true;return false; }
    void Render(Graphics& g,int W,int H) override {
        DrawTitle(g,title_.c_str(),W,18,c1_,c2_,280,48); DrawPill(g,back_,L"\u2190  Menu",c1_,c2_,0);
        std::wstring st=over()?L"Game over":std::wstring(L"Turn: ")+ToW(game_->get_current_player().get_name());
        SolidBrush white(Color(255,255,255,255)), muted(Color(255,150,162,205));
        Text(g,st.c_str(),18,FontStyleBold,&white,RectF(0,125,W,32),StringAlignmentCenter,StringAlignmentCenter);
        auto m=game_->get_board().get_display_matrix();
        for(int r=0;r<rows_;++r)for(int c=0;c<cols_;++c){
            if(!validCell(r,c))continue;
            RectF rc=cells_[r][c];float t=Ease(hover_[r][c]);rc.Inflate(2*t,2*t);
            GraphicsPath p;RoundPath(p,rc,12);LinearGradientBrush b(rc,Color(255,32,39,76),Color(255,14,19,43),LinearGradientModeVertical);g.FillPath(&b,&p);
            Pen edge(Mix(Color(85,255,255,255),A(c1_,255),t),1.4f);g.DrawPath(&edge,&p);
            if(selectedR_==r&&selectedC_==c){Pen sel(A(c2_,255),4);g.DrawPath(&sel,&p);}
            if(m[r][c]!=T{}&&m[r][c]!=' '&&m[r][c]!=0){std::wstring v=std::to_wstring((int)m[r][c]);if constexpr(std::is_same_v<T,char>)v=std::wstring(1,(wchar_t)m[r][c]);Text(g,v.c_str(),std::min(55.f,rc.Width*.58f),FontStyleBold,&white,rc,StringAlignmentCenter,StringAlignmentCenter);}
        }
        if(mode_==3){std::wstring hint=L"Selected letter: ";hint+=(wchar_t)typed_;Text(g,hint.c_str(),15,FontStyleBold,&muted,RectF(0,H-145,W,25),StringAlignmentCenter,StringAlignmentCenter);}
        if(mode_==4){std::wstring hint=L"Choose an odd/even number, then click: "+std::to_wstring(typedNumber_);Text(g,hint.c_str(),15,FontStyleBold,&muted,RectF(0,H-145,W,25),StringAlignmentCenter,StringAlignmentCenter);}
        DrawPill(g,ai_,L"Human vs Smart AI",c1_,c2_,vsAI_?.7f:0.f);DrawPill(g,two_,L"2 Players",c1_,c2_,!vsAI_?.7f:0.f);
        Text(g,L"Click a cell to play  |  R = restart  |  Esc = menu",13,FontStyleRegular,&muted,RectF(0,H-42,W,24),StringAlignmentCenter,StringAlignmentCenter);
        if(overlay_>.01f){float a=Ease(overlay_);SolidBrush dim(Color((int)(175*a),4,6,18));g.FillRectangle(&dim,0,0,W,H);GraphicsPath p;RoundPath(p,panel_,22);SolidBrush fill(Color(245,25,32,65));g.FillPath(&fill,&p);Pen edge(A(c1_,255),2);g.DrawPath(&edge,&p);std::wstring msg=ToW(game_->get_status_message());Text(g,L"GAME OVER",15,FontStyleBold,&muted,RectF(panel_.X,panel_.Y+25,panel_.Width,25),StringAlignmentCenter,StringAlignmentCenter);Text(g,msg.c_str(),30,FontStyleBold,&white,RectF(panel_.X,panel_.Y+65,panel_.Width,60),StringAlignmentCenter,StringAlignmentCenter);if(overlay_>.6f){DrawPill(g,again_,L"Play Again",c1_,c2_,0,true);DrawPill(g,menu_,L"Menu",c1_,c2_,0);}}
    }
};
