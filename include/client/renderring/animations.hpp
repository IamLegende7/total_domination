#pragma once

#include <SDL3/SDL_stdinc.h>
#include <cmath>

namespace Animations {
    class Bezier {
        private:
            Sint32* x;
            Sint32* y;
            Sint32 initial_x, initial_y;
            Sint32 end_x, end_y;
            float p1, p2;
            Sint32 duration;
            Sint32 passed_steps = 0;
        
        public:
            Bezier(Sint32* x, Sint32* y, Sint32 end_x, Sint32 end_y, float p1, float p2, Sint32 duration): x(x), y(y), initial_x(*x), initial_y(*y), end_x(end_x), end_y(end_y), p1(p1), p2(p2), duration(duration) {};

            void step(Sint32 step_size = 1) {
                passed_steps = std::min(passed_steps+step_size, duration);
                if (duration == 0) {
                    passed_steps = duration;
                    *x = end_x;
                    *y = end_y;
                } else {
                    float t = static_cast<float>(passed_steps) / duration;
                    float progress = 3*std::pow(1-t, 2)*t*p1 + 3*(1-t)*std::pow(t, 2)*p2 + std::pow(t, 3);
                    //LOG(LogLevel::Debug, "Progress: %.2f", progress);
                    *x = static_cast<Sint32>(initial_x + (static_cast<float>(end_x) - initial_x)*progress);
                    *y = static_cast<Sint32>(initial_y + (static_cast<float>(end_y) - initial_y)*progress);
                }
            };

            bool is_done() {
                return (passed_steps >= duration);
            };
    };
}