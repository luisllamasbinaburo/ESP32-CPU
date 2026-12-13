// SPDX-License-Identifier: Apache-2.0
#include "Scene.h"
#include <math.h>
#include <stdlib.h>
#include <algorithm>
#include <new>

namespace nature {
constexpr int W=240,H=135;
constexpr float tau=6.283185307f;
static int sat(int n) { return n<0?0:n>255?255:n; }
static uint16_t rgb(int r,int g,int b) {
    return uint16_t((sat(r)>>3)<<11 | (sat(g)>>2)<<5 | (sat(b)>>3));
}
static uint32_t hash(uint32_t n) {
    n^=n>>16; n*=0x7feb352du; n^=n>>15; n*=0x846ca68bu; return n^(n>>16);
}
bool Scene::begin(int w,int h) {
    if (w< W/2 || w>2*W || h<H/2 || h>2*H) return false;
    pixels_.reset(new(std::nothrow) uint16_t[W*H]);
    if (!pixels_) return false;
    w_=w; h_=h; clock_=0; theme_=config::InitialTheme%3; paused_=false;
    mode_=config::InitialMode%3;
    update(0);
    return true;
}
void Scene::update(uint32_t dt) {
    if (!paused_) {
        clock_=(clock_+dt%240000)%240000;
    }
    draw(clock_*.001f,mode_);
}
void Scene::add(int x,int y,int r,int g,int b) {
    if (unsigned(x)>=W || unsigned(y)>=H) return;
    auto& c=pixels_[y*W+x];
    c=rgb((c>>11)*8+r,((c>>5)&63)*4+g,(c&31)*8+b);
}
void Scene::glow(int x,int y,int radius,int r,int g,int b) {
    int rr=radius*radius;
    for (int j=-radius;j<=radius;j++) for (int i=-radius;i<=radius;i++) {
        int f=rr-i*i-j*j;
        if (f<=0) continue;
        int a=f*256/rr;
        a=a*a/256;
        add(x+i,y+j,r*a/256,g*a/256,b*a/256);
    }
}
void Scene::composeRows(int y,int count,uint16_t* out,bool swap) const {
    if (!out || y<0 || y>=h_ || count<1 || count>h_-y) return;
    for (int j=y;j<y+count;j++) {
        const auto* row=pixels_.get()+(j*H/h_)*W;
        for (int i=0;i<w_;i++) {
            uint16_t c=row[i*W/w_];
            *out++=swap?uint16_t((c<<8)|(c>>8)):c;
        }
    }
}

// Tiny panel lettering adapted from ESP32-EnterpriseD.
static void label(uint16_t* buf,int x,int y,const char* s,uint16_t c,int scale=1) {
    static const uint16_t glyphs[]={
        075557,026227,071747,071717,055711,074717,074757,071111,075757,075717,
        027575,065656,074447,065556,074647,074644,074557,055755,072227,011157,
        055655,044447,057755,057775,075557,075744,075573,075765,074717,072222,
        055557,055552,055775,055255,055222,071247
    };
    for (;*s;s++,x+=4*scale) {
        int n=*s>='0' && *s<='9'?*s-'0':*s>='A' && *s<='Z'?*s-'A'+10:-1;
        if (n<0) continue;
        for (int j=0;j<5*scale;j++) for (int i=0;i<3*scale;i++)
            if (glyphs[n] & (1<<(14-3*(j/scale)-i/scale))) buf[(y+j)*W+x+i]=c;
    }
}

void Scene::draw(float t,int mode) {
    auto signal=[this](int v){return theme_==0?rgb(v/6,v*4/5,v):theme_==1?rgb(v/4,v,v*2/3):rgb(v,v/2,v/7);};
    auto box=[this](int x,int y,int w,int h,uint16_t c) {
        for (int j=y;j<y+h;j++) std::fill_n(pixels_.get()+j*W+x,w,c);
    };
    auto metal=[](int v){return rgb(v,v*4/5,v/2);};
    for (int j=0;j<H;j++) for (int i=0;i<W;i++) {
        int l=9+int(hash(i+j*W)%8);
        pixels_[j*W+i]=rgb(l/3,l,l+10);
    }
    // A wave moves across the entire board, including the silicon.
    // The short vertical buses share the timing of the nearby side pins.
    const int period=mode==2?88:160;
    const int travel=int(clock_*(mode==2?132:80)/1000);
    auto phase=[&](int distance) {
        return (travel-distance+4*period)%period;
    };
    auto flash=[&](int x,int y,int radius,int v) {
        glow(x,y,radius,theme_==2?v:v/6,theme_==1?v:v*2/3,
             theme_==0?v:theme_==1?v*2/3:v/6);
    };
    int pinLight[4][17];
    for (int side=0;side<4;side++) for (int k=-8;k<=8;k++) {
        bool vertical=side>=2;
        int direction=side%2?1:-1;
        int len=vertical?24:67+int(hash(k+side*71)%12);
        int start=9+(8-abs(k))*2;
        int end=start+abs(k)*3;
        bool inward=mode==1?direction>0:mode==2?((k+side)&1)!=0:direction<0;
        // Nearby traces travel in little groups with a few leading scouts.
        int lag=abs(k)*3+int(hash(k+31)%11)+(k%4==0?44:0);
        if(vertical) lag+=14;
        int pinDistance=(inward?-42:42)+lag;
        int pulse=std::max(0,155-abs(phase(pinDistance-6)-6)*19);
        pinLight[side][k+8]=pulse;
        for (int j=0;j<=len;j++) {
            int offset=k*4+(k<0?-1:1)*std::max(0,std::min(j,end)-start);
            int x=120+(vertical?offset:direction*(40+j));
            int y=67+(vertical?direction*(40+j):offset);
            int distance=(inward?-1:1)*(40+j)+lag;
            int tail=phase(distance);
            int echo=phase(distance+76);
            int light=std::max(0,218-tail*12)+std::max(0,142-echo*15);
            pixels_[y*W+x]=signal(65+light);
            if (j==len) {
                box(x-1,y-1,3,3,metal(162+light/3));
                box(x,y,1,1,0);
            }
            if (tail<2 || echo==0) {
                flash(x,y,tail<2?7:4,tail<2?109:86);
                add(x,y,198,231,236);
            }
        }
    }
    // Surface-mount components along the four corners.
    for (int q=0;q<4;q++) for (int k=0;k<5;k++) {
        int x=(q&1?171:48)+k*5,y=q>=2?116:7;
        box(x,y,3,11,rgb(126,149,156));
        box(x,y+2,3,7,rgb(41,49,59));
        box(x,y+3,1,5,rgb(85,88,84));
    }
    for (int i=-8;i<=8;i++) for (int s:{-1,1}) {
        for (int a=36;a<=42;a++) {
            int v=227-abs(a-40)*34;
            box(120+a*s,66+i*4,1,3,metal(v));
            box(119+i*4,67+a*s,3,1,metal(v));
        }
    }
    // Ceramic socket and illuminated blocks of the stylized silicon die.
    for (int r=37;r>=30;r--) {
        int v=r==37?132:r==35?36:r==32?110:52;
        box(120-r,67-r,2*r+1,2*r+1,rgb(v,v+4,v+12));
    }
    box(90,37,61,61,signal(185));
    box(91,38,59,59,rgb(6,14,30));
    for (int row=0;row<6;row++) for (int col=0;col<6;col++) {
        int x=93+col*9+(col>=3?2:0),y=40+row*9+(row>=3?2:0);
        int dx=x+3-120,dy=y+3-67;
        int along=mode==0?dx:mode==1?-dx:abs(dx)+abs(dy);
        int d=along+abs(dy)*3/4+5;
        int wave=std::max(0,152-abs(phase(d-18)-18)*6);
        int echo=std::max(0,85-abs(phase(d+64)-12)*6);
        int f=68+wave+echo+int(15*sinf(t*tau*.5f+row+col));
        box(x,y,8,8,signal(f));
        for (int j=1;j<8;j+=2) box(x+1,y+j,6,1,signal(f/2));
        if (f>105) flash(x+3,y+3,10,(f-105)/2);
    }
    box(99,55,43,24,rgb(6,13,22));
    label(pixels_.get(),104,58,"CPU",rgb(223,247,255),3);
    box(101,75,39,1,signal(206));
    for (int s:{-1,1}) for (int d:{-1,1}) {
        int x=120+s*34,y=67+d*34;
        box(x-1,y-1,3,3,metal(220));
        box(x-1,y,3,1,metal(71));
    }
    // Light spills off the active pins and into the package.
    for(int side=0;side<4;side++) for(int k=-8;k<=8;k++) {
        int v=pinLight[side][k+8];
        int offset=side%2?39:-39;
        if(v) flash(120+(side<2?offset:k*4),67+(side<2?k*4:offset),8,v);
    }
}
}  // namespace nature
