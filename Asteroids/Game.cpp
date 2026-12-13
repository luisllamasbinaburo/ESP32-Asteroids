// SPDX-License-Identifier: Apache-2.0
// Bitmap alphabet adapted from Luis Llamas' ESP32-EnterpriseD.
#include "Game.h"
#include <algorithm>
#include <math.h>
#include <new>
#include <cstdio>
#include <cstring>

namespace arcade {
constexpr uint16_t rgb(int r,int g,int b) {
    return uint16_t((r>>3)<<11 | (g>>2)<<5 | (b>>3));
}
constexpr uint16_t white=0xffff,cyan=rgb(68,238,255),pink=rgb(255,66,136),
                   gold=rgb(255,201,60),green=rgb(91,250,151),night=rgb(6,9,24);
int Game::randomInt(int limit) {
    seed^=seed<<13; seed^=seed>>17; seed^=seed<<5;
    return int(seed%unsigned(limit));
}
bool Game::begin(int w,int h) {
    if (w<160 || w>480 || h<90 || h>270) return false;
    pixels.reset(new(std::nothrow) uint16_t[240*135]);
    if (!pixels) return false;
    w_=w; h_=h; A=B=false; tx=ty=0;
    restart(true);
    render();
    return true;
}
void Game::restart(bool automatic) {
    bot=automatic; pause=over=won=tapA=tapB=false;
    carry=0; seed=589; score=tick=wait=0;
    reset();
}
void Game::finish(bool victory) {
    over=true; won=victory; wait=0;
}
void Game::update(uint32_t dt,bool a,bool b,float x,float y) {
    const bool chord=a && b && !(A && B);
    const bool downA=a && !A,downB=b && !B;
    A=a; B=b;
    tx=std::max(-1.f,std::min(1.f,x));
    ty=std::max(-1.f,std::min(1.f,y));
    if (bot && (downA || downB)) restart(false);
    else if (over && (downA || downB)) restart(downB);
    else if (chord && !over) {
        pause=!pause;
        tapA=tapB=false;
    } else if (!pause) {
        tapA|=downA; tapB|=downB;
    }
    if (!pause) {
        carry+=std::min(dt,uint32_t(200));
        while (carry>=20) {
            carry-=20;
            if (over) {
                if (bot && ++wait>=45) restart(true);
            } else {
                ++tick;
                step();
            }
            tapA=tapB=false;
        }
    }
    render();
}
void Game::dot(int x,int y,uint16_t c) {
    if (unsigned(x)<240 && unsigned(y)<135) pixels[y*240+x]=c;
}
void Game::box(int x,int y,int w,int h,uint16_t c) {
    int l=std::max(x,0),r=std::min(240,x+w);
    if (r<=l) return;
    for (int j=std::max(y,0);j<std::min(y+h,135);j++)
        std::fill(pixels.get()+j*240+l,pixels.get()+j*240+r,c);
}
void Game::line(int x,int y,int u,int v,uint16_t c) {
    int n=std::max(1,std::max(abs(u-x),abs(v-y)));
    for (int i=0;i<=n;i++) dot(x+(u-x)*i/n,y+(v-y)*i/n,c);
}
void Game::disc(int x,int y,int r,uint16_t c,bool fill) {
    for (int j=-r;j<=r;j++) for (int i=-r;i<=r;i++) {
        int d=i*i+j*j;
        if (d<=r*r && (fill || d>=(r-1)*(r-1))) dot(x+i,y+j,c);
    }
}
void Game::text(int x,int y,const char* s,uint16_t c,int size) {
    static const char keys[]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ-";
    static const uint16_t glyphs[]={
        075557,026227,071747,071717,055711,074717,074757,071111,075757,075717,
        027575,065656,074447,065556,074647,074644,074557,055755,072227,011157,
        055655,044447,057755,057775,075557,075744,075573,075765,074717,072222,
        055557,055552,055775,055255,055222,071247,000700
    };
    for (;*s;s++,x+=4*size) {
        const char* p=strchr(keys,*s);
        if (!p) continue;
        for (int j=0;j<5;j++) for (int i=0;i<3;i++)
            if (glyphs[p-keys] & (1<<(14-3*j-i))) box(x+i*size,y+j*size,size,size,c);
    }
}
void Game::number(int x,int y,int v,uint16_t c,int size) {
    char buf[16];
    std::snprintf(buf,sizeof(buf),"%d",v);
    text(x,y,buf,c,size);
}
void Game::stars(int scroll) {
    for (int i=1;i<=95;i++) {
        int x=(i*173+i*i*41+scroll*(1+i%3))%240;
        dot(x,13+(i*61+i*i*9)%121,i%4?rgb(39,46,87):rgb(119,139,189));
    }
}
void Game::render() {
    box(0,0,240,135,night);
    draw();
    box(0,0,240,11,rgb(9,14,31));
    box(0,10,240,1,rgb(46,62,90));
    text(5,2,"ASTEROIDS",cyan);
    text(98,2,bot?"DEMO  A PLAY":"PLAYER",bot?gold:white);
    text(180,2,"SCORE",white);
    number(206,2,score,cyan);
    if (pause || over) {
        box(56,51,128,42,cyan);
        box(57,52,126,40,night);
        const char* title=pause?"PAUSED":won?"YOU WIN":"GAME OVER";
        text(121-int(strlen(title))*4,60,title,white,2);
        const char* hint=pause?"A AND B TO RESUME":bot?"A TO PLAY":"A RETRY   B DEMO";
        text(120-int(strlen(hint))*2,78,hint,cyan);
    }
}
void Game::composeRows(int y,int count,uint16_t* out,bool swap) const {
    if (!out || y<0 || y>=h_ || count<1 || count>h_-y) return;
    for (int j=y;j<y+count;j++) {
        const auto* row=pixels.get()+(j*135/h_)*240;
        for (int i=0;i<w_;i++) {
            uint16_t c=row[i*240/w_];
            *out++=swap?uint16_t((c<<8)|(c>>8)):c;
        }
    }
}

static float sq(float x) { return x*x; }
static void wrap(float& x,float& y) {
    if (x<0) x+=240;
    if (x>=240) x-=240;
    if (y<11) y+=124;
    if (y>=135) y-=124;
}
void Game::spawn() {
    ++wave;
    for (int i=0;i<4+wave;i++) {
        float a=i*6.2831853f/(4+wave)+.23f;
        rocks[i]={120+101*cosf(a),73+49*sinf(a),-.46f*cosf(a)+.21f,-.36f*sinf(a)-.17f,15};
    }
    guard=85;
}
void Game::reset() {
    px=120; py=73; vx=vy=angle=0;
    wave=0; lives=3;
    for (auto& r:rocks) r={};
    for (auto& s:shots) s={};
    spawn();
}
void Game::step() {
    if (guard) --guard;
    if (bot) {
        float best=1e6f;
        for (const auto& r:rocks) if (r.r) {
            float d=sq(r.x-px)+sq(r.y-py);
            if (d>=best) continue;
            best=d;
            float time=sqrtf(d)/4.3f;
            angle=atan2f(r.y+r.vy*time-py,r.x+r.vx*time-px);
        }
    } else {
        angle+=(int(B)-int(A))*.088f;
        vx=(vx+tx*.105f)*.965f;
        vy=(vy+ty*.105f)*.965f;
    }
    px+=vx; py+=vy; wrap(px,py);
    if (tick%12==1) for (auto& s:shots) if (!s.life) {
        s={px,py,4.3f*cosf(angle),4.3f*sinf(angle),42};
        break;
    }
    for (auto& s:shots) if (s.life) {
        s.x+=s.vx; s.y+=s.vy; wrap(s.x,s.y); --s.life;
    }
    int count=0;
    for (auto& r:rocks) if (r.r) {
        ++count;
        r.x+=r.vx; r.y+=r.vy; wrap(r.x,r.y);
        if (!guard && sq(r.x-px)+sq(r.y-py)<sq(r.r+4.f)) {
            if (--lives==0) { finish(); return; }
            guard=85; px=120; py=73; vx=vy=0;
        }
        for (auto& s:shots) if (s.life && sq(s.x-r.x)+sq(s.y-r.y)<sq(float(r.r))) {
            s.life=0; score+=r.r==15?20:50;
            if (r.r==15) {
                r.r=7;
                for (auto& fragment:rocks) if (!fragment.r) {
                    fragment={r.x,r.y,r.vx+.72f,r.vy-.55f,7};
                    break;
                }
                r.vx-=.72f; r.vy+=.55f;
            } else r.r=0;
            break;
        }
    }
    if (!count) {
        if (wave==4) finish(true);
        else spawn();
    }
}
void Game::draw() {
    stars(0);
    int id=0;
    for (auto& r:rocks) {
        ++id;
        if (!r.r) continue;
        int a=0,b=0;
        for (int j=0;j<=10;j++) {
            float f=j*.62831853f+tick*.014f*(id%2?1:-1);
            float radius=r.r*(.75f+((id*17+(j%10)*37)%13)*.028f);
            int x=int(r.x+radius*cosf(f)),y=int(r.y+radius*sinf(f));
            if (j) line(a,b,x,y,r.r==15?cyan:gold);
            a=x; b=y;
        }
        line(int(r.x)-3,int(r.y),int(r.x),int(r.y)+2,rgb(68,109,144));
    }
    for (auto s:shots) if (s.life) line(int(s.x),int(s.y),int(s.x-s.vx),int(s.y-s.vy),pink);
    int x=int(px),y=int(py);
    if (guard && tick%12<8) disc(x,y,11,rgb(88,80,170),false);
    float u=cosf(angle),v=sinf(angle);
    for (int k:{-1,1}) {
        int a=x+int(-6*u+5*k*v),b=y+int(-6*v-5*k*u);
        line(x+int(9*u),y+int(9*v),a,b,white);
        line(a,b,x-int(3*u),y-int(3*v),cyan);
    }
    line(x-int(4*u),y-int(4*v),x-int((7+tick%4)*u),y-int((7+tick%4)*v),gold);
    text(5,126,"WAVE",white); number(25,126,wave,cyan);
    for (int i=0;i<lives;i++) disc(231-8*i,128,2,green);
}
}
