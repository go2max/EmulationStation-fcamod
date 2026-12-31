#pragma once
#ifndef ES_APP_GUIS_GUI_GAME_INFO_H
#define ES_APP_GUIS_GUI_GAME_INFO_H

#include "components/NinePatchComponent.h"
#include "components/ScrollableContainer.h"
#include "components/TextComponent.h"
#include "GuiComponent.h"

class FileData;

// A box over the game list with the game's name, who made it, when, its genre,
// the time played line, and its whole description, which scrolls by itself.
// Opened by holding SELECT on a game. Closes with A, B or SELECT.
// Y adds the game to favorites (or takes it out), X opens Add to folder.
class GuiGameInfo : public GuiComponent
{
public:
	GuiGameInfo(Window* window, FileData* game);

	bool input(InputConfig* config, Input input) override;
	void update(int deltaTime) override;
	std::vector<HelpPrompt> getHelpPrompts() override;

private:
	FileData* mGame;
	NinePatchComponent mBackground;
	TextComponent mTitle;
	TextComponent mDetails;
	ScrollableContainer mDescContainer;
	TextComponent mDescription;
};

#endif // ES_APP_GUIS_GUI_GAME_INFO_H
