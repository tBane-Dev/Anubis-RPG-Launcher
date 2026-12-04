#include "Prefabs/Monster.hpp"

namespace Prefabs {
	Monster::Monster(std::wstring name, int stepSize, std::weak_ptr<Anubis::Model3D> model) : GameObject(name, model) {
		_type = ObjectType::Monster;
		_stepSize = stepSize;
	}

	Monster::~Monster() {

	}

}
