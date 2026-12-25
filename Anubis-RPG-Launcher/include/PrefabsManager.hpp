#pragma once
#include <SFML/Graphics.hpp>
#include "Prefabs/Plant.hpp"
#include "Prefabs/GameObject.hpp"
#include <fstream>
#include "3D/Model3D.hpp"

namespace Anubis {
    class PrefabsManager {
    public:
        std::vector<std::shared_ptr<Prefabs::GameObject>> _prefabs;
        std::vector<std::shared_ptr<Prefabs::Plant>> _plants;
        

        PrefabsManager();
        ~PrefabsManager();

        void loadPlants();

        void addPrefab(std::shared_ptr<Prefabs::GameObject> prefab);
        void removePrefab(std::weak_ptr<Prefabs::GameObject> prefab);
        std::shared_ptr<Prefabs::GameObject> getPrefab(std::wstring name);
        std::vector<std::shared_ptr<Prefabs::GameObject>>& getAllPrefabs();
        std::vector<std::shared_ptr<Prefabs::GameObject>> getPrefabs(ObjectType type);
        void replacePrefab(std::shared_ptr<Prefabs::GameObject> oldPrefab, std::shared_ptr<Prefabs::GameObject> newPrefab);

        void loadFromProject(std::ifstream& file, std::shared_ptr<Loader>& loader);
    };

    extern std::shared_ptr<PrefabsManager> prefabs_manager;

}