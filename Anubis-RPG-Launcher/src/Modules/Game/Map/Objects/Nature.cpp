#pragma once
#include "Modules/Game/Map/Objects/Nature.hpp"

namespace Game {
	Nature::Nature(std::weak_ptr<Prefabs::GameObject> prefab) : PlacedGameObject(prefab) {
		_type = ObjectType::Nature;
	}

	Nature::~Nature() {

	}
}