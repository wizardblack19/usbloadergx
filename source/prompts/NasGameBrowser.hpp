/****************************************************************************
 * NAS game browser prompt
 ***************************************************************************/
#ifndef NAS_GAME_BROWSER_HPP_
#define NAS_GAME_BROWSER_HPP_

//! Modal browser: lists remote NAS games from configured share/directory.
//! Returns number of listed games, or <0 on cancel/error already shown.
int ShowNasGameBrowser();

#endif
