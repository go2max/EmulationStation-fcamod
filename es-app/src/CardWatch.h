#pragma once
#ifndef ES_APP_CARD_WATCH_H
#define ES_APP_CARD_WATCH_H

class Window;

// Warns when the games card (the second card, TF2) is missing.
// The system says it uses a second card by listing /roms2 in /etc/fstab. While the menu is on screen, this checks
// every few seconds that the card behind /roms2 is still there, and shows a message the player clicks through.
// It warns once per removal: after the card is back, a later removal warns again.
// The first card can't be watched: the system and this menu run from it.
namespace CardWatch
{
	void update(Window* window, int deltaTime);
}

#endif // ES_APP_CARD_WATCH_H
