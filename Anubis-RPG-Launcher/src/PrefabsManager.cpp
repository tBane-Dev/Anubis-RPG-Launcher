#include "PrefabsManager.hpp"
#include "DebugLog.hpp"
#include "Objects/Monster.hpp"
#include "Objects/Nature.hpp"
#include "BinaryWriter.hpp"
#include "BinaryReader.hpp"
#include "Objects/Collider.hpp"
#include "ModelsManager.hpp" // TO-DO - must be a model manager

namespace Anubis {
    PrefabsManager::PrefabsManager() {
        _prefabs.clear();
    }

    PrefabsManager::~PrefabsManager() {

    }

    void PrefabsManager::addPrefab(std::shared_ptr<GameObject> prefab) {
        _prefabs.push_back(prefab);
    }

    void PrefabsManager::removePrefab(std::weak_ptr<GameObject> prefab)
    {
        auto prefabPtr = prefab.lock();
        if (!prefabPtr)
            return;

        std::erase_if(_prefabs,
            [&](const std::shared_ptr<GameObject>& p)
            {
                if (p == prefabPtr)
                    DebugLog(L"usunieto prefab: " + p->_name);

                return p == prefabPtr;
            });
    }

    std::shared_ptr<GameObject> PrefabsManager::getPrefab(std::wstring name) {
        for (auto& prefab : _prefabs) {
            if (prefab->_name == name) {
                return prefab;
            }
        }
        return nullptr;
    }

    std::vector<std::shared_ptr<GameObject>>& PrefabsManager::getAllPrefabs() {
        return _prefabs;
    }

    std::vector<std::shared_ptr<GameObject>> PrefabsManager::getPrefabs(ObjectType type) {
        std::vector<std::shared_ptr<GameObject>> prefabsOfType;

        for (auto& prefab : _prefabs) {
            if (prefab->_type == type) {
                prefabsOfType.push_back(prefab);
            }
        }

        return prefabsOfType;
    }

    void PrefabsManager::replacePrefab(
        std::shared_ptr<GameObject> oldPrefab,
        std::shared_ptr<GameObject> newPrefab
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
                std::shared_ptr<Collider> collider = loadCollider(file);
                sf::Vector2i origin = reader.read_Vector2i();
                int stepSize = reader.read_int32();
                std::wstring animationsPath = reader.read_wstring();
                std::shared_ptr<GameObject> prefab = std::make_shared<MonsterPrefab>(name, origin, stepSize, collider, Anubis::models_manager->getModel(name));
                addPrefab(prefab);
                DebugStat(name);
            }

            if (type == (int)ObjectType::Nature) {
                std::wstring name = reader.read_wstring();
                loader->nextStep(name);
                std::shared_ptr<Collider> collider = loadCollider(file);
                sf::Vector2i origin = reader.read_Vector2i();
                std::wstring animationsPath = reader.read_wstring();
                std::shared_ptr<GameObject> prefab = std::make_shared<NaturePrefab>(name, origin, collider, Anubis::models_manager->getModel(name));
                addPrefab(prefab);
                DebugStat(name);
            }




        }
    }

    std::shared_ptr<PrefabsManager> prefabs_manager = nullptr;

}