#include "guis/GuiGameInfo.h"

#include <algorithm>
#include <cctype>

#include "FileData.h"
#include "renderers/Renderer.h"
#include "ThemeData.h"
#include "InputConfig.h"
#include "Window.h"
#include "resources/Font.h"

// The parts of the details line that are known, joined with a middle dot.
static std::string detailsOf(FileData* game)
{
	MetaDataList& md = game->getMetadata();
	std::vector<std::string> parts;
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

GuiGameInfo::GuiGameInfo(Window* window, FileData* game) : GuiComponent(window),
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
	mTitle.setText(game->getName());
	mTitle.setSize(inner, 0);
	mTitle.setPosition(pad, pad * 0.6f);

	mDetails.setFont(theme->TextSmall.font);
	mDetails.setColor(theme->TextSmall.color);
	mDetails.setHorizontalAlignment(ALIGN_CENTER);
	mDetails.setText(detailsOf(game));
	mDetails.setSize(inner, 0);
	mDetails.setPosition(pad, mTitle.getPosition().y() + mTitle.getSize().y() + pad * 0.3f);

	std::string desc = game->getMetadata().get("desc");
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

bool GuiGameInfo::input(InputConfig* config, Input input)
{
	// Only a press closes it: the SELECT release that follows the hold that opened it is ignored.
	if (input.value != 0 && (config->isMappedTo("a", input) || config->isMappedTo("b", input) || config->isMappedTo("select", input)))
	{
		delete this;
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
	prompts.push_back(HelpPrompt("b", "CLOSE"));
	return prompts;
}
