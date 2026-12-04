#pragma once
#include "Objects/PlacedGameObject.hpp"
#include "Modules/Game/Map/Path.hpp"

enum class PlayerState { Idle, Moving, Attacking };
enum class PlayerDirection { Down, Left, Right, Up };

class Player : public PlacedGameObject {
public:

	PlayerState _state;
	float _angle;
	float _pathCheckTimer;
	float _visibilityRadius;

	std::shared_ptr<Game::Path> _path;

	Player(std::weak_ptr<Prefabs::GameObject> prefab);
	~Player();

	virtual void setPosition(sf::Vector2f position);

	virtual void update();
};