/*
 * Save-file version marker and encryption key.
 *
 * A saved game is the raw memory image from `version' up to sbrk(0) (see
 * save.c), so vers.o is linked first (see the Makefile) to make `version'
 * the lowest-addressed byte of the saved region.  `encstr' is declared
 * before `version' on purpose: it sits below the saved region, so the key
 * is never written into the save file and survives a restore -- letting
 * it decrypt the incoming image.  Bump `version' whenever the saved
 * layout changes, to reject stale save files.
 *
 * @(#)vers.c	1.48 (A.I. Design) XX/XX/XX
 */

char encstr[] = "\247\104\323\061\215\276\043\351\112\207\266\035\310\164\251\013\236\147\322\055\251\142\324\237\073\255\263\214\147\042\327\224\056\054\252\174\071\265\075\357\053\343\073\311\135\341\140";

char version[] = "@(#)rogue 1.48 (save format 1)";
