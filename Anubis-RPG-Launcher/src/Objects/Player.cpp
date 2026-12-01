#include "Objects/Player.hpp"
#include "Time.hpp"
#include "RenderWindow.hpp"
#include <iostream>
#include "Modules/Game/Module.hpp"
#include "DebugLog.hpp"
#include "ShadersManager.hpp"
#include "Objects/Monster.hpp" // TO-DO - to remove


Player::Player(std::weak_ptr<GameObject> prefab) : PlacedGameObject(prefab) {


	_type = ObjectType::Player;
	_state = PlayerState::Moving;

	_angle = 0.0f;
	_pathCheckTimer = 0.0f;

	_visibilityRadius = 384.0f * 2.0f;

	_path = std::make_shared<Game::Path>();
	_path->setStartPoint(_position);
	_path->setEndPoint(_position);
	_path->generatePath();

}

Player::~Player() {

}

void Player::setPosition(sf::Vector2f position) {
	_position = position;

	if (_model) {
		_model->_position.x = _position.x;
		_model->_position.z = _position.y;
		_model->_position.y = Game::module->_map->getHeight(_position.x, _position.y);
	}

	if (_path) {
		_path->setStartPoint(_position);
		_path->setEndPoint(_position);
		_path->generatePath();
	}
}

void Player::update() {

	// update 
	if (!_model) return;

	_model->update();

	if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left) && Game::module->_cursor_on_map->_isOnTerrain) {
		sf::Vector3f world = Game::module->_cursor_on_map->_worldPosition;
		sf::Vector2f endPoint = sf::Vector2f(world.x, world.z);
		sf::Vector2f change = endPoint - _path->getEndPoint();

		if (change.x * change.x + change.y * change.y > 64.0f) {
			_path->setStartPoint(_position);
			_path->setEndPoint(endPoint);
			_path->generatePath();
			_pathCheckTimer = 0.0f;

			if (!_model->_isAnimating) {
				_model->_player._time = 0.0f;
				_model->_player._index = 0;
				_model->updateAnimation(0.0f);
				_model->_isAnimating = true;
			}
		}
	}

	if (_state == PlayerState::Moving) {

		float interval = 0.125f;
		float moveSpeed = 32.0f;

		if (!_model->_animations.empty()) {
			float speedFactor = 2.0f;
			float stepLength = (float)std::dynamic_pointer_cast<MonsterPrefab>(_prefab.lock())->_stepSize / 4.0f;
			float moveStep = 32.f / 2.0f / stepLength;
			moveSpeed = moveStep / interval * 0.5f * speedFactor;
			float duration = _model->_animations[0]._duration;

			_model->_player._index = 0;
			_model->_player._loop = true;
			_model->_player._speed = duration / (4.0f * interval) * 0.5f * speedFactor;
		}

		float dt = Anubis::deltaTime.asSeconds();

		// new obstacles discovered on the way
		_pathCheckTimer += dt;
		if (!_path->isEmpty() && _pathCheckTimer > 0.25f) {
			_pathCheckTimer = 0.0f;
			_path->collectObstacles();

			if (!_path->canWalk(_position, _path->getCurrentPoint())) {
				_path->setStartPoint(_position);
				_path->generatePath();
			}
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
		float turnSpeed = 10.0f;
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

		if (_path->isEmpty()) {
			if (_model->_isAnimating) {
				_model->_player._time = 0.0f;
				_model->updateAnimation(0.0f);
				_model->_player._index = -1;
				_model->_isAnimating = false;
			}
		}
		else
			_model->_isAnimating = true;

		_model->_position.x = _position.x;
		_model->_position.y = Game::module->_map->getHeight(_position.x, _position.y);
		_model->_position.z = _position.y;

	}
}