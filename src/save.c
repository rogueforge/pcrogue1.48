/*
 * save and restore routines
 *
 * A saved game is how the game started and the keys it was played
 * with: rg.c writes and reads it, and plays it back.  The questions
 * of a save are the A.I. Design ones (see vers.c for version[] and
 * encstr[]).
 *
 * @(#)save.c	1.32 (A.I. Design) 12/13/84
 */

#include <curses.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include "rogue.h"

typedef struct stat STAT;

extern char version[], encstr[];

/*
 * save_it:
 *	Ask where to save the game, and save it.  save_game() in rg.c,
 *	the "save game" command, calls this.  A game that is saved ends
 *	here; return FALSE if it was not.
 */
save_it()
{
    register int retcode;
    char savename[MAXSTR];

    msg("");
    mpos = 0;
    if (terse)
	addstr("Save file ? ");
    else
	printw("Save file (press return to default to \"%s\") ? ",
	    s_save);
    retcode = getinfo(savename, MAXSTR - 1);
    if (*savename == 0)
	strcpy(savename, s_save);
    else if (savename[0] == '~' && strlen(home) + strlen(savename) < MAXSTR)
    {
	strcpy(prbuf, savename[1] == '/' ? savename + 2 : savename + 1);
	strcpy(savename, home);		/* a file in the home directory */
	strcat(savename, prbuf);
    }
    msg("");
    mpos = 0;
    if (retcode != ESCAPE)
    {
	if ((retcode = save_ds(savename)) == -1)
	{
	    if (unlink(savename) == 0)
		ifterse1("out of space?", "out of space, can not write %s",
		    savename);
	    msg("Sorry, you can't save the game just now");
	    is_saved = FALSE;
	}
	else if (retcode > 0)
	    fatal("\nGame saved as %s.", savename);
    }
    return FALSE;
}

/*
 * save_ds:
 *	Write the game out to the named file
 */
save_ds(savename)
char *savename;
{
    register FILE *savef;
    register char answer;
    register int fd;
    STAT sbuf2;

    if ((savef = fopen(savename, "r")) != NULL)
    {
	fclose(savef);
	msg("%s %sexists, overwrite (y/n) ?", savename, noterse("already "));
	answer = readchar();
	msg("");
	if (answer != 'y' && answer != 'Y')
	    return (-2);
	if (stat(savename, &sbuf2) >= 0 && (sbuf2.st_mode & S_IFMT) == S_IFREG)
	    unlink(savename);
    }
    fd = open(savename, O_WRONLY|O_CREAT|O_EXCL, 0400);
    if ((savef = fd < 0 ? NULL : fdopen(fd, "w")) == NULL)
    {
	msg("Could not create %s", savename);
	return (-2);
    }
    if (save_file(savef) < 0)
	return (-1);
    move(LINES - 1, 0);
    clrtoeol();
    move(LINES - 2, 0);
    return (1);
}

/*
 * save_file:
 *	Write the game out to an open file, and close it
 */
save_file(savef)
register FILE *savef;
{
    is_saved = TRUE;
    mpos = 0;
    putc(0, savef);			/* the byte a saved game starts with */
    if (!rg_save(savef))
    {
	fclose(savef);
	return (-1);
    }
    if (ferror(savef))
    {
	fclose(savef);
	return (-1);
    }
    if (fclose(savef) == EOF)
	return (-1);
    return (1);
}

/*
 * auto_save:
 *	The terminal has gone away: save the game in the default save
 *	file, without asking, and leave.  A game that is over, or a
 *	hero with no hit points left, is not saved.
 */
auto_save()
{
    register FILE *savef;
    register int i;

    for (i = 1; i < NSIG; i++)
	signal(i, SIG_IGN);
    if (rg_playing())		/* a file being played back is cut short */
	rg_refuse("Sorry, saved game was not played back.");
    if (pstats.s_hpt <= 0)
	s_save[0] = '\0';
    if (s_save[0] != '\0' && (savef = fopen(s_save, "w")) != NULL)
	save_file(savef);
    endwin();
    exit(1);
}

/*
 * restore:
 *	Read a saved game from a file, with checks against tampering, and
 *	set it going: return for main() to start the game, which plays
 *	the saved keys back to it.
 */
restore(savefile)
char *savefile;
{
    register int inf;
    int syml;
    STAT sbuf2;
    char vbuf[MAXSTR], name[MAXSTR];

    if (strlen(savefile) >= sizeof name)
	rg_refuse("Sorry, the name of the saved game is too long.");
    strcpy(name, savefile);		/* -r gives s_save, which is read */
    if ((inf = open(name, O_RDONLY|O_NONBLOCK)) < 0
	|| fstat(inf, &sbuf2) < 0)
    {
	sprintf(vbuf, "%.*s not found", MAXSTR - 11, name);
	rg_refuse(vbuf);
    }
    syml = islink(name);
    if (read(inf, vbuf, 1) != 1 || vbuf[0] != 0)	/* the byte it starts with */
	rg_refuse("Sorry, saved game is damaged.");
    if (encread(vbuf, strlen(version) + 1, inf) != strlen(version) + 1
	|| strcmp(vbuf, version) != 0)
	rg_refuse("Sorry, the saved game is out of date.");
    lseek(inf, 1L, 0);
    if (!rg_load(inf, (long) sbuf2.st_size - 1))
	exit(1);
    /*
     * The file is used up once it has been played back: keep it open
     * until then, and refuse a copy of it under another name.
     */
#ifdef WIZARD
    if (!wizard)
#endif
	if ((sbuf2.st_nlink != 1 || syml) && !rg_checking())
	    rg_refuse("Cannot restore from a linked file");
    if (!rg_play(name, inf, sbuf2.st_mtime))
	exit(1);
}

/*
 * islink:
 *	Is the named file a symbolic (or otherwise non-regular) link?
 *	Used to foil restore-from-a-copy cheats.
 */
islink(sp)
char *sp;
{
#ifdef S_IFLNK
    STAT sbuf2;

    if (lstat(sp, &sbuf2) < 0)
	return (FALSE);
    return ((sbuf2.st_mode & S_IFMT) != S_IFREG);
#else
    return (FALSE);
#endif
}

/*
 * encwrite:
 *	Perform an encrypted write
 */
encwrite(start, size, outf)
register char *start;
unsigned size;
register FILE *outf;
{
    register char *ep;

    ep = encstr;
    while (size--)
    {
	putc(*start++ ^ *ep++, outf);
	if (*ep == '\0')
	    ep = encstr;
    }
}

/*
 * encread:
 *	Perform an encrypted read
 */
encread(start, size, inf)
register char *start;
unsigned size;
int inf;
{
    register char *ep;
    register int rd, got = 0;

    for (rd = 0; rd < size; rd += got)
	if ((got = read(inf, start + rd, size - rd)) <= 0)
	    break;
    if (got < 0 || rd == 0)
	return (got);
    ep = encstr;
    for (size = rd; size > 0; size--)
    {
	*start++ ^= *ep++;
	if (*ep == '\0')
	    ep = encstr;
    }
    return (rd);
}
