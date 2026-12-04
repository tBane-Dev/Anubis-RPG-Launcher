#pragma once
#include <SFML/Graphics.hpp>
#include "Prefabs/GameObject.hpp"

namespace Prefabs {
	class Monster : public GameObject {
	public:
		int _stepSize;

		Monster(std::wstring name, int stepSize, std::weak_ptr<Anubis::Model3D> model);
		~Monster();
	};
}
