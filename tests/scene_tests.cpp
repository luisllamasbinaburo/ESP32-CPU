// SPDX-License-Identifier: Apache-2.0
#include "Scene.h"
#include <vector>
#include <cstdio>
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"Failed at %d: %s\n",__LINE__,#x); return 1; } } while(0)

int main() {
    for (int w : {240,320}) {
        int h=w*135/240;
        nature::Scene p,q;
        CHECK(!p.begin(0,0));
        CHECK(p.begin(w,h) && q.begin(w,h));
        p.trigger();
        p.update(400);
        std::vector<uint16_t> a(w*h),b(w*h),guard(w*h+2,1234);
        p.composeRows(0,h,a.data());
        q.update(400);
        q.composeRows(0,h,b.data());
        CHECK(a!=b);
        CHECK(q.begin(w,h));
        q.trigger();
        for (int i=0;i<8;i++) q.update(50);
        q.composeRows(0,h,b.data());
        CHECK(a==b);
        for (int y=0;y<h;y+=7)
            p.composeRows(y,h-y<7?h-y:7,guard.data()+1+y*w,true);
        CHECK(guard.front()==1234 && guard.back()==1234);
        for (int i=0;i<w*h;i++) CHECK(guard[i+1]==uint16_t((a[i]<<8)|(a[i]>>8)));
        p.togglePause();
        for (int i=1;i<=3;i++) {
            p.nextTheme(); p.update(500);
            p.composeRows(0,h,b.data());
            CHECK((a==b)==(i==3));
        }
        p.togglePause();
        p.update(950);
        p.composeRows(0,h,b.data());
        CHECK(a!=b);
        p.update(UINT32_MAX);
    }
}
