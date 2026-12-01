#include "Objects/Monster.hpp"
#include "Time.hpp"
#include "RenderWindow.hpp"
#include <iostream>
#include "Modules/Game/Module.hpp"
#include "DebugLog.hpp"
#include "ShadersManager.hpp"


MonsterPrefab::MonsterPrefab(std::wstring name, sf::Vector2i origin, int stepSize, std::shared_ptr<Collider> collider, std::weak_ptr<Anubis::Model3D> model) : GameObject(name, origin, collider, model) {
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

	if (_state == MonsterState::Moving) {

		float interval = 0.125f;
		float moveSpeed = 32.0f;

		if (!_model->_animations.empty()) {
			float stepLength = (float)std::dynamic_pointer_cast<MonsterPrefab>(_prefab.lock())->_stepSize / 4.0f;
			float moveStep = 32.f / 2.0f / stepLength;
			moveSpeed = moveStep / interval * 0.5f;
			float duration = _model->_animations[0]._duration;

			_model->_player._index = 0;
			_model->_player._loop = true;
			_model->_player._speed = duration / (4.0f * interval) * 0.5f;
		}

		float dt = Anubis::deltaTime.asSeconds();

		// new target after a short rest
		if (_path->isEmpty()) {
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

		// stop the animation when standing
		if (_path->isEmpty()) {
			if (_model->_isAnimating) {
				_model->_player._time = 0.0f;
				_model->updateAnimation(0.0f);
				_model->_isAnimating = false;
			}
		}
		else
			_model->_isAnimating = true;

		_model->_position.x = _position.x;
		_model->_position.y = Game::module->_map->getHeight(_position.x, _position.y);
		_model->_position.z = _position.y;
	}

	sf::IntRect colliderRect;
	if (_prefab.lock()->getCollider()->_type == ColliderType::Rectangular) {
		std::shared_ptr<RectangularCollider> c = std::dynamic_pointer_cast<RectangularCollider>(_prefab.lock()->getCollider());
		colliderRect = c->_rect;
		colliderRect.position += sf::Vector2i(_position);
	}
	else {
		std::shared_ptr<CircularCollider> c = std::dynamic_pointer_cast<CircularCollider>(_prefab.lock()->getCollider());
		colliderRect = sf::IntRect(sf::Vector2i(_position.x - c->_radiusX, _position.y - c->_radiusY), sf::Vector2i(2 * c->_radiusX, 2 * c->_radiusY));
	}

	if (_model) {
		_model->update();
	}
}
