#include "Noise.hpp"
#include "DebugLog.hpp"

namespace Anubis {
	std::shared_ptr<Texture> noise = nullptr;
	std::shared_ptr<sf::Image> noise_image = nullptr;

	float getNoise(float x, float z, int channel) {
		// value 0 - 1 of the noise for a point of the world (channel 0 = r, 1 = g, 2 = b, 3 = a)

		if (!noise_image) {
			DebugError(L"Can't load the noise");
		}

		int w = (int)noise_image->getSize().x;
		int h = (int)noise_image->getSize().y;

		if (w == 0 || h == 0)
			return 0.5f;

		int px = ((int)(x * 0.5f) % w + w) % w;
		int py = ((int)(z * 0.5f) % h + h) % h;

		sf::Color color = noise_image->getPixel(sf::Vector2u((unsigned int)px, (unsigned int)py));
		int value = color.r;
		if (channel == 1) value = color.g;
		if (channel == 2) value = color.b;
		if (channel == 3) value = color.a;

		return std::clamp(float(value - 75) / 106.f, 0.f, 1.f);
	}
}
