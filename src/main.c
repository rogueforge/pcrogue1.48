/*
 * ###   ###   ###  #   # #####
 * #  # #   # #   # #   # #
 * #  # #   # #   # #   # #
 * ###  #   # #     #   # ###
 * #  # #   # #  ## #   # #
 * #  # #   # #   # #   # #
 * #  #  ###   ###   ###  #####
 *
 * Exploring the Dungeons of Doom
 * Copyright (C) 1981 by Michael Toy, Ken Arnold, and Glenn Wichman
 * All rights reserved
 * Copyright (C) 1983 by Mel Sibony, Jon Lane (AI Design update for the IBMPC)
 *
 * @(#)main.c	1.4 (A.I. Design) 11/28/84
 */

#include <curses.h>
#include <signal.h>
#include <pwd.h>
#include <errno.h>
#include <sys/wait.h>
#include "rogue.h"

#define is_key(s) ((*s == '-') || (*s == '/'))
#define is_char(c1, c2) ((c1 == c2) || ((c1 + 'a' - 'A') == c2))

/*
 * main:
 *	The main program, of course
 */

main(argc, argv)
int argc;
char **argv;
{
    register char *curarg, *savfile = 0;
    char *env, *opt_file();
    struct passwd *pw, *getpwuid();

    init_ds();
    open_score();		/* while still setuid; then become the player */

    /*
     * The player is named after the login, as in BSD rogue; the name
     * option overrides it.
     * The save and options files live in the player's home directory.
     */
    pw = getpwuid(getuid());
    if (pw != NULL)
	strcpy(whoami, pw->pw_name);
    if ((env = getenv("HOME")) == NULL && pw != NULL)
	env = pw->pw_dir;
    if (env != NULL && strlen(env) < MAXSTR - sizeof SAVEFILE - 1)
	strcpy(home, env);
    if (*home && home[strlen(home) - 1] != '/')
	strcat(home, "/");
    strcpy(s_save, home);
    strcat(s_save, SAVEFILE);
    /*
     * Load options: built-in defaults, then the options file, then
     * ROGUEOPTS from the environment (which overrides the file).
     */
    read_opts(opt_file());
    if ((env = getenv("ROGUEOPTS")) != NULL)
	parse_opts(env);
    lcase(s_menu);
    dnum = 0;
    while (--argc)
    {
	curarg = *(++argv);
	if (*curarg == '-')
	{
	    switch (curarg[1])
	    {
		case 'R': case 'r':
		    savfile = s_save;
		    break;
		case 's': case 'S':
		    winit();
		    noscore = TRUE;
		    is_saved = TRUE;
		    score(0, 0, 0);
		    fatal("");
		    break;
	    }
	}
	else if (savfile == 0)
	    savfile = curarg;
    }
    if (savfile != 0)
	restore(savfile);		/* how the game started, and its keys */
    winit();
    hw = newwin(LINES, COLS, 0, 0);	/* overlay window (after initscr) */
    if ((env = getenv("SEED")) != NULL && atoi(env) > 0 && savfile == 0)
	dnum = atoi(env);
    if (dnum == 0)
	dnum = rand_seed();
    seed = dnum;

    init_player();			/* Set up initial player stats */
    init_things();			/* Set up probabilities of things */
    init_names();			/* Set up names of scrolls */
    init_colors();			/* Set up colors of potions */
    init_stones();			/* Set up stone settings of rings */
    init_materials();		/* Set up materials of wands */
    setup();
    new_level();			/* Draw current level */
    /*
     * Start up daemons and fuses
     */
    start_daemon(doctor, 0);
    fuse(swander, 0, WANDERTIME);
    start_daemon(stomach, 0);
    start_daemon(runners, 0);
    if (env != NULL)
	msg("Hello %s, welcome to dungeon #%d", whoami, dnum);
    else
	msg("Hello %s%s.", whoami,
	    noterse(".  Welcome to the Dungeons of Doom"));
    playit();
}

/*
 * endit:
 *	Exit the program abnormally.
 */
endit()
{
    fatal("Ok, if you want to exit that badly, I'll have to allow it\n");
}

#define RN		(((seed = seed * 11109L + 13849L) >> 16) & 0xffff)
/*
 * ran:
 *	Random number generator -
 *	adapted from the FORTRAN version
 *	in "Software Manual for the Elementary Functions"
 *	by W.J. Cody, Jr and William Waite.
 */
long
ran()
{
    seed *= 125;
    seed -= (seed / 2796203) * 2796203;
    return seed;
}

/*
 * rnd:
 *	Pick a very random number.
 */
rnd(range)
register int range;
{
    return range < 1 ? 0 : ((ran() + ran()) & 0x7fffffffl) % range;
}

/*
 * roll:
 *	Roll a number of dice
 */
roll(number, sides)
register int number, sides;
{
    register int dtotal = 0;

    while (number--)
	dtotal += rnd(sides) + 1;
    return dtotal;
}

/*
 * playit:
 *	The main loop of the program.  Loop until the game is over,
 *	refreshing things and looking at the proper times.
 */
playit()
{
    oldpos.x = hero.x;
    oldpos.y = hero.y;
    oldrp = roomin(&hero);
#ifdef ME
    is_me = (strcmp(ME, whoami) == 0 || strcmp("Mr. Mctesq", whoami) == 0);
#endif
    while (playing)
	command();			/* Command execution */
    endit();
}

/*
 * quit:
 *	Have player make certain, then exit.
 */
quit()
{
    int oy, ox;
    register byte answer;
    static qstate = FALSE;

    /*
     * if they try to interupt with a control C while in
     * this routine blow them away!
     */
    if (qstate == TRUE)
	leave();
    qstate = TRUE;
    mpos = 0;
    getyx(stdscr, oy, ox);
    move(0, 0);
    clrtoeol();
    move(0, 0);
    if (!terse)
	addstr("Do you wish to ");
    str_attr("end your quest now (%Yes/%No) ?");
    look(FALSE);
    answer = readchar();
    if (answer == 'y' || answer == 'Y')
    {
	clear();
	move(0, 0);
	printw("You quit with %u gold pieces\n", purse);
	score(purse, 1, 0);
	fatal("");
    }
    else
    {
	move(0, 0);
	clrtoeol();
	status();
	move(oy, ox);
	mpos = 0;
	count = 0;
    }
    qstate = FALSE;
}

/*
 * shell:
 *	Let the player escape for a while to a shell
 */
shell()
{
    register int pid;
    register char *sh;
    int ret_status;
#ifdef SIGTSTP
    int (*tstp)();
#endif

    /*
     * A saved game being played back runs no shell and leaves the
     * terminal alone: it only takes the keys that ended the one it ran
     */
    if (rg_playing())
    {
	after = FALSE;
	wait_for('\n');
	return;
    }
    /*
     * Set the terminal back to original mode
     */
    move(LINES - 1, 0);
    refresh();
    endwin();
    putchar('\n');
#ifdef SIGTSTP
    if ((tstp = signal(SIGTSTP, SIG_DFL)) == (int (*)()) SIG_IGN)
	signal(SIGTSTP, SIG_IGN);
#endif
    in_shell = TRUE;
    after = FALSE;
    sh = getenv("SHELL");
    fflush(stdout);
    /*
     * Fork and do a shell
     */
    if ((pid = fork()) < 0)
	perror("No shelly");
    if (pid == 0)
    {
	close(sc_fd);
	signal(SIGINT, SIG_DFL);
#ifdef SIGXFSZ
	signal(SIGXFSZ, SIG_DFL);
#endif
	execl(sh == NULL ? "/bin/sh" : sh, "shell", "-i", (char *) 0);
	perror("No shelly");
	exit(-1);
    }
    else
    {
	int endit();

	signal(SIGINT, SIG_IGN);
	signal(SIGQUIT, SIG_IGN);
	while (pid > 0 && waitpid(pid, &ret_status, 0) != pid
	    && errno != ECHILD)
	    continue;
	signal(SIGINT, SIG_IGN);
	signal(SIGQUIT, endit);
#ifdef SIGTSTP
	signal(SIGTSTP, tstp);
#endif
	printf("\n[Press return to continue]");
	noecho();
	crmode();
	in_shell = FALSE;
	wait_for('\n');
	clearok(stdscr, TRUE);
    }
}

/*
 * leave:
 *	Leave quickly, but courteously
 */
leave()
{
    look(FALSE);
    move(LINES - 1, 0);
    clrtoeol();
    move(LINES - 2, 0);
    clrtoeol();
    move(LINES - 2, 0);
    fatal("Ok, if you want to leave that badly\n");
}

/*
 * fatal:
 *	exit with a message
 */
fatal(char *msg, ...)
{
    va_list ap;

    if (rg_playing())		/* a file being played back is cut short */
	rg_refuse("Sorry, saved game was not played back.");
    endwin();
    va_start(ap, msg);
    vprintf(msg, ap);			/* curses is off now: plain stdio */
    va_end(ap);
    exit(0);
}
