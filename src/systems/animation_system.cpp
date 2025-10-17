#include "animation_system.hpp"
#include "tiny_ecs_registry.hpp"
#include <algorithm>

using namespace GameConfig;

extern ECSRegistry registry;
AnimationSystem::AnimationSystem() {}

void AnimationSystem::update_animation(float elapsed_ms) {
    for (uint i = 0; i < registry.spriteSheets.size(); ++i) {
        Entity e = registry.spriteSheets.entities[i];
        SpriteSheet& ss = registry.spriteSheets.components[i];

        if (!ss.playing) {
        }
        else {
            ss.acc_ms += elapsed_ms;
            const float frame_ms = 1000.f / std::max(1.f, ss.fps);

            while (ss.acc_ms >= frame_ms) {
                ss.acc_ms -= frame_ms;
                ss.cur += ss.dir;

                if (ss.cur > ss.endFrame) {
                    if (ss.pingpong) {
                        ss.cur = ss.endFrame - 1;
                        ss.dir = -1;
                    }
                    else if (ss.loop) {
                        ss.cur = ss.startFrame;
                    }
                    else {
                        ss.cur = ss.endFrame;
                        ss.playing = false;
                        break;
                    }
                }
                else if (ss.cur < ss.startFrame) {
                    if (ss.pingpong) {
                        ss.cur = ss.startFrame + 1;
                        ss.dir = 1;
                    }
                    else if (ss.loop) {
                        ss.cur = ss.endFrame;
                    }
                    else {
                        ss.cur = ss.startFrame;
                        ss.playing = false;
                        break;
                    }
                }
            }
        }

        const int cols = std::max(1, ss.cols);
        const int rows = std::max(1, ss.rows);
        const int f = std::max(ss.startFrame, std::min(ss.cur, ss.endFrame));

        int cx = f % cols;
        int cy = f / cols; 

        SubtextureUV st;
        st.uvScale = { 1.f / cols, 1.f / rows };
        st.uvOffset = { cx * st.uvScale.x, cy * st.uvScale.y };

        if (registry.subtextureUVs.has(e)) {
            registry.subtextureUVs.get(e) = st;
        }
        else {
            registry.subtextureUVs.emplace(e, st);
        }
    }
}
