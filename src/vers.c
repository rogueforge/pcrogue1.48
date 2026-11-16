/*
 * Save-file version marker and encryption key.
 *
 * A saved game starts with `version' (see rg.c), and is encrypted with
 * `encstr'.  Change `version' whenever the form of a saved game
 * changes, to refuse saved games of the old form.
 *
 * @(#)vers.c	1.48 (A.I. Design) XX/XX/XX
 */

char encstr[] = "\247\104\323\061\215\276\043\351\112\207\266\035\310\164\251\013\236\147\322\055\251\142\324\237\073\255\263\214\147\042\327\224\056\054\252\174\071\265\075\357\053\343\073\311\135\341\140";

char version[] = "@(#)rogue 1.48 (save format 3)";
