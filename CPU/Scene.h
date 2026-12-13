// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <stdint.h>
#include <memory>
#include "Config.h"

namespace nature {
class Scene {
public:
    bool begin(int width,int height);
    void update(uint32_t dt);
    void trigger() { mode_=(mode_+1)%3; }
    void togglePause() { paused_=!paused_; }
    void nextTheme() { theme_=(theme_+1)%3; }
    int width() const { return w_; }
    int height() const { return h_; }
    size_t memoryBytes() const { return sizeof(*this)+240*135*2; }
    void composeRows(int y,int count,uint16_t* out,bool swap=false) const;

private:
    int w_=0,h_=0,theme_=0;
    bool paused_=false;
    uint32_t clock_=0;
    int mode_=0;
    std::unique_ptr<uint16_t[]> pixels_;
    void draw(float t,int mode);
    void add(int x,int y,int r,int g,int b);
    void glow(int x,int y,int radius,int r,int g,int b);
};
}
