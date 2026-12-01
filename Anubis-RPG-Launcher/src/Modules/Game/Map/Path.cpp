#include "Modules/Game/Map/Path.hpp"
#include "ModulesManager.hpp"
#include "Modules/Game/Module.hpp"
#include "Modules/Game/Map/Map.hpp"
#include "Modules/Game/Map/Chunk.hpp"
#include <algorithm>
#include <cmath>

namespace Game {

	float pathDistance(sf::Vector2f a, sf::Vector2f b) {
		sf::Vector2f d = b - a;
		return std::sqrt(d.x * d.x + d.y * d.y);
	}

	Path::Path() {
		_startPoint = sf::Vector2f(0.0f, 0.0f);
		_endPoint = sf::Vector2f(0.0f, 0.0f);
		_pathPoints.clear();
		_obstacles.clear();
		_agentRadius = 16.0f;
		_onlyExplored = true;
	}

	Path::~Path() {

	}

	void Path::setStartPoint(sf::Vector2f point) {
		_startPoint = point;
	}

	void Path::setEndPoint(sf::Vector2f point) {
		_endPoint = point;
	}

	bool Path::isEmpty() {
		return _pathPoints.empty();
	}

	sf::Vector2f Path::getCurrentPoint() {
		if (_pathPoints.empty())
			return _endPoint;

		return _pathPoints.front();
	}

	sf::Vector2f Path::getEndPoint() {
		return _endPoint;
	}

	void Path::collectObstacles() {

		_obstacles.clear();

		std::shared_ptr<Map> map = Game::module->_map;
		if (!map) return;

		float margin = 256.0f;
		float minX = std::min(_startPoint.x, _endPoint.x) - margin;
		float minY = std::min(_startPoint.y, _endPoint.y) - margin;
		float maxX = std::max(_startPoint.x, _endPoint.x) + margin;
		float maxY = std::max(_startPoint.y, _endPoint.y) + margin;

		for (auto& chunk : map->_chunks) {
			sf::Vector2f chunkPosition = chunk->getWorldPosition();
			float size = chunk->getSize();

			if (chunkPosition.x > maxX || chunkPosition.y > maxY) continue;
			if (chunkPosition.x + size < minX || chunkPosition.y + size < minY) continue;

			for (auto& object : chunk->_gameObjectsOnMap) {
				if (!object || !object->_model) continue;
				if (object->_type == ObjectType::Player || object->_type == ObjectType::Monster) continue;
				if (_onlyExplored && !object->_model->_isExplored) continue;

				// flat and low models (grass tiles, paths, small grass) do not block
				float height = 0.0f;
				for (auto& mesh : object->_model->_meshes) {
					if (!mesh || !mesh->_geometry) continue;
					height = std::max(height, mesh->_geometry->_boundsMax.y - mesh->_geometry->_boundsMin.y);
				}

				if (height * object->_model->_scale < 24.0f)
					continue;

				Obstacle obstacle;
				obstacle._position = sf::Vector2f(object->_model->_position.x, object->_model->_position.z);
				obstacle._radius = object->_model->getRadius() + _agentRadius;
				_obstacles.push_back(obstacle);
			}
		}
	}

	bool Path::isInsideObstacle(sf::Vector2f point) {
		for (auto& obstacle : _obstacles) {
			sf::Vector2f d = point - obstacle._position;
			if (d.x * d.x + d.y * d.y < obstacle._radius * obstacle._radius)
				return true;
		}

		return false;
	}

	bool Path::canWalk(sf::Vector2f from, sf::Vector2f to) {

		sf::Vector2f line = to - from;
		float lengthSq = line.x * line.x + line.y * line.y;

		for (auto& obstacle : _obstacles) {
			sf::Vector2f toCenter = obstacle._position - from;
			float radiusSq = obstacle._radius * obstacle._radius;

			// the character can always walk out of an obstacle it stands in
			if (toCenter.x * toCenter.x + toCenter.y * toCenter.y < radiusSq)
				continue;

			float t = 0.0f;
			if (lengthSq > 0.0f)
				t = std::clamp((toCenter.x * line.x + toCenter.y * line.y) / lengthSq, 0.0f, 1.0f);

			sf::Vector2f closest = from + line * t - obstacle._position;
			if (closest.x * closest.x + closest.y * closest.y < radiusSq)
				return false;
		}

		return true;
	}

	void Path::generatePath() {

		_pathPoints.clear();

		if (!Game::module || !Game::module->_map)
			return;

		collectObstacles();

		bool endIsFree = !isInsideObstacle(_endPoint);

		// 1. straight line
		if (endIsFree && canWalk(_startPoint, _endPoint)) {
			_pathPoints.push_back(_endPoint);
			return;
		}

		// 2. points around the obstacles: 0 = start, 1 = end, then the points
		std::vector<sf::Vector2f> nodes;
		nodes.push_back(_startPoint);
		nodes.push_back(_endPoint);

		int pointsCount = 8;
		for (auto& obstacle : _obstacles) {
			for (int i = 0; i < pointsCount; i++) {
				float angle = (float)i * 2.0f * 3.14159265f / (float)pointsCount;
				sf::Vector2f point = obstacle._position + sf::Vector2f(std::cos(angle), std::sin(angle)) * (obstacle._radius * 1.15f);

				if (!isInsideObstacle(point))
					nodes.push_back(point);
			}
		}

		// 3. A* - between points that can see each other
		int count = (int)nodes.size();
		std::vector<float> cost(count, 1e30f);
		std::vector<int> parent(count, -1);
		std::vector<bool> open(count, false);
		std::vector<bool> closed(count, false);

		cost[0] = 0.0f;
		open[0] = true;

		int best = 0;
		float bestDistance = pathDistance(nodes[0], _endPoint);

		while (true) {
			int current = -1;
			float currentScore = 1e30f;

			for (int i = 0; i < count; i++) {
				if (!open[i]) continue;

				float score = cost[i] + pathDistance(nodes[i], _endPoint);
				if (score < currentScore) {
					currentScore = score;
					current = i;
				}
			}

			if (current < 0)
				break;

			if (current == 1) {
				best = 1;
				break;
			}

			open[current] = false;
			closed[current] = true;

			// the closest point to the end - here we stop if the end can not be reached
			float distance = pathDistance(nodes[current], _endPoint);
			if (distance < bestDistance) {
				bestDistance = distance;
				best = current;
			}

			for (int i = 1; i < count; i++) {
				if (closed[i]) continue;
				if (i == 1 && !endIsFree) continue;

				float newCost = cost[current] + pathDistance(nodes[current], nodes[i]);
				if (newCost >= cost[i]) continue;
				if (!canWalk(nodes[current], nodes[i])) continue;

				cost[i] = newCost;
				parent[i] = current;
				open[i] = true;
			}
		}

		// 4. path from the best point back to the start
		for (int i = best; i > 0; i = parent[i])
			_pathPoints.push_back(nodes[i]);

		std::reverse(_pathPoints.begin(), _pathPoints.end());
	}

	void Path::nextPoint() {
		if (_pathPoints.empty()) return;

		_pathPoints.erase(_pathPoints.begin());
	}

	void Path::draw() {
		if (_pathPoints.empty()) return;

		int radius = 4;
		int edgeRadius = radius + 4;

		sf::IntRect map_rect = Game::module->_map->getRect();

		// path points
		sf::CircleShape pointShape((float)radius, 8);
		pointShape.setOrigin(sf::Vector2f((float)radius, (float)radius));
		pointShape.setFillColor(sf::Color::Red);

		for (auto& point : _pathPoints) {
			pointShape.setPosition(sf::Vector2f(map_rect.position) + point);
			Anubis::render_window->draw(pointShape);
		}

		// edge points
		sf::CircleShape edgePointShape((float)edgeRadius, 8);
		edgePointShape.setOrigin(sf::Vector2f((float)edgeRadius, (float)edgeRadius));
		edgePointShape.setFillColor(sf::Color::Blue);

		edgePointShape.setPosition(sf::Vector2f(map_rect.position) + _startPoint);
		Anubis::render_window->draw(edgePointShape);

		edgePointShape.setPosition(sf::Vector2f(map_rect.position) + _endPoint);
		Anubis::render_window->draw(edgePointShape);
	}
}
