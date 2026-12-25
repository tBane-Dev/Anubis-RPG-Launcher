#include "Modules/Game/Map/Map.hpp"
#include <set>
#include "Modules/Game/Module.hpp"
#include "RenderWindow.hpp"
#include "ShadersManager.hpp"
#include "BinaryWriter.hpp"
#include "BinaryReader.hpp"
#include "Modules/Game/Map/PlacedGameObjects.hpp"
#include "DebugLog.hpp"
#include "Time.hpp"
#include "SoundsManager.hpp"
#include <SFML/OpenGL.hpp>
#include "3D/OpenGLBuffers.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include "Noise.hpp"

namespace Game {
	Map::Map() {
		_texture = Anubis::textures_manager->getTexture(L"assets\\tex\\terrain.png");

		// sound
		addSounds();
	}

	Map::~Map() {
		if (_oceanAmbience != nullptr)
			_oceanAmbience->stop();
	}

	void Map::addChunk(std::shared_ptr<Chunk> chunk, int terrain) {

		chunk->fill(terrain, 0.f);
		_chunks.push_back(chunk);

		// shared edge points get the values of the existing neighbours
		stitchChunk(chunk);
		chunk->updateSplatTextures();
		chunk->updateVisibilityTexture();

		// neighbours too - their normals on the edge use the heights of the new chunk
		for (int yy = -1; yy <= 1; yy++) {
			for (int xx = -1; xx <= 1; xx++) {

				std::shared_ptr<Chunk> currentChunk = getChunkByCoords(chunk->_coords.x + xx, chunk->_coords.y + yy);

				if (currentChunk)
					currentChunk->generateVertexBuffer();
			}
		}
	}

	void Map::create(int width, int height) {

		int terrain = 2;

		for (int y = 0; y < height; y++) {
			for (int x = 0; x < width; x++) {
				std::shared_ptr<Chunk> chunk = std::make_shared<Chunk>(x, y);
				addChunk(chunk, terrain);
			}
		}

		addSounds();
	}

	void Map::addSounds() {
		_waterSoundsTime = Anubis::currentTime;
		_waveIndex = 0;
		_waveCycle = 0;

		// the old loop sound goes away - only one ocean sound
		if (_oceanAmbience != nullptr)
			_oceanAmbience->stop();

		for (int i = 1; i <= 6; i++)
			Anubis::sounds_manager->addBuffer(L"wave" + std::to_wstring(i), L"assets\\snd\\ocean\\wave" + std::to_wstring(i) + L".ogg");

		Anubis::sounds_manager->addBuffer(L"ocean", L"assets\\snd\\ocean\\ambience.ogg");
		_oceanAmbience = Anubis::sounds_manager->addSound(L"ocean", sf::Vector3f(0.f, 0.f, 0.f));
		if (_oceanAmbience != nullptr) {
			_oceanAmbience->setLooping(true);
			_oceanAmbience->pause();
		}
	}

	std::shared_ptr<Chunk> Map::getChunkByCoords(int x, int y) {
		for (auto& chunk : _chunks) {
			if (chunk->_coords.x == x && chunk->_coords.y == y) {
				return chunk;
			}
		}

		return nullptr;
	}

	std::shared_ptr<Chunk> Map::getChunkByTileGlobalCoords(int x, int y) {
		x = std::floor((float)x / (float)Chunk::tilesCols);
		y = std::floor((float)y / (float)Chunk::tilesRows);

		for (auto& chunk : _chunks) {
			if (chunk->_coords.x == x && chunk->_coords.y == y) {
				return chunk;
			}
		}

		return nullptr;
	}

	std::shared_ptr<Chunk> Map::getChunkByGlobalPosition() {

		int x = std::floor((float)Game::module->_cursor_on_map->_globalPosition.x / (float)Tile::tileSize);
		int y = std::floor((float)Game::module->_cursor_on_map->_globalPosition.y / (float)Tile::tileSize);

		return getChunkByTileGlobalCoords(x, y);
	}

	std::shared_ptr<Chunk> Map::getChunkByGlobalPosition(sf::Vector2i position) {

		int x = std::floor((float)position.x / (float)Tile::tileSize);
		int y = std::floor((float)position.y / (float)Tile::tileSize);

		return getChunkByTileGlobalCoords(x, y);
	}

	sf::IntRect Map::getRect() {
		sf::Vector2i minCoords = sf::Vector2i(INT_MAX, INT_MAX);
		sf::Vector2i maxCoords = sf::Vector2i(0, 0);

		for (auto& chunk : _chunks) {
			if (chunk->_coords.x < minCoords.x) minCoords.x = chunk->_coords.x;
			if (chunk->_coords.y < minCoords.y) minCoords.y = chunk->_coords.y;
			if (chunk->_coords.x > maxCoords.x) maxCoords.x = chunk->_coords.x;
			if (chunk->_coords.y > maxCoords.y) maxCoords.y = chunk->_coords.y;
		}


		sf::IntRect rect;
		rect.position = sf::Vector2i(
			minCoords.x * Chunk::tilesCols * Tile::tileSize,
			minCoords.y * Chunk::tilesRows * Tile::tileSize
		);

		rect.size = sf::Vector2i(
			(maxCoords.x - minCoords.x + 1) * Chunk::tilesCols * Tile::tileSize,
			(maxCoords.y - minCoords.y + 1) * Chunk::tilesRows * Tile::tileSize
		);

		return rect;
	}

	// Copies the shared edge points (heights and weights) from the existing neighbours.
	void Map::stitchChunk(std::shared_ptr<Chunk> chunk) {

		int hc = Chunk::heightsCols;
		int wc = Chunk::weightsCols;
		int tc = Chunk::terrainsCount;

		for (int dy = -1; dy <= 1; dy++) {
			for (int dx = -1; dx <= 1; dx++) {

				if (dx == 0 && dy == 0)
					continue;

				std::shared_ptr<Chunk> neighbour = getChunkByCoords(chunk->_coords.x + dx, chunk->_coords.y + dy);

				if (!neighbour || neighbour == chunk)
					continue;

				// only the points that lie in both chunks (the shared edge)
				for (int y = 0; y < hc; y++) {
					for (int x = 0; x < hc; x++) {
						int nx = x - dx * (hc - 1);
						int ny = y - dy * (hc - 1);

						if (nx < 0 || ny < 0 || nx >= hc || ny >= hc)
							continue;

						chunk->_heights[y * hc + x] = neighbour->_heights[ny * hc + nx];
					}
				}

				for (int y = 0; y < wc; y++) {
					for (int x = 0; x < wc; x++) {
						int nx = x - dx * (wc - 1);
						int ny = y - dy * (wc - 1);

						if (nx < 0 || ny < 0 || nx >= wc || ny >= wc)
							continue;

						for (int t = 0; t < tc; t++)
							chunk->_weights[(y * wc + x) * tc + t] = neighbour->_weights[(ny * wc + nx) * tc + t];
					}
				}
			}
		}
	}

	// After a change of the terrain data: splat textures, and when heights changed also meshes (+ neighbours) and models on them.
	// 1 in the middle of the brush, 0 on the edge. Full strength up to the half of the radius.
	// amount = how much of the terrain is added in the middle of the brush (0 - 1)
	// Raise / Lower: amount = world units in the middle of the brush. Smooth / Flatten: amount = speed (0 - 1).
	// Old maps keep one terrain per tile - weights are interpolated between the tile centers.
	void Map::setVisibleChunks() {

		std::vector<std::shared_ptr<Chunk>> oldVisibleChunks = _visibleChunks;

		for (auto& chunk : _visibleChunks)
			chunk->_isVisible = false;

		_visibleChunks.clear();
		Game::module->_game_objects->_placedGameObjectsOnScreen.clear();

		Game::module->_scene->setProjection();
		Game::module->_scene->setCamera();

		GLfloat view[16];
		GLfloat projection[16];

		glGetFloatv(GL_MODELVIEW_MATRIX, view);
		glGetFloatv(GL_PROJECTION_MATRIX, projection);

		// Macierz projection * view, układ kolumnowy.
		GLfloat matrix[16] = {};

		for (int column = 0; column < 4; column++) {
			for (int row = 0; row < 4; row++) {
				for (int k = 0; k < 4; k++) {
					matrix[column * 4 + row] += projection[k * 4 + row] * view[column * 4 + k];
				}
			}
		}

		float chunkWidth = float(Chunk::tilesCols * Tile::tileSize);
		float chunkDepth = float(Chunk::tilesRows * Tile::tileSize);

		for (auto& chunk : _chunks) {

			
			float left = float(chunk->_coords.x) * chunkWidth ;
			float top = float(chunk->_coords.y) * chunkDepth;

			// Narożniki terenu na płaszczyźnie XZ.
			float margin = 256.0f;
			const sf::Vector2f corners[] = {
				{ left - margin,              top - margin},
				{ left + chunkWidth + margin, top - margin},
				{ left + chunkWidth + margin, top + chunkDepth + margin },
				{ left - margin,              top + chunkDepth + margin }
			};

			bool outsideLeft = true;
			bool outsideRight = true;
			bool outsideBottom = true;
			bool outsideTop = true;
			bool outsideNear = true;
			bool outsideFar = true;

			for (const auto& corner : corners) {

				float x = corner.x;
				float z = corner.y;

				// Współrzędne clip-space, bez dzielenia przez W.
				float clipX = matrix[0] * x + matrix[8] * z + matrix[12];
				float clipY = matrix[1] * x + matrix[9] * z + matrix[13];
				float clipZ = matrix[2] * x + matrix[10] * z + matrix[14];
				float clipW = matrix[3] * x + matrix[11] * z + matrix[15];

				outsideLeft = outsideLeft && (clipX < -clipW);
				outsideRight = outsideRight && (clipX > clipW);
				outsideBottom = outsideBottom && (clipY < -clipW);
				outsideTop = outsideTop && (clipY > clipW);
				outsideNear = outsideNear && (clipZ < -clipW);
				outsideFar = outsideFar && (clipZ > clipW);
			}

			bool visible = !(outsideLeft || outsideRight || outsideBottom || outsideTop || outsideNear || outsideFar);

			if (visible) {
				chunk->setVisible();
			}
			else if (!Game::module->_cursor_on_map->_selectedObjects.empty()) {
				for (auto& object : chunk->_gameObjectsOnMap) {
					if (object && object->_isSelected) {
						chunk->setVisible();
						break;
					}
				}
			}
		}

		for (auto& chunk : oldVisibleChunks) {
			if (!chunk->_isVisible)
				chunk->_plantsModels.clear();
		}
	}

	void Map::drawPlants() {

		std::shared_ptr<Anubis::Scene> scene = Game::module->_scene;

		GLfloat view[16];
		GLfloat projection[16];
		glGetFloatv(GL_MODELVIEW_MATRIX, view);
		glGetFloatv(GL_PROJECTION_MATRIX, projection);

		if (!Game::module->_player)
			return;

		scene->_modelShader.setUniform("uPlayerPosition", Game::module->_player->_position);
		scene->_modelShader.setUniform("uVisibilityRadius", Game::module->_player->_visibilityRadius);

		if (!scene->beginModelPass(view, projection, false, false))
			return;

		GLfloat tint[4] = { 1.f, 1.f, 1.f, 1.f };

		for (auto& chunk : _visibleChunks) {

			if (!chunk->_visibilityMask)
				continue;

			Anubis::GL::activeTexture(0x84C4); // GL_TEXTURE4
			glBindTexture(GL_TEXTURE_2D, chunk->_visibilityMask->getNativeHandle());
			Anubis::GL::activeTexture(0x84C0); // GL_TEXTURE0

			for (auto& model : chunk->_plantsModels)
				scene->drawModelFast(*model, tint, nullptr);
		}

		scene->endModelPass();
	}

	void Map::drawWaters(sf::Glsl::Mat4 view, sf::Glsl::Mat4 projection) {

		std::shared_ptr<Game::Module> map_editor = Game::module;
		std::shared_ptr<sf::Shader> shader = Anubis::shaders_manager->water3D_shader;

		if (_waters.empty() || !shader || shader->getNativeHandle() == 0)
			return;

		std::shared_ptr<Anubis::Texture> noise = Anubis::textures_manager->getTexture(L"assets\\tex\\noise.png");

		if (!noise || !noise->_texture)
			return;

		noise->_texture->setRepeated(true);
		noise->_texture->setSmooth(true);

		sf::Vector2u windowSize = Anubis::render_window->getSize();

		shader->setUniform("uView", view);
		shader->setUniform("uProjection", projection);
		shader->setUniform("uNoise", 0);
		shader->setUniform("uShadowMap", 1);
		shader->setUniform("uMask", 2);
		shader->setUniform("uLightViewProjection", sf::Glsl::Mat4(map_editor->_scene->_lightViewProjection.data()));
		shader->setUniform("uShadowStrength", 0.45f);
		shader->setUniform("uShadowSamples", 1);	// water: one sample is enough, the waves hide the soft edge
		shader->setUniform("uShoreWidth", 96.f);
		shader->setUniform("uFoamWidth", 160.0f);
		shader->setUniform("time", Anubis::currentTime.asSeconds());
		shader->setUniform("resolution", sf::Vector2f(windowSize));
		shader->setUniform("startPos", sf::Vector2f(0.f, 0.f));
		shader->setUniform("uVisibilityMask", 3);
		if (Game::module->_player) {
			shader->setUniform("uPlayerPosition", Game::module->_player->_position);
			shader->setUniform("uVisibilityRadius", Game::module->_player->_visibilityRadius);
		}

		// transparent: tested with the terrain depth, but does not write it
		glEnable(GL_DEPTH_TEST);
		glDepthFunc(GL_LEQUAL);
		glDepthMask(GL_FALSE);
		glDisable(GL_CULL_FACE);
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

		Anubis::GL::activeTexture(0x84C1); // GL_TEXTURE1
		glBindTexture(GL_TEXTURE_2D, map_editor->_scene->_shadowDepth);
		Anubis::GL::activeTexture(0x84C0); // GL_TEXTURE0
		glBindTexture(GL_TEXTURE_2D, noise->_texture->getNativeHandle());

		for (auto& water : _waters)
			water->draw();

		Anubis::GL::bindVertexArray(0);
		sf::Shader::bind(nullptr);

		Anubis::GL::activeTexture(0x84C3); // GL_TEXTURE3
		glBindTexture(GL_TEXTURE_2D, 0);
		Anubis::GL::activeTexture(0x84C0); // GL_TEXTURE0

		glDepthMask(GL_TRUE);
		glDisable(GL_BLEND);
	}

	void Map::updateFogOfWar() {

		std::shared_ptr<Player> player = Game::module->_player;

		if (!player)
			return;

		sf::Vector2f position = player->_position;
		sf::Vector2f delta = position - _fogPosition;

		// not every frame - only when the player moved a few units
		if (delta.x * delta.x + delta.y * delta.y < 16.f)
			return;

		_fogPosition = position;
		float radius = player->_visibilityRadius;

		for (auto& chunk : _chunks) {
			sf::Vector2f chunkPosition = chunk->getWorldPosition();
			float size = chunk->getSize();

			if (chunkPosition.x > position.x + radius) continue;
			if (chunkPosition.y > position.y + radius) continue;
			if (chunkPosition.x + size < position.x - radius) continue;
			if (chunkPosition.y + size < position.y - radius) continue;

			chunk->updateVisibilityMask(position, radius);
		}
	}

	bool Map::isExplored(sf::Vector2f position) {
		int tileX = (int)(position.x / Tile::tileSize);
		int tileY = (int)(position.y / Tile::tileSize);

		std::shared_ptr<Chunk> chunk = getChunkByTileGlobalCoords(tileX, tileY);
		if (!chunk)
			return false;

		sf::Vector2f chunkPosition = chunk->getWorldPosition();
		float step = chunk->getWeightStep();

		int x = (int)std::round((position.x - chunkPosition.x) / step);
		int y = (int)std::round((position.y - chunkPosition.y) / step);
		x = std::clamp(x, 0, Chunk::weightsCols - 1);
		y = std::clamp(y, 0, Chunk::weightsCols - 1);

		return chunk->_visibility[y * Chunk::weightsCols + x] > 127;
	}

	void Map::loadFromProject(std::ifstream& file, std::shared_ptr<Anubis::Loader>& loader) {

		loader->setTitle(L"Loading map ...");

		BinaryReader reader(file);

		// clear all
		_visibleChunks.clear();
		_chunks.clear();
		_waters.clear();
		Game::module->_game_objects->_placedGameObjectsOnScreen.clear();

		int chunksCount = loader->counts.chunksCount;

		for (int i = 0; i < chunksCount; i++) {

			sf::Vector2i chunkCoords = reader.read_Vector2i();
			std::shared_ptr<Chunk> chunk = std::make_shared<Chunk>(chunkCoords.x, chunkCoords.y);
			loader->nextStep(L"chunks");

			// heights
			for (auto& height : chunk->_heights)
				height = reader.read_float();

			// weights
			std::shared_ptr<std::vector<uint8_t>> weights = reader.read_data();

			if (weights->size() == chunk->_weights.size())
				chunk->_weights = *weights;
			else
				DebugError(L"Wrong size of the terrain weights in chunk " + std::to_wstring(chunkCoords.x) + L"x" + std::to_wstring(chunkCoords.y));

			// plants
			int plantsCount = reader.read_int32();
			size_t plantSize = Chunk::weightsCols * Chunk::weightsCols;

			for (int p = 0; p < plantsCount; p++) {
				std::shared_ptr<std::vector<uint8_t>> plant = reader.read_data();

				if (!plant->empty() && plant->size() != plantSize) {
					DebugError(L"Wrong size of the plants in chunk " + std::to_wstring(chunkCoords.x) + L"x" + std::to_wstring(chunkCoords.y));
					plant->clear();
				}

				chunk->_plants.push_back(*plant);
			}

			_chunks.push_back(chunk);
		}

		// update chunk
		for (auto& chunk : _chunks) {
			chunk->updateSplatTextures();
			chunk->updateVisibilityTexture();
			chunk->generateVertexBuffer();
		}

		// WATERS (after the chunks - they need the terrain heights)
		int watersCount = reader.read_int32();
		size_t maskSize = Chunk::weightsCols * Chunk::weightsCols;

		for (int w = 0; w < watersCount; w++) {

			WaterState state;
			state._kind = reader.read_int32();
			state._level = reader.read_float();

			int seedsCount = reader.read_int32();
			for (int s = 0; s < seedsCount; s++) {
				float x = reader.read_float();
				float y = reader.read_float();
				state._seeds.push_back(sf::Vector2f(x, y));
			}

			int waterChunksCount = reader.read_int32();
			for (int c = 0; c < waterChunksCount; c++) {
				state._coords.push_back(reader.read_Vector2i());
				state._fill.push_back(*reader.read_data());
				state._added.push_back(*reader.read_data());
				state._removed.push_back(*reader.read_data());

				if (state._fill.back().size() != maskSize) state._fill.back().assign(maskSize, 0);
				if (state._added.back().size() != maskSize) state._added.back().assign(maskSize, 0);
				if (state._removed.back().size() != maskSize) state._removed.back().assign(maskSize, 0);
			}

			std::shared_ptr<Water> water = std::make_shared<Water>(state._kind, state._level);
			water->setState(state);
			_waters.push_back(water);
		}

		addSounds();
		module->setVisibleChunks();

	}

	bool Map::pickTerrain(sf::Vector2i pixel, sf::Vector3f& hit) {

		auto scene = Game::module ? Game::module->_scene : nullptr;

		if (!scene || !Anubis::shaders_manager->terrain3D_shader || Anubis::shaders_manager->terrain3D_shader->getNativeHandle() == 0)
			return false;

		if (!Anubis::GL::bindVertexArray || !Anubis::GL::bindFramebuffer)
			return false;

		const sf::Vector2u size = Anubis::render_window->getSize();

		if (pixel.x < 0 || pixel.y < 0 || pixel.x >= int(size.x) || pixel.y >= int(size.y))
			return false;

		if (!scene->createPickingBuffer(size.x, size.y))
			return false;

		const int pixelX = pixel.x;
		const int pixelY = int(size.y) - pixel.y - 1;

		GLint previousMatrixMode = 0;
		glGetIntegerv(GL_MATRIX_MODE, &previousMatrixMode);

		glPushAttrib(GL_ALL_ATTRIB_BITS);
		glPushClientAttrib(GL_CLIENT_PIXEL_STORE_BIT);

		glMatrixMode(GL_PROJECTION);
		glPushMatrix();
		glMatrixMode(GL_MODELVIEW);
		glPushMatrix();

		Anubis::GL::bindFramebuffer(Anubis::GL::Framebuffer, scene->_pickingFBO);

		scene->setViewport();
		scene->setProjection();
		scene->setCamera();

		GLfloat viewMatrix[16];
		GLfloat projectionMatrix[16];
		glGetFloatv(GL_MODELVIEW_MATRIX, viewMatrix);
		glGetFloatv(GL_PROJECTION_MATRIX, projectionMatrix);

		Anubis::shaders_manager->terrain3D_shader->setUniform("uView", sf::Glsl::Mat4(viewMatrix));
		Anubis::shaders_manager->terrain3D_shader->setUniform("uProjection", sf::Glsl::Mat4(projectionMatrix));

		// Only the depth of the pixel under the cursor is needed.
		glEnable(GL_SCISSOR_TEST);
		glScissor(pixelX, pixelY, 1, 1);

		glEnable(GL_DEPTH_TEST);
		glDepthFunc(GL_LESS);
		glDepthMask(GL_TRUE);
		glDisable(GL_CULL_FACE);
		glDisable(GL_BLEND);
		glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

		glClearDepth(1.0);
		glClear(GL_DEPTH_BUFFER_BIT);

		// Terrain only - models are not drawn, so the cursor reaches the ground behind them.
		sf::Shader::bind(Anubis::shaders_manager->terrain3D_shader.get());

		for (auto& chunk : _visibleChunks)
			chunk->draw();

		Anubis::GL::bindVertexArray(0);
		sf::Shader::bind(nullptr);

		GLfloat depth = 1.f;
		glPixelStorei(GL_PACK_ALIGNMENT, 1);
		glReadPixels(pixelX, pixelY, 1, 1, GL_DEPTH_COMPONENT, GL_FLOAT, &depth);

		Anubis::GL::bindFramebuffer(Anubis::GL::Framebuffer, 0);

		glMatrixMode(GL_MODELVIEW);
		glPopMatrix();
		glMatrixMode(GL_PROJECTION);
		glPopMatrix();
		glMatrixMode(previousMatrixMode);

		glPopClientAttrib();
		glPopAttrib();

		return scene->unprojectDepth(pixel, depth, hit);
	}

	float Map::getHeight(float x, float z) {

		if (_chunks.empty())
			return 0.f;

		float size = _chunks[0]->getSize();
		std::shared_ptr<Chunk> chunk = getChunkByCoords((int)std::floor(x / size), (int)std::floor(z / size));

		if (!chunk)
			return 0.f;

		return chunk->getHeight(x, z);
	}

	void Map::cursorHover() {

		if (Game::module->_cursor_on_map != nullptr && Game::module->_cursor_on_map->_isOnTerrain && getRect().contains(Game::module->_cursor_on_map->_globalPosition)) {
			Anubis::GUI_manager->Element_hovered = shared_from_this();
		}

		//_ghostChunk->cursorHover(); // TO-DO
	}

	void Map::handleEvent(const sf::Event& event) {

		if (Anubis::GUI_manager->Element_hovered.get() == this) {
			if (const auto* mbp = event.getIf<sf::Event::MouseButtonPressed>(); mbp && mbp->button == sf::Mouse::Button::Left) {
				Anubis::GUI_manager->Element_pressed = shared_from_this();
			}

		}

		else if (Anubis::GUI_manager->Element_pressed.get() == this) {
			if (!(sf::Mouse::isButtonPressed(sf::Mouse::Button::Left) || sf::Mouse::isButtonPressed(sf::Mouse::Button::Right)))
				Anubis::GUI_manager->Element_pressed = nullptr;
		}


		//_ghostChunk->handleEvent(event); // TO-DO

	}

	float Map::getDistanceToWater(sf::Vector2f position, int kind, sf::Vector2f& nearest) {

		float best = 1e30f;

		for (auto& water : _waters) {
			if (water->_kind != kind)
				continue;

			sf::Vector2f point;
			float d = water->getDistance(position, point);

			if (d < best) {
				best = d;
				nearest = point;
			}
		}

		return best;
	}

	void Map::update() {

		if (Game::module->_camera->_isMoving || Game::module->_scene->_cameraIsMoving)
			module->setVisibleChunks();

		updateFogOfWar();

		// the point on the map in the middle of the screen (where the 3D camera looks)
		std::shared_ptr<Anubis::Scene> scene = Game::module->_scene;
		sf::Vector2u windowSize = Anubis::render_window->getSize();
		sf::Vector3f origin, dir;
		sf::Vector2f listener(scene->_camera->_position.x, scene->_camera->_position.z);

		if (scene->screenToRay(sf::Vector2i(windowSize.x / 2, windowSize.y / 2), origin, dir) && dir.y < -0.0001f) {
			float t = -origin.y / dir.y;	// the ray hits the plane y = 0
			listener = sf::Vector2f(origin.x + dir.x * t, origin.z + dir.z * t);
		}

		// ocean: the loop sound stands on the nearest point of the ocean - not every frame
		if ((Anubis::currentTime - _waterSoundsTime).asSeconds() > 0.1f) {
			_waterSoundsTime = Anubis::currentTime;

			float distance = getDistanceToWater(listener, 0, _oceanPoint);

			if (_oceanAmbience != nullptr) {
				if (distance > 1e10f)
					_oceanAmbience->pause();
				else {
					_oceanAmbience->setPosition(sf::Vector3f(_oceanPoint.x, 0.f, _oceanPoint.y));
					if (_oceanAmbience->getStatus() != sf::Sound::Status::Playing)
						_oceanAmbience->play();
				}
			}
		}

		// ocean: a new wave starts when the water starts to come in (the same wave as in the water shader)
		if (_oceanAmbience != nullptr) {
			float pi = 3.14159265f;
			float phase = Anubis::currentTime.asSeconds() * 0.8f - (_oceanPoint.x + _oceanPoint.y) * 0.02f;
			float soundEarlier = 0.45;	// seconds - the sound starts a bit before the water comes in
			int cycle = (int)std::floor((phase - pi * 0.5f + soundEarlier * 0.8f) / (2.f * pi));

			if (cycle != _waveCycle) {

				// the camera moved back - the cycle goes back, no new wave (only remember it)
				bool forward = cycle > _waveCycle;
				_waveCycle = cycle;

				if (forward && _oceanAmbience->getStatus() == sf::Sound::Status::Playing) {
					std::shared_ptr<sf::Sound> wave = Anubis::sounds_manager->addSound(L"wave" + std::to_wstring(_waveIndex + 1), sf::Vector3f(_oceanPoint.x, 0.f, _oceanPoint.y));

					// the sound lasts as long as one wave in the shader: 2 * pi / 0.8 (time * 0.8 in water3D)
					if (wave != nullptr) {
						float period = 2.f * pi / 0.8f;
						float duration = wave->getBuffer().getDuration().asSeconds();
						wave->setPitch(std::clamp(duration / period, 1.f, 2.f));
					}
				}

				_waveIndex = (_waveIndex + 1) % 6;
			}
		}
	}

	void Map::draw() {

		std::shared_ptr<Game::Module> map_editor = std::dynamic_pointer_cast<Game::Module>(Main::modules_manager->get_back());
		if (!map_editor || !map_editor->_scene || !map_editor->_camera)
			return;

		if (!_texture || !_texture->_texture || !Anubis::shaders_manager->terrain3D_shader || Anubis::shaders_manager->terrain3D_shader->getNativeHandle() == 0)
			return;

		if (!Anubis::GL::bindVertexArray || !Anubis::GL::activeTexture)
			return;

		sf::Vector2u windowSize = Anubis::render_window->getSize();

		if (windowSize.x == 0 || windowSize.y == 0)
			return;

		Anubis::render_window->setView(map_editor->_camera->_view);

		map_editor->_scene->setViewport();
		map_editor->_scene->setProjection();
		map_editor->_scene->setCamera();

		GLfloat viewMatrix[16];
		GLfloat projectionMatrix[16];

		glGetFloatv(GL_MODELVIEW_MATRIX, viewMatrix);
		glGetFloatv(GL_PROJECTION_MATRIX, projectionMatrix);

		std::shared_ptr<sf::Shader> shader = Anubis::shaders_manager->terrain3D_shader;
		shader->setUniform("uView", sf::Glsl::Mat4(viewMatrix));
		shader->setUniform("uProjection", sf::Glsl::Mat4(projectionMatrix));
		shader->setUniform("uTerrainTexture", 0);
		shader->setUniform("uSplat0", 2);
		shader->setUniform("uSplat1", 3);
		// tileset.png = terrains in one column, every terrain is a square (64 x 64, 256 x 256 ...)
		sf::Vector2u tilesetSize = _texture->_texture->getSize();
		shader->setUniform("uTerrainCount", (int)(tilesetSize.y / tilesetSize.x));
		shader->setUniform("uTextureWorldSize", (float)tilesetSize.x);	// 1 texel = 1 world unit
		shader->setUniform("uSplatWorldSize", float(Tile::tileSize * Chunk::tilesCols) / float(Chunk::weightsCols - 1) * float(Chunk::weightsCols));
		shader->setUniform("uTileSize", float(Tile::tileSize));
		shader->setUniform("uSunDirection", map_editor->_scene->_sunDirection);
		shader->setUniform("uLightViewProjection", sf::Glsl::Mat4(map_editor->_scene->_lightViewProjection.data()));
		shader->setUniform("uShadowMap", 5);
		shader->setUniform("uShadowStrength", 0.45f);
		shader->setUniform("uShadowSamples", map_editor->_scene->_shadowSamples);
		shader->setUniform("uVisibilityMask", 4);
		if (Game::module->_player) {
			shader->setUniform("uPlayerPosition", Game::module->_player->_position);
			shader->setUniform("uVisibilityRadius", Game::module->_player->_visibilityRadius);
		}
		shader->setUniform("uNoise", *Anubis::noise->_texture);

		glEnable(GL_DEPTH_TEST);
		glDepthFunc(GL_LESS);
		glDepthMask(GL_TRUE);
		glDisable(GL_CULL_FACE);
		glDisable(GL_BLEND);
		glDisable(GL_ALPHA_TEST);
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

		Anubis::GL::activeTexture(0x84C5); // GL_TEXTURE5
		glBindTexture(GL_TEXTURE_2D, map_editor->_scene->_shadowDepth);

		Anubis::GL::activeTexture(0x84C0); // GL_TEXTURE0
		glBindTexture(GL_TEXTURE_2D, _texture->_texture->getNativeHandle());
		sf::Shader::bind(shader.get());

		for (auto& chunk : _visibleChunks) {
			chunk->draw();
		}

		Anubis::GL::bindVertexArray(0);
		sf::Shader::bind(nullptr);

		glBindTexture(GL_TEXTURE_2D, 0);

		Anubis::GL::activeTexture(0x84C2); // GL_TEXTURE2
		glBindTexture(GL_TEXTURE_2D, 0);
		Anubis::GL::activeTexture(0x84C3); // GL_TEXTURE3
		glBindTexture(GL_TEXTURE_2D, 0);
		Anubis::GL::activeTexture(0x84C4); // GL_TEXTURE4
		glBindTexture(GL_TEXTURE_2D, 0);
		Anubis::GL::activeTexture(0x84C5); // GL_TEXTURE5
		glBindTexture(GL_TEXTURE_2D, 0);
		Anubis::GL::activeTexture(0x84C0); // GL_TEXTURE0

		// SFML draws editor overlays using the same captured 3D matrices.
		Anubis::render_window->resetGLStates();
	}

}
