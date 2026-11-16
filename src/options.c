/*
 * options.c:  read, edit, and save the player's option settings.
 *
 * The interactive editor (option), the ROGUEOPTS parser (parse_opts) and
 * the put_/get_ helpers follow BSD rogue 5.2's options.c -- they are
 * written for exactly this platform (4.3 BSD curses, the hw scratch
 * window, readchar, _tty).  The rogue.opt config file -- read at startup
 * and rewritten by the editor -- is ours; it replaces the PC env.c and
 * spares the player from setting environment variables.
 *
 * Option precedence: built-in defaults, then rogue.opt, then ROGUEOPTS
 * from the environment (which overrides the file); see main.c.
 *
 * @(#)options.c	1.48 (A.I. Design) XX/XX/XX
 */

#include <curses.h>
#include <ctype.h>
#include "rogue.h"

#define	EQSTR(a, b, c)	(strncmp(a, b, c) == 0)
#define	NUM_OPTS	(sizeof optlist / sizeof (OPTION))
#define	MAXINP		50	/* max string to read from terminal or file */

/*
 * Option settings.  These live between version and sbrk(0), so they are
 * part of the saved game (see save.c and vers.c).  The initializers are
 * spelled out a character at a time because xstr would turn a quoted
 * string here into a pointer; s_save is filled from SAVEFILE in main().
 */
char	whoami[MAXSTR] =		/* Name of player */
	{ 'R', 'o', 'd', 'n', 'e', 'y', '\0' };
char	fruit[MAXSTR] =			/* Favorite fruit */
	{ 'S', 'l', 'i', 'm', 'e', ' ', 'M', 'o', 'l', 'd', '\0' };
char	s_save[MAXSTR];			/* Default save file */
char	s_menu[MAXSTR] =		/* Inventory menu: on / sel / off */
	{ 'o', 'n', '\0' };
char	macro[MAXSTR] = { 'v', '\0' };	/* The ^F macro */
char	home[MAXSTR] = { '\0' };	/* User's home directory (for ~) */

/*
 * description of an option and what to do with it
 */
struct optstruct {
    char	*o_name;	/* option name in file and environment */
    char	*o_prompt;	/* prompt for interactive entry */
    int		*o_opt;		/* pointer to thing to set */
    int		(*o_putfunc)();	/* function to print value */
    int		(*o_getfunc)();	/* function to get value interactively */
};

typedef struct optstruct	OPTION;

int	put_bool(), get_bool(), put_str(), get_str();

OPTION	optlist[] = {
    {"terse",	"Terse output: ",
		(int *) &terse,		put_bool,	get_bool	},
    {"flush",	"Flush typeahead during battle: ",
		(int *) &fight_flush,	put_bool,	get_bool	},
    {"step",	"Do inventories one line at a time: ",
		(int *) &slow_invent,	put_bool,	get_bool	},
    {"askme",	"Ask me about unidentified things: ",
		(int *) &askme,		put_bool,	get_bool	},
    {"passgo",	"Follow turnings in passageways: ",
		(int *) &passgo,	put_bool,	get_bool	},
    {"name",	"Name: ",
		(int *) whoami,		put_str,	get_str		},
    {"fruit",	"Fruit: ",
		(int *) fruit,		put_str,	get_str		},
    {"file",	"Save file: ",
		(int *) s_save,		put_str,	get_str		},
    {"menu",	"Inventory menu (on/sel/off): ",
		(int *) s_menu,		put_str,	get_str		},
    {"macro",	"Macro: ",
		(int *) macro,		put_str,	get_str		},
};

/*
 * option:
 *	Print and then set options from the terminal.  On exit the new
 *	settings are written back to rogue.opt.
 */
option()
{
    register OPTION	*op;
    register int	retval;
    char		*opt_file();

    wclear(hw);
    /*
     * Display current values of options
     */
    for (op = optlist; op < &optlist[NUM_OPTS]; op++)
    {
	waddstr(hw, op->o_prompt);
	(*op->o_putfunc)(op->o_opt);
	waddch(hw, '\n');
    }
    /*
     * Set values
     */
    wmove(hw, 0, 0);
    for (op = optlist; op < &optlist[NUM_OPTS]; op++)
    {
	waddstr(hw, op->o_prompt);
	if ((retval = (*op->o_getfunc)(op->o_opt, hw)))
	    if (retval == QUIT)
		break;
	    else if (op > optlist) {	/* MINUS */
		wmove(hw, (op - optlist) - 1, 0);
		op -= 2;
	    }
	    else	/* trying to back up beyond the top */
	    {
		putchar('\007');
		wmove(hw, 0, 0);
		op--;
	    }
    }
    /*
     * Switch back to original screen
     */
    mvwaddstr(hw, LINES - 1, 0, "--Press space to continue--");
    wrefresh(hw);
    wait_for(' ');
    clearok(curscr, TRUE);
    touchwin(stdscr);
    if (!rg_playing())			/* a saved game writes no file */
	write_opts(opt_file());		/* remember these settings */
    after = FALSE;
}

/*
 * put_bool
 *	Put out a boolean
 */
put_bool(b)
bool	*b;
{
    waddstr(hw, *b ? "True" : "False");
}

/*
 * put_str:
 *	Put out a string
 */
put_str(str)
char *str;
{
    waddstr(hw, str);
}

/*
 * get_bool:
 *	Allow changing a boolean option and print it out
 */
get_bool(bp, win)
bool *bp;
WINDOW *win;
{
    register int oy, ox;
    register bool op_bad;

    op_bad = TRUE;
    getyx(win, oy, ox);
    waddstr(win, *bp ? "True" : "False");
    while (op_bad)
    {
	wmove(win, oy, ox);
	wrefresh(win);
	switch (readchar())
	{
	    case 't':
	    case 'T':
		*bp = TRUE;
		op_bad = FALSE;
		break;
	    case 'f':
	    case 'F':
		*bp = FALSE;
		op_bad = FALSE;
		break;
	    case '\n':
	    case '\r':
		op_bad = FALSE;
		break;
	    case '\033':
	    case '\007':
		return QUIT;
	    case '-':
		return MINUS;
	    default:
		mvwaddstr(win, oy, ox + 10, "(T or F)");
	}
    }
    wmove(win, oy, ox);
    waddstr(win, *bp ? "True" : "False");
    waddch(win, '\n');
    return NORM;
}

/*
 * get_str:
 *	Set a string option
 */
get_str(opt, win)
register char *opt;
WINDOW *win;
{
    register char *sp;
    register int c, oy, ox;
    char buf[MAXSTR];

    getyx(win, oy, ox);
    wrefresh(win);
    /*
     * loop reading in the string, and put it in a temporary buffer
     */
    for (sp = buf; (c = readchar()) != '\n' && c != '\r' && c != '\033';
	wclrtoeol(win), wrefresh(win))
    {
	if (c == -1)
	    continue;
	else if (c == erasechar() || c == '\b' || c == 0177)	/* erase */
	{
	    if (sp > buf)
	    {
		register int i;

		sp--;
		for (i = strlen(unctrl(*sp)); i; i--)
		    waddch(win, '\b');
	    }
	    continue;
	}
	else if (c == killchar() || c == CTRL('U'))	/* kill the line */
	{
	    sp = buf;
	    wmove(win, oy, ox);
	    continue;
	}
	else if (sp == buf && c == '-' && win != stdscr)
	    break;
	if (sp >= &buf[MAXINP] || !(isprint((unsigned char) c) || c == ' '))
	    putchar(CTRL('G'));
	else
	{
	    *sp++ = c;
	    waddstr(win, unctrl(c));
	}
    }
    *sp = '\0';
    if (sp > buf)	/* only change option if something has been typed */
	if (opt == s_save && buf[0] == '~'	/* in the home directory */
	    && strlen(home) + strlen(buf) < MAXSTR)
	{
	    strcpy(prbuf, buf[1] == '/' ? buf + 2 : buf + 1);
	    strcpy(opt, home);
	    strcat(opt, prbuf);
	}
	else
	    strucpy(opt, buf, strlen(buf));
    wmove(win, oy, ox);
    waddstr(win, opt);
    waddch(win, '\n');
    wrefresh(win);
    if (win == stdscr)
	mpos += sp - buf;
    if (c == '-')
	return MINUS;
    else if (c == '\033' || c == '\007')
	return QUIT;
    else
	return NORM;
}

/*
 * parse_opts:
 *	Parse options from a string, usually taken from the environment.
 *	The string is a series of comma separated values, with booleans
 *	being stated as "name" (true) or "noname" (false), and strings
 *	being "name=....", with the string being defined up to a comma
 *	or the end of the entire option string.
 */
parse_opts(str)
register char *str;
{
    register char *sp;
    register OPTION *op;
    register int len;

    while (*str)
    {
	/*
	 * Get option name
	 */
	for (sp = str; isalpha((unsigned char) *sp); sp++)
	    continue;
	len = sp - str;
	/*
	 * Look it up and deal with it
	 */
	for (op = optlist; op < &optlist[NUM_OPTS]; op++)
	    if (EQSTR(str, op->o_name, len))
	    {
		if (op->o_putfunc == put_bool)	/* if option is a boolean */
		    *(bool *)op->o_opt = TRUE;
		else				/* string option */
		{
		    register char *start;
		    char rest[MAXSTR];
		    /*
		     * Skip to start of string value
		     */
		    for (str = *sp ? sp + 1 : sp; *str == '='; str++)
			continue;
		    start = str;
		    if (*str == '~')
			while (*++str == '/')
			    continue;
		    /*
		     * Skip to end of string value
		     */
		    for (sp = *str ? str + 1 : str; *sp && *sp != ','; sp++)
			continue;
		    /*
		     * A ~ at the start is the home directory, if the two fit
		     */
		    strucpy((char *) op->o_opt, start, sp - start);
		    if (*start == '~')
		    {
			strucpy(rest, str, sp - str);
			if (strlen(home) + strlen(rest) < MAXSTR)
			{
			    strcpy((char *) op->o_opt, home);
			    strcat((char *) op->o_opt, rest);
			}
		    }
		}
		break;
	    }
	    /*
	     * check for "noname" for booleans
	     */
	    else if (op->o_putfunc == put_bool
	      && EQSTR(str, "no", 2) && EQSTR(str + 2, op->o_name, len - 2))
	    {
		*(bool *)op->o_opt = FALSE;
		break;
	    }

	/*
	 * skip to start of next option name
	 */
	while (*sp && !isalpha((unsigned char) *sp))
	    sp++;
	str = sp;
    }
}

/*
 * opt_file:
 *	The options file: ENVFILE in the player's home directory.
 */
char *
opt_file()
{
    static char buf[MAXSTR * 2];

    strcpy(buf, home);
    strcat(buf, ENVFILE);
    return (buf);
}

/*
 * read_opts:
 *	Read option settings from a config file, one "label = value" per
 *	line ('#' begins a comment).  A missing file is not an error.
 */
read_opts(fname)
char *fname;
{
    char *index();
    FILE *f;
    char line[MAXSTR * 2];
    register char *lp, *val, *end;
    register OPTION *op;

    if ((f = fopen(fname, "r")) == NULL)
	return;
    while (fgets(line, sizeof line, f) != NULL)
    {
	if ((lp = index(line, '#')) != NULL)	/* strip comment */
	    *lp = '\0';
	if ((val = index(line, '=')) == NULL)	/* need label = value */
	    continue;
	*val++ = '\0';
	/*
	 * trim whitespace off the label
	 */
	for (lp = line; isspace((unsigned char) *lp); lp++)
	    continue;
	for (end = lp + strlen(lp) - 1;
	    end >= lp && isspace((unsigned char) *end); end--)
	    *end = '\0';
	/*
	 * trim whitespace off the value
	 */
	for (; isspace((unsigned char) *val); val++)
	    continue;
	for (end = val + strlen(val) - 1;
	    end >= val && isspace((unsigned char) *end); end--)
	    *end = '\0';
	/*
	 * look it up and set it
	 */
	for (op = optlist; op < &optlist[NUM_OPTS]; op++)
	    if (strcmp(lp, op->o_name) == 0)
	    {
		if (op->o_putfunc == put_bool)
		    *(bool *)op->o_opt = istrue(val);
		else
		    strucpy((char *) op->o_opt, val, strlen(val));
		break;
	    }
    }
    fclose(f);
}

/*
 * write_opts:
 *	Save the current option settings back to the config file, in the
 *	same "label = value" form that read_opts understands.
 */
write_opts(fname)
char *fname;
{
    FILE *f;
    register OPTION *op;

    if ((f = fopen(fname, "w")) == NULL)
	return;
    fprintf(f, "# rogue options\n");
    for (op = optlist; op < &optlist[NUM_OPTS]; op++)
	if (op->o_putfunc == put_bool)
	    fprintf(f, "%s = %s\n", op->o_name,
		*(bool *)op->o_opt ? "true" : "false");
	else
	    fprintf(f, "%s = %s\n", op->o_name, (char *) op->o_opt);
    fclose(f);
}

/*
 * istrue:
 *	Interpret a config-file boolean value.
 */
istrue(s)
register char *s;
{
    return (*s == 't' || *s == 'T' || *s == 'y' || *s == 'Y' || *s == '1'
	|| ((*s == 'o' || *s == 'O') && (s[1] == 'n' || s[1] == 'N')));
}

/*
 * strucpy:
 *	Copy string using unctrl for things
 */
strucpy(s1, s2, len)
register char *s1, *s2;
register int len;
{
    if (len > MAXINP)
	len = MAXINP;
    while (len--)
    {
	if (isprint((unsigned char) *s2) || *s2 == ' ')
	    *s1++ = *s2;
	s2++;
    }
    *s1 = '\0';
}

/*
 * stccpy:
 *	Copy at most count characters, returning the end of the copy.
 *	(Kept here for io.c; the PC env.c parser is gone.)
 */
char *
stccpy(s1, s2, count)
char *s1, *s2;
int count;
{
    while (count-- > 0 && *s2)
	*s1++ = *s2++;
    *s1 = 0;
    return (s1);
}

/*
 * lcase:
 *	Convert a string to lower case (used to normalize the menu value).
 *	4.3 BSD's tolower() is an unchecked macro, ((c)-'A'+'a'), so only
 *	apply it to upper-case letters.  (The PC's MANX tolower() checked
 *	for itself; trusting the macro turned the terminating NUL into a
 *	space and ran lcase() on through the data segment.)
 */
lcase(str)
register char *str;
{
    for (; *str; str++)
	if (isupper((unsigned char) *str))
	    *str = tolower(*str);
}
