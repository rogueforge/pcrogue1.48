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
    sc_fd = open(s_score, 2);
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
    maxrow = 23;
    if (COLS == 40)
	maxrow = 22;
    expert = terse;		/* seed the live terse toggle from the option */
    /*
     * Take an interrupt (CTRL-BREAK on the PC) as a request to quit.
     */
    signal(SIGHUP, auto_save);
    signal(SIGINT, quit);
    signal(SIGQUIT, endit);
    crmode();				/* cbreak mode */
    noecho();				/* echo off */
#ifdef NCURSES_VERSION
    /*
     * Modern ncurses tier (sketch -- only compiled when built against
     * ncurses, so the 4.3 build is untouched):
     *   keypad() -- arrow / keypad / function keys arrive as KEY_* codes,
     *		    which readchar() maps to command letters via key_trans().
     */
    keypad(stdscr, TRUE);
#endif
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
    register int flag;

    typeahead = "";
    flag = _tty.sg_flags;
    _tty.sg_flags |= RAW;
    stty(_tty_ch, &_tty);
    _tty.sg_flags = flag;
    stty(_tty_ch, &_tty);
}

#ifdef NCURSES_VERSION
/*
 * key_trans (sketch):
 *	Map the ncurses KEY_* codes for the arrow pad, keypad corners and
 *	function keys onto rogue command letters -- the modern replacement
 *	for the IBM scan-code table (the old xtab[]).  Ordinary keys
 *	pass straight through.  Only compiled on an ncurses build.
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
	case KEY_B2:				return '.';	/* keypad centre = rest */
	case KEY_IC:				return '>';	/* insert -> descend */
	case KEY_DC:				return 's';	/* delete -> search */
	case KEY_F(1):				return '?';
	case KEY_F(2):				return '/';
	case KEY_F(3):				return 'a';	/* again */
	case KEY_F(4):				return 022;	/* ^R redraw */
	case KEY_F(5):				return 'c';	/* call */
	case KEY_F(6):				return 'D';	/* discovered */
	case KEY_F(7):				return 'i';	/* inventory */
	case KEY_F(8):				return '^';	/* identify trap */
	case KEY_F(9):				return 006;	/* ^F run macro */
	case KEY_F(10):				return '!';	/* shell */
	default:				return k;
    }
}
#endif

/*
 * rdkey:
 *	Read a key from the terminal.  If there is nothing more to read
 *	there, because the terminal has gone away, save the game.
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
    register byte ch;

    if (*typeahead)
	return (*typeahead++);
    /*
     * Flush pending output before we block: 4.3 getch() does not
     * refresh (the PC drew to screen memory instantly and never
     * needed to).
     */
    refresh();
    ch = rdkey();
#ifdef NCURSES_VERSION
    /*
     * Sketch: fold arrow/function keys into command letters.  NOTE -- a
     * real port must capture getch() into an int first (KEY_* codes are
     * > 255 and do not fit in a byte); the shared byte-ch path above is
     * left untouched here.
     */
    ch = key_trans(ch);
#endif
    if (ch == ESCAPE)
	count = 0;
    return (ch);
}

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

    newaddr = sbrk(nbytes);
    if (newaddr == (char *) -1)
	fatal("No Memory");
    end_mem = newaddr + nbytes;
    if ((unsigned) end_mem & 1)
	end_mem = sbrk(1);
    return (newaddr);
}
