/*
 * File for the fun ends
 * Death or a total win
 *
 * @(#)rip.c	1.4 (A.I. Design) 12/14/84
 */

#include <curses.h>
#include <time.h>
#include <signal.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/time.h>
#include <sys/resource.h>
#include "rogue.h"

/*
 * score:
 *	Figure score and post it.  The score file was opened at startup
 *	(open_score), while the game still had its setuid privilege;
 *	if it couldn't be opened, there is nothing to post.
 */
/* VARARGS2 */
score(amount, flags, monst)
int amount, flags;
char monst;
{
    bool norec;
#ifndef WIZARD
    struct sc_ent his_score, top_ten[TOPSCORES];
    register int rank = 0;
    char *why = NULL;
    struct rlimit lim;
    sigset_t set, oset, hset, ohset;
    void (*oint)(), (*oquit)();
#endif

    norec = !rg_result(amount, flags, monst);
#ifndef WIZARD
    s_save[0] = '\0';			/* the game is over: nothing to save */
    is_saved = TRUE;

    if (sc_fd >= 0)
    {
	oint = signal(SIGINT, SIG_IGN);
	oquit = signal(SIGQUIT, SIG_IGN);
	if (noscore != TRUE)
	{
	    sigemptyset(&hset);
	    sigaddset(&hset, SIGHUP);
	    sigaddset(&hset, SIGTERM);
	    sigprocmask(SIG_BLOCK, &hset, &ohset);
	}
	if (noscore != TRUE && !lock_score())
	    why = "was kept locked";
	lseek(sc_fd, 0L, 0);
	if (get_scores(top_ten) < 0)
	{
	    if (noscore != TRUE)
		why = "could not be read";
	}
	else if (noscore != TRUE && why == NULL)
	{
	    strncpy(his_score.sc_name, whoami, sizeof his_score.sc_name - 1);
	    his_score.sc_name[sizeof his_score.sc_name - 1] = '\0';
	    his_score.sc_gold = amount;
	    his_score.sc_fate = flags ? flags : monst;
	    his_score.sc_level = max_level;
	    his_score.sc_rank = pstats.s_lvl;
	    rank = add_scores(&his_score, top_ten);
	}
	if (rank > 0 && (getrlimit(RLIMIT_FSIZE, &lim) != 0
	    || lim.rlim_cur >= sizeof top_ten))
	{
	    sigfillset(&set);
	    sigprocmask(SIG_BLOCK, &set, &oset);
	    lseek(sc_fd, 0L, 0);
	    put_scores(top_ten);
	    ftruncate(sc_fd, lseek(sc_fd, 0L, 1));
	    sigprocmask(SIG_SETMASK, &oset, (sigset_t *) NULL);
	}
	unlock_score();
	signal(SIGINT, oint);
	signal(SIGQUIT, oquit);
	if (noscore != TRUE)
	    sigprocmask(SIG_SETMASK, &ohset, (sigset_t *) NULL);
    }
    if (amount || flags || monst)
    {
	if (norec)
	    mvaddstr(LINES - 2, 0,
		"Sorry, no record of this game could be written.");
	move(LINES - 1, 0);
	cursor(TRUE);

	printw("[Press Enter to see rankings]");
	flush_type();
	wait_for('\n');

	move(LINES - 1, 0);
    }
    if (sc_fd < 0)
	return;
    printw("\n");
    pr_scores(rank, top_ten);
    if (why != NULL)
    {
	printw("The score file %s, and this score is not in it.\n", why);
	refresh();
    }
#endif WIZARD
}

#ifndef WIZARD
/*
 * lock_score:
 *	Lock the score file, waiting up to LOCKWAIT seconds for a game
 *	that has it locked, and return TRUE if it is locked now.  A game
 *	that is stopped keeps its lock for as long as it is stopped, and
 *	a lock cannot be taken from it.  The table is not written without
 *	the lock: score() leaves the score out, and says so.
 *
 *	lockf() gives the lock to the games that wait for it one at a
 *	time, in turn, and an alarm ends the wait.  Games that looked for
 *	the lock now and again would give up together and leave their
 *	scores out.  The alarm goes off again every second after the
 *	first, in case that came before the wait had begun.
 */
#define LOCKWAIT	10

static void
lock_late(sig)
int sig;
{
}

lock_score()
{
    struct sigaction sa, osa;
    struct itimerval it;
    sigset_t set;
    bool locked;

    sa.sa_handler = lock_late;		/* which does not start lockf() again */
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGALRM, &sa, &osa);
    sigemptyset(&set);			/* the game may have been started */
    sigaddset(&set, SIGALRM);		/* with the alarm held back */
    sigprocmask(SIG_UNBLOCK, &set, (sigset_t *) NULL);
    it.it_value.tv_sec = LOCKWAIT;
    it.it_interval.tv_sec = 1;
    it.it_value.tv_usec = it.it_interval.tv_usec = 0;
    setitimer(ITIMER_REAL, &it, (struct itimerval *) NULL);
    lseek(sc_fd, 0L, 0);		/* the lock is on the whole file */
    locked = lockf(sc_fd, F_LOCK, 0L) == 0;
    it.it_value.tv_sec = it.it_interval.tv_sec = 0;
    setitimer(ITIMER_REAL, &it, (struct itimerval *) NULL);
    sigaction(SIGALRM, &osa, (struct sigaction *) NULL);
    return locked;
}

/*
 * unlock_score:
 *	Let go of the lock on the score file.
 */
unlock_score()
{
    lseek(sc_fd, 0L, 0);
    lockf(sc_fd, F_ULOCK, 0L);
}

/*
 * get_scores:
 *	Read the top ten from the score file.  Return -1 if the file
 *	could not be read.
 */
get_scores(top10)
struct sc_ent *top10;
{
    register int i, n, retcode = 1;

    for (i = n = 0; i < TOPSCORES; i++)
    {
	if (retcode > 0)
	    retcode = read(sc_fd, &top10[n], sizeof(struct sc_ent));
	if (retcode < 0)
	{
	    for (n = 0; n < TOPSCORES; n++)
		top10[n].sc_gold = 0;
	    return (-1);
	}
	if (retcode != sizeof(struct sc_ent))
	    retcode = 0;
	else if (top10[n].sc_gold > 0
	    && top10[n].sc_rank >= 1 && top10[n].sc_rank <= 21
	    && top10[n].sc_fate >= 0 && top10[n].sc_fate <= 0377)
		n++;
    }
    while (n < TOPSCORES)
	top10[n++].sc_gold = 0;
    return (0);
}

/*
 * put_scores:
 *	Write the top ten back to the score file.
 */
put_scores(top10)
struct sc_ent *top10;
{
    register int i;

    for (i = 0; (i < TOPSCORES) && top10->sc_gold; i++, top10++)
    {
	if (write(sc_fd, top10, sizeof(struct sc_ent)) <= 0)
	    return;
    }
}

/*
 * pr_scores:
 *	Print the Hall of Fame, highlighting the new entry.
 */
pr_scores(newrank, top10)
int newrank;
struct sc_ent *top10;
{
    register int i;
    register char *ki;
    int curl;
    char dthstr[30];
    char *altmsg;

    clear();
    high();
    if (is_bw)
	standout();
    mvaddstr(0, 0, "Guildmaster's Hall Of Fame:");
    standend();
    yellow();
    mvaddstr(2, 0, "Gold");

    for (i = 0; i < TOPSCORES; i++, top10++)
    {
	altmsg = NULL;
	standend();
	brown();
	if (newrank - 1 == i)
	{
	    if (is_bw)
		standout();
	    else
		yellow();
	}
	if (top10->sc_gold <= 0 || top10->sc_rank < 1 || top10->sc_rank > 21
	    || top10->sc_fate < 0 || top10->sc_fate > 0377)
	    break;
	top10->sc_name[sizeof top10->sc_name - 1] = '\0';
	for (ki = top10->sc_name; *ki != '\0'; ki++)
	    if (*ki < ' ' || *ki > '~')
		*ki = '?';
	curl = 4 + ((COLS == 40) ? (i * 2) : i);
	move(curl, 0);
	printw("%d ", top10->sc_gold);
	move(curl, 6);
	if (newrank - 1 != i)
	    red();
	printw("%s", top10->sc_name);
	if ((newrank) - 1 != i)
	    brown();
	if (top10->sc_level >= 26)
	    altmsg = " Honored by the Guild";
	if (isalpha(top10->sc_fate))
	{
	    sprintf(dthstr, " killed by %s",
		killname((0xff & top10->sc_fate), TRUE));
	    if (COLS == 40 && strlen(dthstr) > 23)
		strcpy(dthstr, " killed");
	}
	else
	    switch (top10->sc_fate)
	    {
		case 2:
		    altmsg = " A total winner!";
		    break;
		case 1:
		    strcpy(dthstr, " quit");
		    break;
		default:
		    strcpy(dthstr, " wierded out");
	    }
	if ((strlen(top10->sc_name) + 10 +
	    strlen(he_man[top10->sc_rank - 1])) < COLS)
	{
	    if (top10->sc_rank > 1 && (strlen(top10->sc_name)))
		printw(" \"%s\"", he_man[top10->sc_rank - 1]);
	}
	if (COLS == 40)
	    move(curl + 1, 6);
	if (altmsg == NULL)
	    printw("%s on level %d", dthstr, top10->sc_level);
	else
	    addstr(altmsg);
    }
    standend();
    if (COLS == 80)
	addstr("\n\n\n\n");
    refresh();			/* the PC drew to the screen directly */
}

/*
 * add_scores:
 *	Insert a score in the top ten; return its rank, or 0 if it
 *	didn't make the list.
 */
add_scores(newscore, oldlist)
struct sc_ent *newscore, *oldlist;
{
    register struct sc_ent *sentry, *insert;
    int retcode = TOPSCORES + 1;

    for (sentry = &oldlist[TOPSCORES - 1]; sentry >= oldlist; sentry--)
    {
	if ((unsigned) newscore->sc_gold > (unsigned) sentry->sc_gold)
	{
	    insert = sentry;
	    retcode--;
	    if ((insert < &oldlist[TOPSCORES - 1]) && sentry->sc_gold)
		sentry[1] = *sentry;
	}
	else
	    break;
    }
    if (retcode == 11)
	return 0;
    *insert = *newscore;
    return retcode;
}
#endif WIZARD

/*
 * death:
 *	Do something really fun when he dies
 */
death(monst)
register char monst;
{
    register char *killer;
    char buf[MAXSTR];
    register int year;

    purse -= purse / 10;

    clear();
    if (is_color)
	brown();
    drawbox((COLS == 40) ? 1 : 7, (COLS - 28) / 2, 22, (COLS + 28) / 2);
    standend();

    center(10, "REST");
    center(11, "IN");
    center(12, "PEACE");
    red();
    center(21, "  *    *      * ");
    green();
    center(22, "___\\/(\\/)/(\\/ \\\\(//)\\)\\/(//)\\\\)//(\\__");
    standend();

    if (is_bw)
	uline();
    center(14, whoami);
    standend();

    killer = killname(monst, TRUE);

    strcpy(buf, "killed by");

    center(15, buf);
    center(16, killer);

    sprintf(buf, "%u Au", purse);
    center(18, buf);

    {
	struct tm *lt, *localtime();
	time_t now;

	time(&now);
	lt = localtime(&now);
	year = lt->tm_year + 1900;
    }
    sprintf(buf, "%u", year);
    center(19, buf);
    move(LINES - 1, 0);
    score(purse, 0, monst);
    endwin();		/* restore the terminal (cooked/echo) before leaving */
    exit(0);
}

/*
 * total_winner:
 *	Code for a winner
 */
int endsig;

static void
endwait(sig)
int sig;
{
    endsig = sig;
}

total_winner()
{
    register THING *obj;
    register int worth;
    register byte c;
    register int oldpurse;
    struct sigaction sa, ohup, oterm;

    s_save[0] = '\0';			/* the game is over: nothing to save */
    signal(SIGQUIT, SIG_IGN);		/* ^\ no longer ends it unscored */
    clear();
#ifdef MINROG
    if (!terse)
    {
	standout();
	printw("                                                               \n");
	printw("  @   @               @   @           @          @@@  @     @  \n");
	printw("  @   @               @@ @@           @           @   @     @  \n");
	printw("  @   @  @@@  @   @   @ @ @  @@@   @@@@  @@@      @  @@@    @  \n");
	printw("   @@@@ @   @ @   @   @   @     @ @   @ @   @     @   @     @  \n");
	printw("      @ @   @ @   @   @   @  @@@@ @   @ @@@@@     @   @     @  \n");
	printw("  @   @ @   @ @  @@   @   @ @   @ @   @ @         @   @  @     \n");
	printw("   @@@   @@@   @@ @   @   @  @@@@  @@@@  @@@     @@@   @@   @  \n");
    }
    printw("                                                               \n");
    printw("     Congratulations, you have made it to the light of day!    \n");
    standend();
    printw("\nYou have joined the elite ranks of those who have escaped the\n");
    printw("Dungeons of Doom alive.  You journey home and sell all your loot at\n");
    printw("a great profit and are admitted to the fighters guild.\n");
#else
    printw("Congratulations!\n\nYou have made it to the light of day!\n\n\n\n");
    printw("You journey home and sell all your\n");
    printw("loot at a great profit and are\n");
    printw("admitted to the fighters guild.\n\n\n");
#endif MINROG
    mvaddstr(LINES - 1, 0, "--Press space to continue--");
    refresh();
    sa.sa_handler = endwait;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGHUP, &sa, &ohup);
    sigaction(SIGTERM, &sa, &oterm);
    rg_space();
    sigaction(SIGHUP, &ohup, NULL);
    sigaction(SIGTERM, &oterm, NULL);
    if (endsig != 0)
    {
	close(0);
	open("/dev/null", O_RDONLY);
    }
    clear();
    mvaddstr(0, 0, "   Worth  Item");
    oldpurse = purse;
    for (c = 'a', obj = pack; obj != NULL; c++, obj = next(obj))
    {
	worth = 0;
	switch (obj->o_type)
	{
	    when FOOD:
		worth = 2 * obj->o_count;
	    when WEAPON:
		switch (obj->o_which)
		{
		    when MACE: worth = 8;
		    when SWORD: worth = 15;
		    when CROSSBOW: worth = 30;
		    when ARROW: worth = 1;
		    when DAGGER: worth = 2;
		    when TWOSWORD: worth = 75;
		    when DART: worth = 1;
		    when BOW: worth = 15;
		    when BOLT: worth = 1;
		    when SPEAR: worth = 5;
		}
		worth *= 3 * (obj->o_hplus + obj->o_dplus) + obj->o_count;
		obj->o_flags |= ISKNOW;
	    when ARMOR:
		switch (obj->o_which)
		{
		    when LEATHER: worth = 20;
		    when RING_MAIL: worth = 25;
		    when STUDDED_LEATHER: worth = 20;
		    when SCALE_MAIL: worth = 30;
		    when CHAIN_MAIL: worth = 75;
		    when SPLINT_MAIL: worth = 80;
		    when BANDED_MAIL: worth = 90;
		    when PLATE_MAIL: worth = 150;
		}
		worth += (9 - obj->o_ac) * 100;
		worth += (10 * (a_class[obj->o_which] - obj->o_ac));
		obj->o_flags |= ISKNOW;
	    when SCROLL:
		worth = s_magic[obj->o_which].mi_worth;
		worth *= obj->o_count;
		if (!s_know[obj->o_which])
		    worth /= 2;
		s_know[obj->o_which] = TRUE;
	    when POTION:
		worth = p_magic[obj->o_which].mi_worth;
		worth *= obj->o_count;
		if (!p_know[obj->o_which])
		    worth /= 2;
		p_know[obj->o_which] = TRUE;
	    when RING:
		worth = r_magic[obj->o_which].mi_worth;
		if (obj->o_which == R_ADDSTR || obj->o_which == R_ADDDAM ||
		    obj->o_which == R_PROTECT || obj->o_which == R_ADDHIT)
		    if (obj->o_ac > 0)
			worth += obj->o_ac * 100;
		    else
			worth = 10;
		if (!(obj->o_flags & ISKNOW))
		    worth /= 2;
		obj->o_flags |= ISKNOW;
		r_know[obj->o_which] = TRUE;
	    when STICK:
		worth = ws_magic[obj->o_which].mi_worth;
		worth += 20 * obj->o_charges;
		if (!(obj->o_flags & ISKNOW))
		    worth /= 2;
		obj->o_flags |= ISKNOW;
		ws_know[obj->o_which] = TRUE;
	    when AMULET:
		worth = 1000;
	}
	if (worth < 0)
	    worth = 0;
	move(c - 'a' + 1, 0);
	printw("%c) %5d  %s", c, worth, inv_name(obj, FALSE));
	purse += worth;
    }
    move(c - 'a' + 1, 0);
    printw("   %5u  Gold Pieces          ", oldpurse);
    score(purse, 2, 0);
    endwin();		/* restore the terminal (cooked/echo) before leaving */
    exit(0);
}

/*
 * killname:
 *	Convert a code to a monster name
 */
char *
killname(monst, doart)
register char monst;
bool doart;
{
    register char *sp;
    register bool article;

    sp = prbuf;
    article = TRUE;
    switch (monst)
    {
	when 'a':
	    sp = "arrow";
	when 'b':
	    sp = "bolt";
	when 'd':
	    sp = "dart";
	when 's':
	    sp = "starvation";
	    article = FALSE;
	when 'f':
	    sp = "fall";
	otherwise:
	    if (monst >= 'A' && monst <= 'Z')
		sp = monsters[monst - 'A'].m_name;
	    else
	    {
		sp = "God";
		article = FALSE;
	    }
    }
    if (doart && article)
	sprintf(prbuf, "a%s ", vowelstr(sp));
    else
	prbuf[0] = '\0';
    strcat(prbuf, sp);
    return prbuf;
}

