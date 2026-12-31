#include "guis/GuiGameInfo.h"

#include <algorithm>
#include <cctype>

#include "FileData.h"
#include "renderers/Renderer.h"
#include "ThemeData.h"
#include "InputConfig.h"
#include "Window.h"
#include "resources/Font.h"
#include "components/SwitchComponent.h"
#include "guis/GuiSettings.h"
#include "guis/GuiTextEditPopupKeyboard.h"
#include "utils/StringUtil.h"
#include "views/ViewController.h"
#include "CollectionSystemManager.h"
#include "SystemData.h"
#include "EsLocale.h"

// The parts of the details line that are known, joined with a middle dot.
static std::string detailsOf(FileData* game)
{
	MetaDataList& md = game->getMetadata();
	std::vector<std::string> parts;
	if (game->getFavorite())
		parts.push_back("Favorite");
	const std::string dev = md.get("developer");
	const std::string pub = md.get("publisher");
	if (!dev.empty())
		parts.push_back(dev);
	else if (!pub.empty())
		parts.push_back(pub);
	const std::string date = md.get("releasedate");
	// Dates are kept as 20160101T000000. "not-a-date-time" and other leftovers are not shown.
	if (date.size() >= 4 && isdigit((unsigned char)date[0]) && date.compare(0, 4, "1970") != 0)
		parts.push_back(date.substr(0, 4));
	const std::string genre = md.get("genre");
	if (!genre.empty())
		parts.push_back(genre);
	const std::string players = md.get("players");
	if (!players.empty() && players != "1")
		parts.push_back(players + " players");

	std::string line;
	for (const std::string& p : parts)
		line += (line.empty() ? "" : " \xC2\xB7 ") + p;

	const std::string play = game->getPlayDetails();
	if (!play.empty())
		line += (line.empty() ? "" : "\n") + play;
	return line;
}

// The popup keeps the game itself, not the list entry it was opened from: taking the game out of
// Favorites or a folder deletes that entry while the popup is still open.
GuiGameInfo::GuiGameInfo(Window* window, FileData* game) : GuiComponent(window), mGame(game->getSourceFileData()),
	mBackground(window, ":/frame.png"), mTitle(window), mDetails(window), mDescContainer(window), mDescription(window)
{
	auto theme = ThemeData::getMenuTheme();
	mBackground.setImagePath(theme->Background.path);
	mBackground.setEdgeColor(theme->Background.color);
	mBackground.setCenterColor(theme->Background.centerColor);
	mBackground.setCornerSize(theme->Background.cornerSize);

	const float sw = (float)Renderer::getScreenWidth();
	const float sh = (float)Renderer::getScreenHeight();
	const float width = sw * 0.86f;
	const float height = sh * 0.80f;
	const float pad = sw * 0.03f;
	const float inner = width - 2 * pad;

	mTitle.setFont(theme->Title.font);
	mTitle.setColor(theme->Title.color);
	mTitle.setHorizontalAlignment(ALIGN_CENTER);
	mTitle.setText(mGame->getName());
	mTitle.setSize(inner, 0);
	mTitle.setPosition(pad, pad * 0.6f);

	mDetails.setFont(theme->TextSmall.font);
	mDetails.setColor(theme->TextSmall.color);
	mDetails.setHorizontalAlignment(ALIGN_CENTER);
	mDetails.setText(detailsOf(mGame));
	mDetails.setSize(inner, 0);
	mDetails.setPosition(pad, mTitle.getPosition().y() + mTitle.getSize().y() + pad * 0.3f);

	std::string desc = mGame->getMetadata().get("desc");
	if (desc.empty())
		desc = "No description for this game.";
	mDescription.setFont(theme->Text.font);
	mDescription.setColor(theme->Text.color);
	mDescription.setText(desc);
	mDescription.setSize(inner, 0);

	const float descTop = mDetails.getPosition().y() + mDetails.getSize().y() + pad * 0.6f;
	mDescContainer.setPosition(pad, descTop);
	mDescContainer.setSize(inner, height - descTop - pad * 0.6f);
	mDescContainer.setAutoScroll(true);
	mDescContainer.addChild(&mDescription);

	addChild(&mBackground);
	addChild(&mTitle);
	addChild(&mDetails);
	addChild(&mDescContainer);

	setSize(width, height);
	mBackground.fitTo(mSize, Vector3f::Zero(), Vector2f(-32, -32));
	setPosition((sw - width) / 2, (sh - height) / 2);
}

// The list of the person's folders (custom collections), each with an on/off switch that adds the
// game or takes it out at once, and NEW FOLDER... at the end, which makes one with the game in it.
static void openAddToFolder(Window* window, FileData* game)
{
	CollectionSystemManager* mgr = CollectionSystemManager::get();
	auto s = new GuiSettings(window, _("ADD TO FOLDER"));
	s->setSubTitle(game->getName());

	auto folders = mgr->getCustomCollectionSystems();
	for (auto it = folders.cbegin(); it != folders.cend(); it++)
	{
		const std::string name = it->first;
		auto sw = std::make_shared<SwitchComponent>(window, mgr->isGameInCustomCollection(game, name));
		sw->setOnChangedCallback([mgr, game, name]
		{
			mgr->toggleGameInCustomCollection(game, name);
		});
		s->addWithLabel(Utils::String::toUpper(name), sw);
	}

	s->addEntry(_("NEW FOLDER..."), true, [window, game]
	{
		window->pushGui(new GuiTextEditPopupKeyboard(window, _("New folder name"), "", [window, game](const std::string& value)
		{
			std::string name = Utils::String::trim(value);
			if (name.empty())
				return;
			// The keyboard deletes itself after this; take it off the screen first, then close the
			// folder list and the details box, because the screens are rebuilt to show the new folder.
			GuiComponent* keyboard = window->peekGui();
			window->removeGui(keyboard);
			while (window->peekGui() && window->peekGui() != ViewController::get())
				delete window->peekGui();

			std::string made = CollectionSystemManager::get()->createCustomCollectionWithGame(game, name);
			ViewController::get()->reloadAll(window);
			window->endRenderLoadingScreen();

			char msg[512];
			snprintf(msg, 512, _("Added '%s' to '%s'").c_str(), Utils::String::removeParenthesis(game->getName()).c_str(), Utils::String::toUpper(made).c_str());
			window->displayNotificationMessage(msg, 4000);
		}, false));
	});

	window->pushGui(s);
}

bool GuiGameInfo::input(InputConfig* config, Input input)
{
	// Only a press closes it: the SELECT release that follows the hold that opened it is ignored.
	if (input.value != 0 && (config->isMappedTo("a", input) || config->isMappedTo("b", input) || config->isMappedTo("select", input)))
	{
		delete this;
		return true;
	}
	// Favorite and folders are for games, not the system's own menu entries.
	const bool forGames = mGame->getSystem()->isGameSystem();
	if (forGames && input.value != 0 && config->isMappedTo("y", input))
	{
		CollectionSystemManager::get()->toggleFavorite(mGame);
		mDetails.setText(detailsOf(mGame));
		updateHelpPrompts();
		return true;
	}
	if (forGames && input.value != 0 && config->isMappedTo("x", input))
	{
		openAddToFolder(mWindow, mGame);
		return true;
	}
	// Up and down move the text by hand, past the auto scroll.
	if (input.value != 0 && (config->isMappedLike("up", input) || config->isMappedLike("down", input)))
	{
		const float step = mDescription.getFont() ? mDescription.getFont()->getHeight() * 2 : 20.0f;
		const float most = std::max(0.0f, mDescription.getSize().y() - mDescContainer.getSize().y());
		Vector2f pos = mDescContainer.getScrollPos();
		pos[1] += config->isMappedLike("up", input) ? -step : step;
		if (pos[1] < 0) pos[1] = 0;
		if (pos[1] > most) pos[1] = most;
		mDescContainer.setAutoScroll(false);
		mDescContainer.setScrollPos(pos);
		return true;
	}
	return true;
}

void GuiGameInfo::update(int deltaTime)
{
	GuiComponent::update(deltaTime);
}

std::vector<HelpPrompt> GuiGameInfo::getHelpPrompts()
{
	std::vector<HelpPrompt> prompts;
	prompts.push_back(HelpPrompt("up/down", "SCROLL"));
	if (mGame->getSystem()->isGameSystem())
	{
		prompts.push_back(HelpPrompt("y", mGame->getFavorite() ? "UNFAVORITE" : "FAVORITE"));
		prompts.push_back(HelpPrompt("x", "ADD TO FOLDER"));
	}
	prompts.push_back(HelpPrompt("b", "CLOSE"));
	return prompts;
}
