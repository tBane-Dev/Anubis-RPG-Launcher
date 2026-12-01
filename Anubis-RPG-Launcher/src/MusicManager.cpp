#include "MusicManager.hpp"
#include "DebugLog.hpp"
#include "Modules/Game/Module.hpp"
#include "RenderWindow.hpp"
#include <algorithm>

namespace Anubis {
 
	MusicManager::MusicManager() {
		_music = nullptr;
	}

	MusicManager::~MusicManager() {
		
	}

	void MusicManager::play(std::filesystem::path path) {

		std::shared_ptr<sf::Music> music = std::make_shared<sf::Music>();
		if (!music->openFromFile(path)) {
			DebugError(L"Cant load Music");
			exit(0);
		}

		_music = music;
		_music->setLooping(true);
		_music->setVolume(100);
		_music->play();
	}

	std::shared_ptr<MusicManager> music_manager = nullptr;

}
