#pragma once
#include <SFML/Graphics.hpp>
#include "TexturesManager.hpp"

namespace Anubis {

	extern std::shared_ptr<Texture> noise;
	extern std::shared_ptr<sf::Image> noise_image;

	// value 0 - 1 of the noise for a point of the world (channel 0 = r, 1 = g, 2 = b, 3 = a)
	float getNoise(float x, float z, int channel);

}