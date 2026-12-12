/* Resources for the Mac OS application. */
#include "Processes.r"

/* Overrides Retro68's default SIZE: suspend/resume events, so the game pauses when you
   switch to another program, and enough memory for the 640x480 offscreen frame and the largest region's pictures (Skogen,
   with its strawberry set, the Christmas pictures and the story pictures of the three pairs: 3.3 MB). */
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
    8 * 1024 * 1024,
    7 * 1024 * 1024
};
