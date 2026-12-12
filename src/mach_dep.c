/*
 * Various installation dependent routines
 *
 * The PC hardware layer (BIOS/DOS software interrupts, the DMA screen,
 * the timer-tick clock, and CTRL-BREAK vectoring) is gone; terminal
 * setup, signals, the RNG seed, and keyboard input now follow BSD
 * rogue 5.2.
 *
 * @(#)mach_dep.c	1.4 (A.I. Design) 12/1/84
 */

#include <curses.h>
#include <signal.h>
#include <time.h>
#include <sys/file.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include "rogue.h"

/*
 * The score file.  The Makefile sets SCOREFILE for the installation
 * (/usr/games/lib/rogue_roll); rogue.h supplies a local default.
 */
char	s_score[MAXSTR] = SCOREFILE;
int	sc_fd = -1;			/* open score file, or -1 */

/*
 * open_score:
 *	Open the score file for reading and writing, then give up any
 *	setuid/setgid privilege: the score file is the only thing the
 *	game needs it for, and the save and options files must belong
 *	to the player.
 */
open_score()
{
    register int i;
    struct stat sbuf, sbuf2;

    while ((i = open("/dev/null", O_RDWR)) >= 0 && i < 3)
	continue;
    if (i >= 3)
	close(i);
    if (lstat(s_score, &sbuf) < 0 || (sbuf.st_mode & S_IFMT) != S_IFREG
	|| sbuf.st_nlink != 1)
	    sc_fd = -1;
    else if ((sc_fd = open(s_score, O_RDWR|O_NONBLOCK|O_NOFOLLOW)) >= 0
	&& (sc_fd < 3 || fstat(sc_fd, &sbuf2) < 0
	|| sbuf2.st_dev != sbuf.st_dev || sbuf2.st_ino != sbuf.st_ino))
    {
	close(sc_fd);
	sc_fd = -1;
    }
    if ((setregid(getgid(), getgid()) < 0 || setreuid(getuid(), getuid()) < 0)
	&& (getegid() != getgid() || geteuid() != getuid()))
    {
	perror("rogue");
	exit(1);
    }
}

/*
 * lock_sc:
 *	Hold the score file while it is being read and rewritten, so two
 *	games ending at once don't lose a score.
 */
lock_sc()
{
    flock(sc_fd, LOCK_EX);
}

/*
 * unlock_sc:
 *	Let go of the score file.
 */
unlock_sc()
{
    flock(sc_fd, LOCK_UN);
}

/*
 * setup:
 *	Get starting setup for all games
 */
setup()
{
    int quit(), endit(), auto_save();

    /*
     * make sure that large terminals don't overflow the bounds
     * of the program
     */
    if (LINES > MAXLINES)
	LINES = MAXLINES;
    if (COLS > MAXCOLS)
	COLS = MAXCOLS;
    sprintf(prbuf, "%d", LINES);
    setenv("LINES", prbuf, 1);
    sprintf(prbuf, "%d", COLS);
    setenv("COLUMNS", prbuf, 1);
#ifdef NCURSES_VERSION
    resizeterm(LINES, COLS);
#endif
    maxrow = 23;
    if (COLS == 40)
	maxrow = 22;
    expert = terse;		/* seed the live terse toggle from the option */
    /*
     * Ignore an interrupt (CTRL-BREAK on the PC): Q quits.
     */
    signal(SIGHUP, auto_save);
#ifdef SIGXFSZ
    signal(SIGXFSZ, SIG_IGN);
#endif
    signal(SIGINT, SIG_IGN);
    signal(SIGQUIT, endit);
    crmode();				/* cbreak mode */
    noecho();				/* echo off */
    /*
     *   keypad() -- arrow / keypad / function keys arrive as KEY_* codes,
     *		    which readchar() maps to command letters via key_trans().
     */
    keypad(stdscr, TRUE);
}

/*
 * rand_seed:
 *	returns a seed for a random number generator
 */
rand_seed()
{
#ifdef DEBUG
    return ++dnum;
#else
    return ((int) time((time_t *) 0) + getpid());
#endif
}

/*
 * flush_type:
 *	Flush typeahead for traps, etc. -- discard the macro buffer and
 *	any keystrokes already waiting at the terminal.
 */
flush_type()
{
    type_ahead = "";
    flushinp();
}

/*
 * key_trans:
 *	Map the curses KEY_* codes for the arrow pad, keypad corners and
 *	function keys onto rogue command letters -- the replacement for
 *	the IBM scan-code table (the old xtab[]).  Ordinary keys pass
 *	straight through; keys with no letter come back above 0377.
 */
static
key_trans(k)
int k;
{
    switch (k)
    {
	case KEY_UP:				return 'k';
	case KEY_DOWN:				return 'j';
	case KEY_LEFT:				return 'h';
	case KEY_RIGHT:				return 'l';
	case KEY_HOME: case KEY_A1:		return 'y';	/* up-left */
	case KEY_PPAGE: case KEY_A3:		return 'u';	/* up-right */
	case KEY_END: case KEY_LL: case KEY_C1:	return 'b';	/* down-left */
	case KEY_NPAGE: case KEY_C3:		return 'n';	/* down-right */
	case KEY_B2:				return '.';	/* rest */
	case KEY_IC:				return 'f';	/* find */
	case KEY_DC:				return 's';	/* search */
	case KEY_F(1):				return '?';
	case KEY_F(2):				return '/';
	case KEY_F(3):				return 'a';	/* again */
	case KEY_F(4):				return 022;	/* repeat msg */
	case KEY_F(5):				return 'c';	/* call */
	case KEY_F(6):				return 'D';	/* discovered */
	case KEY_F(7):				return 'i';	/* inventory */
	case KEY_F(8):				return '^';	/* trap id */
	case KEY_F(9):				return 006;	/* do macro */
	case KEY_F(10):				return '!';	/* shell */
	case KEY_BACKSPACE:			return '\b';
	case KEY_ENTER:				return '\r';
	default:				return k;
    }
}

/*
 * rdkey:
 *	Read a key from the terminal.  If there is nothing more to read
 *	there, because the terminal has gone away, leave the game.
 */
rdkey()
{
    register int c, cnt = 0;

    while ((c = getch()) == EOF)
	if (++cnt > 100)
	    auto_save();
    return (c);
}

/*
 * readchar:
 *	Return the next input character, from the macro or the keyboard.
 */
readchar()
{
    register int ch;
    char c;

    if (*type_ahead)
	return (*type_ahead++);
    if (rg_replay(&c))			/* a key of a saved game */
	ch = (unsigned char) c;
    else
    {
	/*
	 * Flush pending output before we block: 4.3 getch() does not
	 * refresh (the PC drew to screen memory instantly and never
	 * needed to).
	 */
	keep_scr();
	refresh();
	while ((ch = key_trans(rdkey())) > 0377)
	    keep_scr();
	rg_key(ch);
    }
    if (ch == ESCAPE)
	count = 0;
    return (ch);
}

/*
 * The strictest alignment of anything newmem() hands out
 */
#define MEMALIGN	sizeof (union { long l; double d; char *p; })

/*
 * newmem:
 *	memory allocater
 *	- motto: allocate or die trying
 */
char *
newmem(nbytes, clrflag)
unsigned nbytes;
int clrflag;
{
    register char *newaddr;
    register unsigned pad;

    /*
     * Start the block where a long, a double or a pointer can go
     */
    pad = (unsigned) ((unsigned long) sbrk(0) % MEMALIGN);
    if (pad != 0 && sbrk(MEMALIGN - pad) == (char *) -1)
	fatal("No Memory");
    newaddr = sbrk(nbytes);
    if (newaddr == (char *) -1)
	fatal("No Memory");
    end_mem = newaddr + nbytes;
    return (newaddr);
}
