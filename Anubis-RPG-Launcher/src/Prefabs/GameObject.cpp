#pragma once
#include "Prefabs/GameObject.hpp"
#include "RenderWindow.hpp"

namespace Prefabs {
	GameObject::GameObject(std::wstring name, std::weak_ptr<Anubis::Model3D> model) : Object()
	{
		_name = name;
		_model = model;
	}

	GameObject::GameObject(std::wstring name) : Object()
	{
		_name = name;
		_model = std::weak_ptr<Anubis::Model3D>();
	}

	GameObject::~GameObject() {

	}

	std::wstring GameObject::getName() {
		return _name;
	}

}