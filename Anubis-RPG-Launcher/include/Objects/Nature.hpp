#pragma once
#include <SFML/Graphics.hpp>
#include "Objects/GameObject.hpp"
#include "Objects/PlacedGameObject.hpp"

class NaturePrefab : public GameObject {
public:
	NaturePrefab(std::wstring name, std::weak_ptr<Anubis::Model3D> model);
	~NaturePrefab();
};

class Nature : public PlacedGameObject {
public:

	Nature(std::weak_ptr<GameObject> prefab);
	~Nature();
};