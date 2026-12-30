#include <string>
#include "views/gamelist/IGameListView.h"

#include "guis/GuiGamelistOptions.h"
#include "guis/GuiGameInfo.h"
#include "FileData.h"
#include "views/UIModeController.h"
#include "views/ViewController.h"
#include "Sound.h"
#include "Window.h"

void IGameListView::setThemeName(std::string name)
{
	mCustomThemeName = name;
}

bool IGameListView::input(InputConfig* config, Input input)
{
	if (handleSelect(config, input, false))
		return true;

	// Ctrl-R to reload a view when debugging
	if(Settings::getInstance()->getBool("Debug") && config->getDeviceId() == DEVICE_KEYBOARD &&
		(SDL_GetModState() & (KMOD_LCTRL | KMOD_RCTRL)) && input.id == SDLK_r && input.value != 0)
	{
		LOG(LogDebug) << "reloading view";
		ViewController::get()->reloadGameListView(this, true);
		return true;
	}

	return GuiComponent::input(config, input);
}

void IGameListView::setTheme(const std::shared_ptr<ThemeData>& theme)
{
	mTheme = theme;
	onThemeChanged(theme);
}

HelpStyle IGameListView::getHelpStyle()
{
	HelpStyle style;
	style.applyTheme(mTheme, getName());
	return style;
}

void IGameListView::render(const Transform4x4f& parentTrans)
{
	Transform4x4f trans = parentTrans * getTransform();

	float scaleX = trans.r0().x();
	float scaleY = trans.r1().y();

	Vector2i pos((int)Math::round(trans.translation()[0]), (int)Math::round(trans.translation()[1]));
	Vector2i size((int)Math::round(mSize.x() * scaleX), (int)Math::round(mSize.y() * scaleY));

	Vector2f clipPos(trans.translation().x(), trans.translation().y());
	if (!Renderer::isVisibleOnScreen(clipPos.x(), clipPos.y(), size.x(), size.y()))
		return;

	Renderer::pushClipRect(pos, size);
	renderChildren(trans);
	Renderer::popClipRect();
}

static const int HOLD_SELECT_MS = 500;

bool IGameListView::handleSelect(InputConfig* config, Input input, bool grid)
{
	if (UIModeController::getInstance()->isUIModeKid() || !config->isMappedTo("select", input))
		return false;

	if (input.value)
	{
		// Wait for the release, or for update() to see the hold.
		mSelectHeldMs = 0;
		mSelectGrid = grid;
		return true;
	}

	if (mSelectHeldMs < 0)
		return true; // the hold already opened the details box
	mSelectHeldMs = -1;
	Sound::getFromTheme(mTheme, getName(), "menuOpen")->play();
	mWindow->pushGui(new GuiGamelistOptions(mWindow, this->mRoot->getSystem(), grid));
	return true;
}

void IGameListView::update(int deltaTime)
{
	if (mSelectHeldMs >= 0)
	{
		mSelectHeldMs += deltaTime;
		if (mSelectHeldMs >= HOLD_SELECT_MS)
		{
			FileData* game = getCursor();
			if (game != nullptr && game->getType() == GAME && !game->isPlaceHolder())
			{
				mSelectHeldMs = -1;
				Sound::getFromTheme(mTheme, getName(), "menuOpen")->play();
				mWindow->pushGui(new GuiGameInfo(mWindow, game));
			}
			// On a folder the hold does nothing more: the release still opens the options menu.
		}
	}
	GuiComponent::update(deltaTime);
}
