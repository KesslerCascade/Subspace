#pragma once

/// @file quit.h
/// @brief Requests from outside the program to quit: Ctrl+C, termination signals, a closed console

/// @defgroup sys_quit Quit Requests
/// @ingroup sys
/// @{
///
/// Lets a program end cleanly when it is asked to quit from outside: Ctrl+C in its terminal,
/// `kill` or a session ending (SIGTERM), its terminal going away (SIGHUP), and on Windows the
/// console's Ctrl+C, Ctrl+Break, close and shutdown events.
///
/// Until quitCatchRequests() is called, the platform's default applies, which usually ends the
/// program at once: no state saved, no files flushed. Once it has been called, each request
/// calls the closures attached to #quitRequestNotify instead, and the program decides what to
/// do. Catching is opt-in because it takes over process-wide handling that a program may want
/// to keep.
///
/// - **Each kind of request is caught once.** After one arrives, that signal or console event
///   goes back to the platform's default, so a second Ctrl+C still ends a program that has
///   stopped responding. A program that declines to quit calls quitCatchRequests() again to
///   catch the next one too.
/// - **A signal ignored when catching starts stays ignored** (Unix), so a program started with
///   `nohup` or as a background job keeps the handling its parent chose.
/// - **Closing and shutdown can't be declined on Windows.** The system ends the process
///   soon after the closures return (about 5 seconds for a closed console). Only console
///   programs get these events; a windowed program learns of a session ending through its
///   windows.
/// - **Programs started by cx** (procLaunch()) get every signal back at its default, whatever
///   this process does with them.
///
/// Example:
/// @code
///   static bool onQuit(stvlist* cvars, stvlist* args)
///   {
///       eventSignal((Event*)stvlNextPtr(cvars));
///       return true;
///   }
///
///   cchainAttach(&quitRequestNotify, onQuit, stvar(ptr, &app->quit));
///   quitCatchRequests();
///   eventWait(&app->quit);    // returns on Ctrl+C, SIGTERM, and so on
///   // save state and exit normally
/// @endcode

#include <cx/closure/cchain.h>
#include <cx/cx.h>

CX_C_BEGIN

/// Why the program is asked to quit
typedef enum QuitReason {
    QUIT_Interrupt = 1,   ///< Ctrl+C in the terminal (SIGINT); Ctrl+C or Ctrl+Break in a Windows console
    QUIT_Terminate,       ///< Asked by another process or the system (SIGTERM)
    QUIT_Hangup,          ///< The terminal went away (SIGHUP), or the Windows console was closed
    QUIT_Session,         ///< The system is shutting down (Windows consoles)
} QuitReason;

/// Called when the program is asked to quit, once quitCatchRequests() has been called
///
/// The closures get the reason as their argument (`stvar(int32, reason)`, a #QuitReason). They
/// run on a thread of their own, never in a signal handler, so they may use any cx call; keep
/// them short, since they are what stands between the request and the program's response: set
/// a flag, signal an Event, or post work to another thread. Attach with cchainAttach().
extern cchain quitRequestNotify;

/// Starts catching quit requests, or catches the next one again after one has arrived
///
/// @return true if requests are caught; false where the platform has none to catch
_Success_(return) bool quitCatchRequests(void);

/// Stops catching quit requests, putting back the handling there was before quitCatchRequests()
void quitReleaseRequests(void);

CX_C_END

/// @}
