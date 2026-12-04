#pragma once
#include <SFML/Graphics.hpp>
#include "Prefabs/GameObject.hpp"
#include "Objects/PlacedGameObject.hpp"

namespace Game {
	class Nature : public PlacedGameObject {
	public:

		Nature(std::weak_ptr<Prefabs::GameObject> prefab);
		~Nature();
	};
}