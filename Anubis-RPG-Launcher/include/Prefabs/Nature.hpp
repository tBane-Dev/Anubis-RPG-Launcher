#pragma once
#include <SFML/Graphics.hpp>
#include "Prefabs/GameObject.hpp"

namespace Prefabs {
	class Nature : public GameObject {
	public:
		Nature(std::wstring name, std::weak_ptr<Anubis::Model3D> model);
		~Nature();
	};
}