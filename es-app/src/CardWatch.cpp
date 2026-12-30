#include "CardWatch.h"

#include "guis/GuiMsgBox.h"
#include "EsLocale.h"
#include "Log.h"
#include "Window.h"

#include <fstream>
#include <sstream>
#include <string>
#include <sys/stat.h>

namespace
{
	const char* GAMES_MOUNT = "/roms2";
	const int CHECK_EVERY_MS = 3000;

	bool checked = false;   // /etc/fstab has been read
	bool expected = false;  // the system uses a second card
	bool warned = false;    // a warning is showing, or was shown for this removal
	int sinceCheck = CHECK_EVERY_MS; // the first check runs at once

	// True when /etc/fstab mounts something at /roms2 on a line that isn't a comment.
	bool fstabUsesSecondCard()
	{
		std::ifstream fstab("/etc/fstab");
		std::string line;
		while (std::getline(fstab, line))
		{
			std::istringstream fields(line);
			std::string device, mountPoint;
			if (!(fields >> device >> mountPoint)) continue;
			if (device.empty() || device[0] == '#') continue;
			if (mountPoint == GAMES_MOUNT) return true;
		}
		return false;
	}

	// True when /roms2 is mounted and the device behind it still exists. A card pulled out can stay listed as
	// mounted for a while, so the device itself is looked at too.
	bool secondCardPresent()
	{
		std::ifstream mounts("/proc/mounts");
		std::string line;
		while (std::getline(mounts, line))
		{
			std::istringstream fields(line);
			std::string device, mountPoint;
			if (!(fields >> device >> mountPoint)) continue;
			if (mountPoint != GAMES_MOUNT) continue;
			if (device.compare(0, 5, "/dev/") != 0) return true; // not a plain device: nothing more to check
			struct stat info;
			return stat(device.c_str(), &info) == 0;
		}
		return false;
	}
}

void CardWatch::update(Window* window, int deltaTime)
{
	if (!checked)
	{
		checked = true;
		expected = fstabUsesSecondCard();
		LOG(LogInfo) << "CardWatch: second card " << (expected ? "is in use, watching " : "is not in use, not watching ") << GAMES_MOUNT;
	}
	if (!expected) return;

	sinceCheck += deltaTime > 0 ? deltaTime : 0;
	if (sinceCheck < CHECK_EVERY_MS) return;
	sinceCheck = 0;

	if (secondCardPresent())
	{
		warned = false;
		return;
	}
	if (warned) return;
	warned = true;
	LOG(LogWarning) << "CardWatch: the second card (TF2) is missing";
	window->pushGui(new GuiMsgBox(window,
		_("CARD 2 (TF2) IS MISSING") + "\n\n" +
		_("The games card in the second slot isn't there, so its games can't be played.") + "\n\n" +
		_("Turn the handheld off, push the card back in until it clicks, then turn it on again."),
		_("OK"), nullptr, ICON_WARNING));
}
