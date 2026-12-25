#include "PrefabsManager.hpp"
#include "DebugLog.hpp"
#include "BinaryWriter.hpp"
#include "BinaryReader.hpp"
#include "Prefabs/Monster.hpp"
#include "Prefabs/Nature.hpp"
#include "ModelsManager.hpp" // TO-DO - must be a model manager


namespace Anubis {
    PrefabsManager::PrefabsManager() {
        _prefabs.clear();
    }

    PrefabsManager::~PrefabsManager() {

    }

    void PrefabsManager::loadPlants() {
        _plants.clear();
        _plants.push_back(std::make_shared<Prefabs::Plant>(0, L"Green Grass", Prefabs::PlantType::Grass, 100, sf::Color(25, 88, 34), sf::Color(55, 150, 54), 1.0f, 1.0f, 1.0f));
        _plants.push_back(std::make_shared<Prefabs::Plant>(1, L"Dark Green Grass", Prefabs::PlantType::Grass, 100, sf::Color(12, 50, 22), sf::Color(30, 95, 40), 1.0f, 1.0f, 1.0f));
        _plants.push_back(std::make_shared<Prefabs::Plant>(2, L"Dry Grass", Prefabs::PlantType::Grass, 100, sf::Color(98, 88, 38), sf::Color(196, 170, 88), 1.0f, 1.0f, 1.0f));
        _plants.push_back(std::make_shared<Prefabs::Plant>(3, L"Dark Dry Grass", Prefabs::PlantType::Grass, 100, sf::Color(58, 46, 24), sf::Color(128, 102, 54), 1.0f, 1.0f, 1.0f));
        _plants.push_back(std::make_shared<Prefabs::Plant>(4, L"Green Reed", Prefabs::PlantType::Reed, 9, sf::Color(70, 85, 35), sf::Color(165, 165, 80), 2.0f, 16.0f, 0.5f));
        _plants.push_back(std::make_shared<Prefabs::Plant>(5, L"Dark Green Reed", Prefabs::PlantType::Reed, 9, sf::Color(45, 60, 28), sf::Color(110, 125, 60), 2.0f, 16.0f, 0.5f));
    }

    void PrefabsManager::addPrefab(std::shared_ptr<Prefabs::GameObject> prefab) {
        _prefabs.push_back(prefab);
    }

    void PrefabsManager::removePrefab(std::weak_ptr<Prefabs::GameObject> prefab)
    {
        auto prefabPtr = prefab.lock();
        if (!prefabPtr)
            return;

        std::erase_if(_prefabs,
            [&](const std::shared_ptr<Prefabs::GameObject>& p)
            {
                if (p == prefabPtr)
                    DebugLog(L"usunieto prefab: " + p->_name);

                return p == prefabPtr;
            });
    }

    std::shared_ptr<Prefabs::GameObject> PrefabsManager::getPrefab(std::wstring name) {
        for (auto& prefab : _prefabs) {
            if (prefab->_name == name) {
                return prefab;
            }
        }
        return nullptr;
    }

    std::vector<std::shared_ptr<Prefabs::GameObject>>& PrefabsManager::getAllPrefabs() {
        return _prefabs;
    }

    std::vector<std::shared_ptr<Prefabs::GameObject>> PrefabsManager::getPrefabs(ObjectType type) {
        std::vector<std::shared_ptr<Prefabs::GameObject>> prefabsOfType;

        for (auto& prefab : _prefabs) {
            if (prefab->_type == type) {
                prefabsOfType.push_back(prefab);
            }
        }

        return prefabsOfType;
    }

    void PrefabsManager::replacePrefab(
        std::shared_ptr<Prefabs::GameObject> oldPrefab,
        std::shared_ptr<Prefabs::GameObject> newPrefab
    ) {
        if (!oldPrefab || !newPrefab)
            return;

        if (oldPrefab == newPrefab)
            return;

        auto it = std::find(_prefabs.begin(), _prefabs.end(), oldPrefab);

        if (it == _prefabs.end())
            return;

        *it = newPrefab;
    }

    void PrefabsManager::loadFromProject(std::ifstream& file, std::shared_ptr<Loader>& loader) {

        loader->setTitle(L"Loading prefabs ... ");
        BinaryReader reader(file);

        _prefabs.clear();

        // Loaded animations
        DebugLog(L"Loading prefabs:");

        int prefabsCount = loader->counts.prefabsCount;

        for (int i = 0; i < prefabsCount; i++) {
            int type = reader.read_int8();

            if (type == (int)ObjectType::Monster) {

                std::wstring name = reader.read_wstring();
                loader->nextStep(name);
                int stepSize = reader.read_int32();
                std::shared_ptr<Prefabs::GameObject> prefab = std::make_shared<Prefabs::Monster>(name, stepSize, Anubis::models_manager->getModel(name));
                if (!prefab->_model.expired())
                    prefab->_model.lock()->_haveShadows = true;
                addPrefab(prefab);
                DebugStat(name);
            }

            if (type == (int)ObjectType::Nature) {
                std::wstring name = reader.read_wstring();
                loader->nextStep(name);
                std::shared_ptr<Prefabs::GameObject> prefab = std::make_shared<Prefabs::Nature>(name, Anubis::models_manager->getModel(name));
                if (!prefab->_model.expired())
                    prefab->_model.lock()->_haveShadows = true;
                addPrefab(prefab);
                DebugStat(name);
            }
        }
    }

    std::shared_ptr<PrefabsManager> prefabs_manager = nullptr;

}