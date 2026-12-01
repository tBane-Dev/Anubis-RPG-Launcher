#pragma once
#include "RenderWindow.hpp"
#include "SFML/Graphics.hpp"
#include "Modules/Game/Map/Map.hpp"

namespace Game {

	struct Obstacle {
		sf::Vector2f _position;
		float _radius;
	};

	class Path {
	public:
		sf::Vector2f _startPoint;
		sf::Vector2f _endPoint;
		std::vector<sf::Vector2f> _pathPoints;
		std::vector<Obstacle> _obstacles;
		float _agentRadius;
		bool _onlyExplored;

		Path();
		~Path();
		void setStartPoint(sf::Vector2f point);
		void setEndPoint(sf::Vector2f point);
		bool isEmpty();
		sf::Vector2f getCurrentPoint();
		sf::Vector2f getEndPoint();
		void collectObstacles();
		bool isInsideObstacle(sf::Vector2f point);
		bool canWalk(sf::Vector2f from, sf::Vector2f to);
		void generatePath();
		void nextPoint();
		void draw();
	};
}
