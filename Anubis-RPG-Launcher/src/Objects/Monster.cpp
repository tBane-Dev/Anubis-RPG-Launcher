#include "Objects/Monster.hpp"
#include "Time.hpp"
#include "RenderWindow.hpp"
#include <iostream>
#include "Modules/Game/Module.hpp"
#include "DebugLog.hpp"
#include "ShadersManager.hpp"


MonsterPrefab::MonsterPrefab(std::wstring name, int stepSize, std::weak_ptr<Anubis::Model3D> model) : GameObject(name, model) {
	_type = ObjectType::Monster;
	_stepSize = stepSize;

	
}

MonsterPrefab::~MonsterPrefab() {

}

Monster::Monster(std::weak_ptr<GameObject> prefab) : PlacedGameObject(prefab) {

	_type = ObjectType::Monster;

	_state = MonsterState::Moving;

	_basePosition = sf::Vector2f(0.0f, 0.0f);
	
	_angle = 0.0f;
	_timer = 0.0f;

	_path = std::make_shared<Game::Path>();
	_path->_onlyExplored = false;
	_path->setStartPoint(_position);
	_path->setEndPoint(_position);
	_path->generatePath();
}

Monster::~Monster() {

}

sf::Vector2f Monster::getPosition() {
	return _position;
}

void Monster::setPosition(sf::Vector2f position) {
	PlacedGameObject::setPosition(position);

	_basePosition = position;

	_path->setStartPoint(_position);
	_path->setEndPoint(_position);
	_path->generatePath();
}

void Monster::update() {

	if (!_model)
		return;

	float dt = Anubis::deltaTime.asSeconds();
	float interval = 0.125f;

	if (_state == MonsterState::Idle) {

		int idleIndex = _model->getAnimation(L"Idle");
		if (idleIndex >= 0 && _model->_player._index != idleIndex) {
			_model->playAnimation(idleIndex, true);
			_model->_player._speed = 1.0f;
		}

		// new target after a short rest
		_timer -= dt;

		if (_timer <= 0.0f) {
			float r = 16.0f * (float)Game::Tile::tileSize;
			sf::Vector2f endPoint = _basePosition;
			endPoint.x += ((float)rand() / (float)RAND_MAX * 2.0f - 1.0f) * r;
			endPoint.y += ((float)rand() / (float)RAND_MAX * 2.0f - 1.0f) * r;

			_path->setStartPoint(_position);
			_path->setEndPoint(endPoint);
			_path->generatePath();
			_timer = 1.0f + (float)(rand() % 300) / 100.0f;

			if (!_path->isEmpty())
				_state = MonsterState::Moving;
		}
	}
	else if (_state == MonsterState::Moving) {

		float moveSpeed = 32.0f;

		int walkIndex = _model->getAnimation(L"Walk");
		if (walkIndex >= 0) {
			float stepLength = (float)std::dynamic_pointer_cast<MonsterPrefab>(_prefab.lock())->_stepSize / 4.0f;
			float moveStep = 32.f / 2.0f / stepLength;
			moveSpeed = moveStep / interval * 0.5f;

			if (_model->_player._index != walkIndex)
				_model->playAnimation(walkIndex, true);

			_model->_player._speed = _model->_animations[walkIndex]._duration / (4.0f * interval) * 0.5f;
		}

		// move
		float distance = moveSpeed * dt;
		float targetAngle = _angle;
		int guard = 0;

		while (distance > 0.0f && guard < 16 && !_path->isEmpty()) {
			guard++;

			sf::Vector2f target = _path->getCurrentPoint();
			sf::Vector2f diff = target - _position;
			float length = std::sqrt(diff.x * diff.x + diff.y * diff.y);

			if (length > 0.001f)
				targetAngle = std::atan2(diff.x, diff.y);

			if (length <= distance) {
				_position = target;
				distance -= length;
				_path->nextPoint();
			}
			else {
				_position += diff / length * distance;
				distance = 0.0f;
			}
		}

		// turn
		float turnSpeed = 8.0f;
		float delta = targetAngle - _angle;
		while (delta > 3.14159265f) delta -= 2.0f * 3.14159265f;
		while (delta < -3.14159265f) delta += 2.0f * 3.14159265f;

		float turnStep = turnSpeed * dt;
		if (std::abs(delta) <= turnStep)
			_angle = targetAngle;
		else
			_angle += (delta > 0.0f) ? turnStep : -turnStep;

		_model->_rotation = Anubis::Quaternion{
			std::cos(_angle * 0.5f),
			0.0f,
			std::sin(_angle * 0.5f),
			0.0f
		};

		// end of the path - rest
		if (_path->isEmpty())
			_state = MonsterState::Idle;
	}

	_model->_position.x = _position.x;
	_model->_position.y = Game::module->_map->getHeight(_position.x, _position.y);
	_model->_position.z = _position.y;

	_model->update();
}