#pragma once
#include "Controls/Option.hpp"

class OptionWithIcon : public Option {
public:
	std::shared_ptr<Anubis::Texture> _icon;
	std::shared_ptr<Anubis::Texture> _icon_hover;

	OptionWithIcon(std::wstring text, std::shared_ptr<Anubis::Texture> texture, std::shared_ptr<Anubis::Texture> hoverTexture, std::wstring shortcut = L"", sf::Vector2i position = sf::Vector2i(0, 0));
	~OptionWithIcon();

	void setText(std::wstring text);
	void draw();
};