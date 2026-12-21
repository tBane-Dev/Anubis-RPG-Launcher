#include "Objects/Player.hpp"
#include "Time.hpp"
#include "RenderWindow.hpp"
#include <iostream>
#include "Modules/Game/Module.hpp"
#include "DebugLog.hpp"
#include "ShadersManager.hpp"
#include "Prefabs/Monster.hpp" // TO-DO - to remove


Player::Player(std::weak_ptr<Prefabs::GameObject> prefab) : PlacedGameObject(prefab) {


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

	if (Anubis::render_window->hasFocus()) {
		if (sf::Mouse::isButtonPressed(sf::Mouse::Button::Left) && Game::module->_cursor_on_map->_isOnTerrain) {
			sf::Vector3f world = Game::module->_cursor_on_map->_worldPosition;
			sf::Vector2f endPoint = sf::Vector2f(world.x, world.z);
			sf::Vector2f change = endPoint - _path->getEndPoint();

			if (change.x * change.x + change.y * change.y > 64.0f) {
				_path->setStartPoint(_position);
				_path->setEndPoint(endPoint);
				_path->generatePath();
				_pathCheckTimer = 0.0f;
			}
		}
	}

	if (_state == PlayerState::Moving) {

		float moveSpeed = 64.0f;

		int walkIndex = _model->getAnimation(L"Walk");
		if (walkIndex >= 0 && !_path->isEmpty()) {
			std::shared_ptr<Prefabs::Monster> prefab = std::dynamic_pointer_cast<Prefabs::Monster>(_prefab.lock());
			float stepLength = (float)prefab->_stepSize;
			float cycleTime = 2.0f * stepLength / moveSpeed;

			if (_model->_player._index != walkIndex)
				_model->playAnimation(walkIndex, true);

			_model->_player._speed = _model->_animations[walkIndex]._duration / cycleTime;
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
			int idleIndex = _model->getAnimation(L"Idle");
			if (idleIndex >= 0 && _model->_player._index != idleIndex) {
				_model->playAnimation(idleIndex, true);
				_model->_player._speed = 1.0f;
			}
		}

		_model->_position.x = _position.x;
		_model->_position.y = Game::module->_map->getHeight(_position.x, _position.y);
		_model->_position.z = _position.y;

	}
}