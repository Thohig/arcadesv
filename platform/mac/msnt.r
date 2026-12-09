/* Resources for the Mac OS application. */
#include "Processes.r"

/* Overrides Retro68's default SIZE: suspend/resume events, so the game pauses when you
   switch to another program, and enough memory for the 640x480 offscreen frame. */
resource 'SIZE' (-1) {
    reserved,
    acceptSuspendResumeEvents,
    reserved,
    canBackground,
    doesActivateOnFGSwitch,
    backgroundAndForeground,
    dontGetFrontClicks,
    ignoreChildDiedEvents,
    is32BitCompatible,
    notHighLevelEventAware,
    onlyLocalHLEvents,
    notStationeryAware,
    dontUseTextEditServices,
    reserved,
    reserved,
    reserved,
    4 * 1024 * 1024,
    3 * 1024 * 1024
};
