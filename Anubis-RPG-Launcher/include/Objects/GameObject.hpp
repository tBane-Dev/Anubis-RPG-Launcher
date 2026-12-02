#pragma once
#include "Objects/Object.hpp"
#include "ModelsManager.hpp"
#include "3D/Model3D.hpp"

class GameObject : public Object {
public:
	std::wstring _name;
	std::weak_ptr<Anubis::Model3D> _model;

	GameObject(std::wstring name, std::weak_ptr<Anubis::Model3D> modelr);
	GameObject(std::wstring name);
	virtual ~GameObject();

	std::wstring getName();
	std::shared_ptr<Anubis::Model3D> getModel();
};