/*
 * Various input/output functions
 *
 * @(#)io.c	1.4 (A.I. Design) 12/10/84
 */

#include <curses.h>
#include <sys/types.h>
#include <sys/time.h>
#include "rogue.h"
#include "extern.h"

extern char *stccpy(), *stpchr();

#define AC(a) (-((a) - 11))
char *strpbrk();
#define PT(i, j) ((COLS == 40) ? i : j)
/*
 * msg:
 *	Display a message at the top of the screen.
 */
extern char *msgbuf;
static int newpos = 0;

/* VARARGS1 */

ifterse(char *tfmt, char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    if (expert)
	doadd(tfmt, ap);
    else
	doadd(fmt, ap);
    va_end(ap);
    endmsg();
}

/*
 * msg:
 *	Display a message at the top of the screen.
 */
msg(char *fmt, ...)
{
    va_list ap;

    /*
     * if the string is "", just clear the line
     */
    if (*fmt == '\0')
    {
	move(0, 0);
	clrtoeol();
	mpos = 0;
	return;
    }
    /*
     * otherwise add to the message and flush it out
     */
    va_start(ap, fmt);
    doadd(fmt, ap);
    va_end(ap);
    endmsg();
}

/*
 * addmsg:
 *	Add things to the current message
 */
/* VARARGS1 */
addmsg(char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    doadd(fmt, ap);
    va_end(ap);
}

/*
 * endmsg:
 *	Display a new msg (giving him a chance to see the previous one
 *	if it is up there with the -More-)
 */
endmsg()
{
    if (save_msg)
	strcpy(huh, msgbuf);
    if (mpos)
    {
	look(FALSE);
	move(0, mpos);
	more(" More ");
    }
    /*
     * All messages should start with uppercase, except ones that
     * start with a pack addressing character
     */
    if (islower(msgbuf[0]) && msgbuf[1] != ')')
	msgbuf[0] = toupper(msgbuf[0]);
    putmsg(0, msgbuf);
    mpos = newpos;
    newpos = 0;
}

/*
 * More:
 *	tag the end of a line and wait for a space
 */
more(msg)
char *msg;
{
    int x, y;
    register int i, msz;
    char mbuf[80];
    int morethere = TRUE;
    int covered = FALSE;

    msz = strlen(msg);
    getxy(&x, &y);
    /*
     * it is reasonable to assume that if the you are no longer
     * on line 0, you must have wrapped.
     */
    if (x != 0)
    {
	x = 0;
	y = COLS;
    }
    if ((y + msz) > COLS)
    {
	move(x, y = COLS - msz);
	covered = TRUE;
    }

    for (i = 0; i < msz; i++)
    {
	mbuf[i] = inch();
	if ((i + y) < (COLS - 2))
	    move(x, y + i + 1);
	mbuf[i + 1] = 0;
    }

    move(x, y);
    standout();
    addstr(msg);
    standend();

    while (readchar() != ' ')
    {
	if (covered && morethere)
	{
	    move(x, y);
	    addstr(mbuf);
	    morethere = FALSE;
	}
	else if (covered)
	{
	    move(x, y);
	    standout();
	    addstr(msg);
	    standend();
	    morethere = TRUE;
	}
    }
    move(x, y);
    addstr(mbuf);
    refresh();
}

/*
 * doadd:
 *	Perform an add onto the message buffer
 */
doadd(fmt, args)
char *fmt;
va_list args;
{
    vsprintf(&msgbuf[newpos], fmt, args);
    newpos = strlen(msgbuf);
}

/*
 * putmsg:
 *	put a msg on the line, make sure that it will fit, if it won't
 *	scroll msg sideways until he has read it all
 */
putmsg(msgline, msg)
int msgline;
char *msg;
{
    register char *curmsg, *lastmsg = 0, *tmpmsg;
    int curlen;

    curmsg = msg;
    do
    {
	scroll_msg(msgline, lastmsg, curmsg);
	newpos = curlen = strlen(curmsg);
	if (curlen > COLS)
	{
	    more(" Cont ");
	    lastmsg = curmsg;
	    do
	    {
		tmpmsg = strpbrk(curmsg, " ");
		/*
		 * If there are no blanks in line
		 */
		if ((tmpmsg == 0 || tmpmsg >= &lastmsg[COLS])
		    && lastmsg == curmsg)
		{
		    curmsg = &lastmsg[COLS];
		    break;
		}
		if ((tmpmsg >= (lastmsg + COLS)) || (strlen(curmsg) < COLS))
		    break;
		curmsg = tmpmsg + 1;
	    } while (1);
	}
    } while (curlen > COLS);
}

/*
 * scroll_msg:  scroll a message accross the line
 */
scroll_msg(msgline, str1, str2)
int msgline;
char *str1, *str2;
{
    char *fmt;
    register int x, y;

    if (COLS > 40)
	fmt = "%.80s";
    else
	fmt = "%.40s";

    if (str1 == 0)
    {
	move(msgline, 0);
	if (strlen(str2) < COLS)
	    clrtoeol();
	printw(fmt, str2);
    }
    else
	while (str1 <= str2)
	{
	    move(msgline, 0);
	    printw(fmt, str1++);
	    if (strlen(str1) < (COLS - 1))
		clrtoeol();
	}
}


/*
 * status:
 *	Display the important stats line.  Keep the cursor where it was.
 */
status()
{
    int oy, ox;
    char nbuf[16];
    static int s_hungry;
    static int s_lvl, s_pur = -1, s_hp, s_ac = 0;
    static str_t s_str;
    static int s_elvl = 0;
    static char *state_name[] =
    {
	"      ", "Hungry", "Weak", "Faint", "?"
    };

    getyx(stdscr, oy, ox);
    if (is_color)
	yellow();

    /*
     * Level:
     */
    if (s_lvl != level)
    {
	s_lvl = level;
	move(PT(22, 23), 0);
	printw("Level:%-4d", level);
    }

    /*
     * Hits:
     */
    if (s_hp != pstats.s_hpt)
    {
	s_hp = pstats.s_hpt;
	move(PT(22, 23), 12);
	sprintf(nbuf, "%d(%d)", pstats.s_hpt, max_hp);
	printw("Hits:%-9s", nbuf);	/* pad over a wider old value */
    }

    /*
     * Str:
     */
    if (pstats.s_str != s_str)
    {
	s_str = pstats.s_str;
	move(PT(22, 23), 26);
	sprintf(nbuf, "%d(%d)", pstats.s_str, max_stats.s_str);
	printw("Str:%-9s", nbuf);
    }

    /*
     * Gold
     */
    if (s_pur != purse)
    {
	s_pur = purse;
	move(23, PT(0, 40));
	printw("Gold:%-5u", purse);
    }

    /*
     * Armor:
     */
    if (s_ac != (cur_armor != NULL ? cur_armor->o_ac : pstats.s_arm))
    {
	s_ac = (cur_armor != NULL ? cur_armor->o_ac : pstats.s_arm);
	if (ISRING(LEFT, R_PROTECT))
	    s_ac -= cur_ring[LEFT]->o_ac;
	if (ISRING(RIGHT, R_PROTECT))
	    s_ac -= cur_ring[RIGHT]->o_ac;
	move(23, PT(12, 51));
	printw("Armor:%-2d",
	    AC(cur_armor != NULL ? cur_armor->o_ac : pstats.s_arm));
    }

    /*
     * Exp:
     */
    if (s_elvl != pstats.s_lvl)
    {
	s_elvl = pstats.s_lvl;
	move(23, PT(22, 60));
	printw("%-12s", he_man[s_elvl - 1]);
    }

    /*
     * Hungry state
     */
    if (s_hungry != hungry_state)
    {
	s_hungry = hungry_state;
	move(PT(24, 23), PT(28, 73));
	addstr(state_name[0]);
	move(PT(24, 23), PT(28, 73));
	if (hungry_state)
	{
	    bold();
	    addstr(state_name[hungry_state]);
	    standend();
	}
    }

    if (is_color)
	standend();

    move(oy, ox);
}

/*
 * wait_for
 *	Sit around until the guy types the right key
 */
wait_for(ch)
char ch;
{
    register char c;

    if (ch == '\n')
	while ((c = readchar()) != '\n' && c != '\r')
	    continue;
    else
	while (readchar() != ch)
	    continue;
}

/*
 * show_win:
 *	Function used to display a window and wait before returning
 */
show_win(scr, message)
WINDOW *scr;
char *message;
{
    mvwaddstr(scr, 0, 0, message);
    touchwin(scr);
    wmove(scr, hero.y, hero.x);
    wrefresh(scr);
    wait_for(' ');
    clearok(curscr, TRUE);		/* redraw all of the map on return */
    touchwin(stdscr);
}

/*
 * getinfo:
 *	This routine reads information from the keyboard
 *	It should do all the strange processing that is
 *	needed to retrieve sensible data from the user
 */
getinfo(str, size)
char *str;
int size;
{
    register char *retstr, ch;
    int readcnt = 0;
    int wason, ret = 1;

    retstr = str;
    *str = 0;
    wason = cursor(TRUE);
    crmode();			/* read a key at a time, and echo the keys */
    noecho();			/* ourselves (below) */
    while (ret == 1)
    {
	refresh();		/* show the prompt + typed text (getch won't) */
	switch (ch = getkey())
	{
	    case ESCAPE:
		while (str != retstr)
		{
		    backspace();
		    readcnt--;
		    str--;
		}
		ret = *str = ESCAPE;
		cursor(wason);
		break;
	    case '\b':
	    case '\177':		/* DEL -- the usual unix erase key */
		if (str != retstr)
		{
		    backspace();
		    readcnt--;
		    str--;
		}
		break;
	    default:
		if (readcnt >= size)
		{
		    putchar('\007');
		    break;
		}
		readcnt++;
		addch(ch);
		*str++ = ch;
		if ((ch & 0x80) == 0)
		    break;
	    case '\n':
	    case '\r':
		*str = 0;
		cursor(wason);
		ret = ch;
		break;
	}
    }
    return ret;
}

/*
 * getkey:
 *	Read a key for getinfo(), passing over the function keys and
 *	taking the backspace key for a backspace.
 */
getkey()
{
    register int c;
    char k;

    if (rg_replay(&k))			/* a key of a saved game */
	return ((unsigned char) k);
    keep_scr();
    while ((c = rdkey()) > 0377)
	if (c == KEY_BACKSPACE)
	{
	    c = '\b';
	    break;
	}
	else
	    keep_scr();
    rg_key(c);
    return (c);
}

/*
 * backspace:
 *	Erase the character before the cursor.
 */
backspace()
{
    int x, y;

    getxy(&x, &y);
    if (--y < 0)
	y = 0;
    move(x, y);
    putchr(' ');
}

/*
 * str_attr:
 *	format a string with attributes.
 *
 *	formats:
 *	    %i - the following character is turned inverse vidio
 *	    %I - All characters upto %$ or null are turned inverse vidio
 *	    %u - the following character is underlined
 *	    %U - All characters upto %$ or null are underlined
 *	    %$ - Turn off all attributes
 *
 *	Attributes do not nest, therefore turning on an attribute while
 *	a different one is in effect simply changes the attribute.
 *
 *	"No attribute" is the default and is set on leaving this routine
 *
 *	Eventually this routine will contain colors and character
 *	intensity attributes.  And I'm not sure how I'm going to interface
 *	this with printf certainly '%' isn't a good choice of characters.
 *	jll.
 */
str_attr(str)
char *str;
{
#ifdef LUXURY
    register int is_attr_on = FALSE, was_touched = FALSE;

    while (*str)
    {
	if (was_touched == TRUE)
	{
	    standend();
	    is_attr_on = FALSE;
	    was_touched = FALSE;
	}
	if (*str == '%')
	{
	    str++;
	    switch (*str)
	    {
		case 'u':
		    was_touched = TRUE;
		case 'U':
		    uline();
		    is_attr_on = TRUE;
		    str++;
		    break;
		case 'i':
		    was_touched = TRUE;
		case 'I':
		    standout();
		    is_attr_on = TRUE;
		    str++;
		    break;
		case '$':
		    if (is_attr_on)
			was_touched = TRUE;
		    str++;
		    continue;
	    }
	}
	if ((*str == '\n') || (*str == '\r'))
	{
	    str++;
	    printw("\n");
	}
	else if (*str != 0)
	    addch(*str++);
    }
    if (is_attr_on)
	standend();
#else
    while (*str)
    {
	if (*str == '%')
	{
	    str++;
	    standout();
	}
	addch(*str++);
	standend();
    }

#endif LUXURY
}

/*
 * noterse:
 *	Return str, or the empty string when messages are terse.
 */
char *
noterse(str)
char *str;
{
    return (terse || expert ? nullstr : str);
}

/*
 * Cursor motion stuff to simulate a "no refresh" version of curses
 */

/*
 * Globals
 */
int is_saved = FALSE;			/* an overlay hides the map */
int iscuron = TRUE;			/* is the cursor currently shown? */

static WINDOW *savescr = NULL;		/* saved map image (wdump/wrestor) */

/*
 * nap:
 *	Sleep for msec milliseconds (used by the screen animations).  4.3
 *	curses has no napms(), but select() gives sub-second timing on both
 *	4.3 BSD and modern systems.
 */
nap(msec)
int msec;
{
    struct timeval tv;

    if (rg_playing())			/* a saved game is not shown */
	return;
    tv.tv_sec = msec / 1000;
    tv.tv_usec = (msec % 1000) * 1000;
    select(0, (int *) 0, (int *) 0, (int *) 0, &tv);
}

/*
 * setmem:
 *	Fill count bytes at dst with val.  (The PC C library had this; 4.3
 *	BSD has bzero/bcopy but no arbitrary-byte fill.)
 */
setmem(dst, count, val)
register char *dst;
register int count, val;
{
    while (count-- > 0)
	*dst++ = val;
}

/*
 * beep:
 *	Ring the terminal bell (4.3 curses has no beep()).
 */
beep()
{
    if (!rg_playing())			/* a saved game is not heard */
	putchar('\007');
}


boxch dbl_box[BX_SIZE] = GLYPH_DBL;


/*
 * cursor:
 *	Turn cursor on and off
 */
cursor(ison)
bool ison;
{
    register int oldstate;

    oldstate = iscuron;
    iscuron = ison;
    leaveok(stdscr, !ison);	/* hidden: leave the caret anywhere */
    return (oldstate);
}

/*
 * getrc:
 *	get curent cursor position
 */
getrc(rp, cp)
int *rp, *cp;
{
    getyx(stdscr, *rp, *cp);
}

/*
 * error:
 *	Show a message on line mline, leaving the cursor where it was.
 */
error(mline, msg, a1, a2, a3, a4, a5)
int mline;
char *msg;
int a1, a2, a3, a4, a5;
{
    int row, col;

    getrc(&row, &col);
    move(mline, 0);
    clrtoeol();
    printw(msg, a1, a2, a3, a4, a5);
    move(row, col);
}

/*
 * winit:
 *	Bring up curses (and the colour pairs on a colour build).  The PC
 *	version probed the video BIOS and set up its DMA screen buffer here.
 */
winit(drive)
char drive;
{
    initscr();
    getmaxyx(stdscr, LINES, COLS);
    if (LINES < (COLS == 40 ? 25 : 24) || (COLS < 80 && COLS != 40))
    {
	endwin();
	printf("\nSorry, rogue needs a terminal with at least 24 lines "
	    "and 80 columns.\n");
	exit(1);
    }
    /*
     * NB: do NOT clamp curses' COLS/LINES below the real terminal size here.
     * curses' cursor optimisation assumes COLS is the physical width; making
     * it smaller desyncs the cursor (text lands on the wrong row).  Gameplay
     * is confined to 80 columns by setup()'s clamp, which is safe because
     * the map draws sparsely and every field is positioned with an absolute
     * cursor move.
     */
}

/*
 * wdump:
 *	Snapshot the current screen (the map) so an overlay can be drawn on
 *	top of it and wrestor() can put it back.
 */
wdump()
{
    if (savescr == NULL)
	savescr = newwin(LINES, COLS, 0, 0);
    overwrite(stdscr, savescr);
    is_saved = TRUE;
}

/*
 * wrestor:
 *	Put the saved map back and force a full repaint.
 */
wrestor()
{
    if (savescr != NULL)
    {
	overwrite(savescr, stdscr);
	clearok(curscr, TRUE);
	refresh();
    }
    is_saved = FALSE;
}

/*
 * wclose:
 *	Done with the alternate screen; make sure the cursor is back on.
 */
wclose()
{
    cursor(TRUE);
}

/*
 * drawbox:
 *	Some general drawing routines
 */
drawbox(ul_r, ul_c, lr_r, lr_c)
{
    vbox(dbl_box, ul_r, ul_c, lr_r, lr_c);
}

/*
 * box:
 *	draw a box using given the
 *	upper left coordinate and the lower right
 */
vbox(box, ul_r, ul_c, lr_r, lr_c)
boxch box[BX_SIZE];
int ul_r, ul_c, lr_r, lr_c;
{
    register int i, wason;
    int r, c;

    wason = cursor(FALSE);
    getrc(&r, &c);

    /*
     * draw horizontal boundry
     */
    i = (lr_c - ul_c - 1);
    BOXHLINE(ul_r, ul_c + 1, box[BX_HT], i);
    BOXHLINE(lr_r, ul_c + 1, box[BX_HB], i);
    /*
     * draw vertical boundry
     */
    for (i = ul_r + 1; i < lr_r; i++)
    {
	BOXADD(i, ul_c, box[BX_VW]);
	BOXADD(i, lr_c, box[BX_VW]);
    }
    /*
     * draw corners
     */
    BOXADD(ul_r, ul_c, box[BX_UL]);
    BOXADD(ul_r, lr_c, box[BX_UR]);
    BOXADD(lr_r, ul_c, box[BX_LL]);
    BOXADD(lr_r, lr_c, box[BX_LR]);

    move(r, c);
    cursor(wason);
}

/*
 * center:
 *	center a string.  The tombstone is an 80 column design, so centre
 *	within 80 (not the real COLS) on a wider terminal -- keeps it a tidy
 *	80-wide block in the top-left instead of spread across.
 */
center(row, string)
int row;
char *string;
{
    int w = COLS > 80 ? 80 : COLS;

    mvaddstr(row, (w - strlen(string)) / 2, string);
}



/*
 * blot_out:
 *	region
 *	    (upper left row, upper left column)
 *	    (lower right row, lower right column)
 */
blot_out(ul_row, ul_col, lr_row, lr_col)
int ul_row, ul_col, lr_row, lr_col;
{
    register int r;

    for (r = ul_row; r <= lr_row; r++)
    {
	move(r, ul_col);
	if (lr_col >= COLS - 1)
	    clrtoeol();
	else
	    repchr(' ', lr_col - ul_col + 1);
    }
    move(ul_row, ul_col);
}

/*
 * putchr:
 *	Put one character at the cursor (a PC primitive; now just addch).
 */
putchr(c)
int c;
{
    addch(c);
}

/*
 * repchr:
 *	Draw cnt copies of chr.
 */
repchr(chr, cnt)
int chr, cnt;
{
    while (cnt-- > 0)
	addch(chr);
}

/*
 * keep_scr:
 *	A curses that goes by the window is left with a screen of the
 *	wrong size when the window changes, and makes it over, empty,
 *	when the game comes back from a shell or from being stopped.
 *	Keep the library's screen the size of the window, but no
 *	smaller than the game's, keep a copy of what is on it, and put
 *	that back whenever the screen has been made over.  ncurses
 *	keeps what is on its screen when it changes its size, and
 *	there this does nothing.  LINES and COLS are the library's
 *	own from here on.
 */
#undef LINES
#undef COLS

keep_scr()
{
    static int ky, kx;
    register int y, x;

#ifdef NCURSES_VERSION
    return;
#endif
    if (kw == NULL)
    {
	kw = newwin(rg_lines, rg_cols, 0, 0);
	getmaxyx(stdscr, ky, kx);
    }
    if (LINES < rg_lines)
	LINES = rg_lines;
    if (COLS < rg_cols)
	COLS = rg_cols;
    getmaxyx(curscr, y, x);
    if (y != LINES || x != COLS)
    {
	wresize(curscr, LINES, COLS);
	wresize(stdscr, LINES, COLS);
	ky = 0;
    }
    getmaxyx(stdscr, y, x);
    if (y == ky && x == kx)
	overwrite(stdscr, kw);
    else
    {
	overwrite(kw, stdscr);
	clearok(curscr, TRUE);
	refresh();
	ky = y;
	kx = x;
    }
}
