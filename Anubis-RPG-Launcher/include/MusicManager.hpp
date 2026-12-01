#pragma once
#include <SFML/Audio.hpp>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

namespace Anubis {

	class MusicManager {
	public:
		std::shared_ptr<sf::Music> _music;

		MusicManager();
		~MusicManager();

		void play(std::filesystem::path path);
	};

	extern std::shared_ptr<MusicManager> music_manager;

}
