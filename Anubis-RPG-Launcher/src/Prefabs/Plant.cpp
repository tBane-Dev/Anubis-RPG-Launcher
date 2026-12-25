#include "Prefabs/Plant.hpp"
#include "3D/Mesh3D.hpp"

namespace Prefabs {
	Plant::Plant(int id, std::wstring name, PlantType type, int count, sf::Color bottomColor, sf::Color topColor, float width, float height, float bend) : Object() {
		
		_type = ObjectType::Plant;

		_id = id;
		_name = name;
		_plantType = type;
		_count = count;
		_bottomColor = bottomColor;
		_topColor = topColor;
		_bend = bend;
		_width = width;
		_height = height;

		_texture = Anubis::generateGrassTexture(bottomColor, topColor);
		_headTexture = nullptr;

		if (_plantType == PlantType::Reed) {
			_texture = Anubis::generateReedTexture(bottomColor, topColor);
			_headTexture = Anubis::generateReedHeadTexture();
		}
	}

	Plant::~Plant() {

	}

	std::wstring Plant::getName() {
		return _name;
	}
}