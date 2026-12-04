#pragma once
#include "Objects/Nature.hpp"

Nature::Nature(std::weak_ptr<Prefabs::GameObject> prefab) : PlacedGameObject(prefab) {
	_type = ObjectType::Nature;
}

Nature::~Nature() {

}