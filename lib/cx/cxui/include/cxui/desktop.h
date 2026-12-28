#pragma once

/// @file desktop.h
/// @brief The clipboard, the monitors and other desktop services

#include <cx/closure.h>
#include <cxui/cxui_shared.h>
#include <cxui/image.h>

CX_C_BEGIN

/// @defgroup cxui_desktop Desktop
/// @ingroup cxui
/// @{
/// UI thread only, like the rest of cxui.
///
/// **Clipboard text** is UTF-8, with lines ending in `\n`. On Windows, line ends are changed to
/// `\r\n` on the way out and back to `\n` on the way in, so other programs see the lines.
///
/// **Monitor rectangles** are in the platform's screen units, the same as window placement's
/// (CxUiPlacement): physical pixels on Windows, device-independent pixels on Linux, points on
/// macOS. A monitor's **id** finds it again on a later run, when monitors may be listed in
/// another order; save it with the program's settings rather than the monitor's position in
/// the list.
///
/// @code
///   cxuiClipboardSetText(_SL("copied\n"));
///
///   sa_CxUiMonitor mons = { 0 };
///   cxuiMonitors(&mons);
///   for (int32 i = 0; i < saSize(mons); i++) {
///       if (strEq(mons.a[i].id, savedId))
///           cxuiWindowSetFullscreen(win, CXUI_FULLSCREEN_Monitor, &mons.a[i]);
///   }
///   saDestroy(&mons);
/// @endcode

/// Puts text on the clipboard, replacing what was there
///
/// On Linux the text stays on the clipboard after the program ends only if the desktop runs a
/// clipboard manager.
///
/// @param text The text
/// @return false if the clipboard couldn't be used
bool cxuiClipboardSetText(_In_opt_ strref text);

/// Gets the text on the clipboard
///
/// On Linux, while another program is asked for the text, this waits with the UI queue and timers
/// still running, as a message box does.
///
/// @param out Receives the text; emptied if there is none
/// @return true if the clipboard held text
bool cxuiClipboardGetText(_Inout_ string* out);

/// Puts an image on the clipboard, replacing what was there
///
/// Other programs get it in the formats usual on the platform, with its transparency where they
/// support it. On Linux it stays after the program ends only as text does.
///
/// @param img The image; it isn't needed any more once this returns
/// @return false if the clipboard couldn't be used
bool cxuiClipboardSetImage(_In_ CxUiImage* img);

/// Lists the monitors
///
/// @param out Array of CxUiMonitor, which is cleared first, and set up if it is `{ 0 }`; the
/// primary monitor comes first
/// @return How many there are; 0 if the platform can't tell
int32 cxuiMonitors(_Inout_ sa_CxUiMonitor* out);

/// Copies a monitor, to keep it apart from the list it came from
///
/// @param out Receives the copy; whatever it held is destroyed first
/// @param m The monitor
void cxuiMonitorCopy(_Inout_ CxUiMonitor* out, _In_ const CxUiMonitor* m);

/// Frees the strings in a monitor kept apart from a list, and clears it
///
/// @param m The monitor
void cxuiMonitorDestroy(_Inout_ CxUiMonitor* m);

/// Gets how close together two clicks must be to make a double click
///
/// Canvases already report double clicks; this is for telling them apart in some other way.
///
/// @param time Receives the longest time between the clicks, in microseconds
/// @param distance Receives how far apart they may be, in physical pixels
void cxuiDoubleClick(_Out_ int64* time, _Out_ int32* distance);

/// Keeps the screen saver from starting, and the display from going to sleep
///
/// For a program that is watched rather than used, such as a game or a video player. Turn it off
/// when that ends; it ends anyway when cxui shuts down. Calling it again while it is on changes
/// the reason.
///
/// @param on true to keep the display awake, false to let it sleep again
/// @param reason Why, which Linux and macOS can show to users; NULL for a general one
/// @return false if the request couldn't be made
///
/// Example:
/// @code
///   cxuiKeepDisplayAwake(true, _SL("Playing a video"));
///   ...
///   cxuiKeepDisplayAwake(false, NULL);
/// @endcode
bool cxuiKeepDisplayAwake(bool on, _In_opt_ strref reason);

/// Hands this process's right to bring a window forward to another process
///
/// For a second copy of a program that asks the first to show its window, then exits: send the
/// token to the first copy, which passes it to cxuiWindowRaise(). Call this before showing any
/// window, and on Linux before cxui starts, because GTK takes the token from the environment
/// when it starts. Any thread.
///
/// - **Linux**: the activation token the desktop started this process with (XDG_ACTIVATION_TOKEN
///   on Wayland, DESKTOP_STARTUP_ID on X11).
/// - **Windows**: there is no token, but any process may bring a window forward until the user
///   next uses the keyboard or mouse.
/// - **macOS**: nothing; opening an app that is already running brings it forward.
///
/// @param token Receives the token, or is set to empty
/// @return true if there is a token to send
bool cxuiHandOffActivation(_Inout_ string* token);

/// Called when monitors are connected, disconnected or rearranged, or their settings change
///
/// Raised on the UI thread, with no arguments; call cxuiMonitors() again for the new list. Attach
/// with cchainAttach().
extern cchain cxuiMonitorsChangedNotify;

/// @}  // end of cxui_desktop group

CX_C_END
