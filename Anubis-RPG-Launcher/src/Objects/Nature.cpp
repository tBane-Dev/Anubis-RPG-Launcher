#pragma once
#include "Objects/Nature.hpp"

NaturePrefab::NaturePrefab(std::wstring name, std::weak_ptr<Anubis::Model3D> model) : GameObject(name, model) {
	_type = ObjectType::Nature;
}

NaturePrefab::~NaturePrefab() {

}

Nature::Nature(std::weak_ptr<GameObject> prefab) : PlacedGameObject(prefab) {
	_type = ObjectType::Nature;
}

Nature::~Nature() {

}