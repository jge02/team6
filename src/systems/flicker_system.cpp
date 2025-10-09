#include <cmath>
#include "flicker_system.hpp"
#include "tiny_ecs_registry.hpp"

using namespace GameConfig;


extern ECSRegistry registry;
FlickerSystem::FlickerSystem() {}

void FlickerSystem::update_flicker(float elapsed_ms) {
	for (size_t i = 0; i < registry.flickerOpacities.size(); ++i) {
		FlickerOpacity& f = registry.flickerOpacities.components[i];
		if (!f.enabled) continue;

		f.elapsed_ms += elapsed_ms;

		float t = (f.elapsed_ms / f.period_ms) * 6.2831853f;
		float s = 0.5f * (sinf(t) + 1.0f); // [0,1]
		f.alpha = f.minimum_alpha + (f.maximum_alpha - f.minimum_alpha) * s;
	}
}
