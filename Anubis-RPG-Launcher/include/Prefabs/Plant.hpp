#pragma once
#include <SFML/Graphics.hpp>
#include "Objects/Object.hpp"
#include "TexturesManager.hpp"

namespace Prefabs {

	enum class PlantType { Grass, Reed };

	class Plant : public Object {
	public:
		int _id = 0;
		std::wstring _name;
		PlantType _plantType;
		sf::Color _bottomColor;
		sf::Color _topColor;
		int _count;
		float _width;
		float _height;
		float _bend;
		std::shared_ptr<Anubis::Texture> _texture;
		std::shared_ptr<Anubis::Texture> _headTexture;

		Plant(int id, std::wstring name, PlantType type, int count, sf::Color bottomColor, sf::Color topColor, float width = 1.0f, float height = 1.0f, float bend = 1.0f);
		~Plant();

		std::wstring getName();
	};
}