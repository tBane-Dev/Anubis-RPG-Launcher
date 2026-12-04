#pragma once
#include "Prefabs/Nature.hpp"

namespace Prefabs {
	Nature::Nature(std::wstring name, std::weak_ptr<Anubis::Model3D> model) : GameObject(name, model) {
		_type = ObjectType::Nature;
	}

	Nature::~Nature() {

	}
}