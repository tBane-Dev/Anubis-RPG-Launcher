#include "Objects/PlacedGameObject.hpp"
#include "RenderWindow.hpp"
#include "Modules/Game/Module.hpp"
#include "DebugLog.hpp"
#include "Theme.hpp"
#include "ShadersManager.hpp"
#include "Modules/Game/Map/Map.hpp"

PlacedGameObject::PlacedGameObject(std::weak_ptr<Prefabs::GameObject> prefab, bool play) : Object() {
	_prefab = prefab;
	_model = nullptr;


	if(_prefab.expired()) {
		_type = ObjectType::None;
	}
	else {
		_type = _prefab.lock()->_type;
		_model = std::make_shared<Anubis::Model3D>(*_prefab.lock()->_model.lock());
	}

	_position = sf::Vector2f(0.0f, 0.0f);

	_isSelected = false;

	_text = std::make_unique<sf::Text>(basicFont, (_prefab.expired()) ? L"Unknown" : _prefab.lock()->getName(), 14);
}

PlacedGameObject::~PlacedGameObject() {

}

sf::Vector2f PlacedGameObject::getPosition() {
	return _position;
}

void PlacedGameObject::setPosition(sf::Vector2f position) {
	_position = position;
	
	if (_model) {
		_model->_position.x = _position.x;
		_model->_position.z = _position.y;
		_model->_position.y = Game::module->_map->getHeight(_position.x, _position.y);
	}
}

void PlacedGameObject::update() {

	if (_model)
		_model->update();
}

