#pragma once
#include <SFML/Graphics.hpp>
#include "Objects/Object.hpp"
#include "ModelsManager.hpp"
#include "3D/Model3D.hpp"

namespace Prefabs {
	class GameObject : public Object {
	public:
		std::wstring _name;
		std::weak_ptr<Anubis::Model3D> _model;

		GameObject(std::wstring name, std::weak_ptr<Anubis::Model3D> model);
		GameObject(std::wstring name);
		virtual ~GameObject();

		std::wstring getName();
		std::shared_ptr<Anubis::Model3D> getModel();
	};
}
