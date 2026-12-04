#pragma once
#include <SFML/Graphics.hpp>
#include "Objects/PlacedGameObject.hpp"
#include "Loader.hpp"
#include <fstream>

namespace Game {
    class PlacedGameObjects {
    public:

        std::array<float, 16> _billboard;
        const sf::Texture* _boundTexture = nullptr;

        std::vector<std::shared_ptr<PlacedGameObject>> _placedGameObjectsOnScreen;

        PlacedGameObjects();
        ~PlacedGameObjects();

        void addGameObject(std::weak_ptr<PlacedGameObject> placedGameObject);
        void removeGameObject(std::weak_ptr<PlacedGameObject> placedGameObject);
        void updateModelTransform(const std::shared_ptr<PlacedGameObject>& object);

        // Shared by placed objects and the placement preview of CursorOnMap.
        static float getModelScale(const std::shared_ptr<Prefabs::GameObject>& prefab);
        static float getModelWind(const std::shared_ptr<Prefabs::GameObject>& prefab);
        static std::shared_ptr<Anubis::Model3D> createModel(const std::shared_ptr<Prefabs::GameObject>& prefab);

        void removeGameObjectsByPrefab(std::weak_ptr<Prefabs::GameObject> prefab);
        void replacePrefab(std::shared_ptr<Prefabs::GameObject> oldPrefab, std::shared_ptr<Prefabs::GameObject> newPrefab);

        void loadFromProject(std::ifstream& file, std::shared_ptr<Anubis::Loader>& loader);

        virtual void update();
    };



}