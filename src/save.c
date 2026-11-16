/*
 * save and restore routines
 *
 * The save/restore guts -- a raw, XOR-encrypted memory image from
 * version to sbrk(0), plus the file-tampering checks -- follow BSD rogue
 * 5.2's save.c (see vers.c for version[]/encstr[]).  The save_game()
 * prompt is the A.I. Design one.
 *
 * @(#)save.c	1.32 (A.I. Design) 12/13/84
 */

#include <curses.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include "rogue.h"

typedef struct stat STAT;

extern char version[], encstr[];
char *sbrk();

STAT sbuf;			/* stat of the save file, taken when we save */

/*
 * save_game:
 *	Implement the "save game" command
 */
save_game()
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
}

/*
 * save_ds:
 *	Write the game out as a raw, encrypted memory image (version..sbrk(0)).
 */
save_ds(savename)
char *savename;
{
    register FILE *savef;
    register char answer;

    if ((savef = fopen(savename, "r")) != NULL)
    {
	fclose(savef);
	msg("%s %sexists, overwrite (y/n) ?", savename, noterse("already "));
	answer = readchar();
	msg("");
	if (answer != 'y' && answer != 'Y')
	    return (-2);
    }
    if ((savef = fopen(savename, "w")) == NULL)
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
 *	Write the game out to an open file as a raw, encrypted memory
 *	image (version..sbrk(0)), and close it.
 */
save_file(savef)
register FILE *savef;
{
    is_saved = TRUE;
    mpos = 0;
    /*
     * Record the file's identity for the restore-time tamper check, and
     * force stdio to allocate its buffer now (before we read sbrk(0)) so
     * the heap image is stable across the save.
     */
    fstat(fileno(savef), &sbuf);
    fwrite("junk", 1, 5, savef);
    fseek(savef, 0L, 0);
    encwrite(version, (unsigned) (sbrk(0) - version), savef);
    if (ferror(savef))
    {
	fclose(savef);
	return (-1);
    }
    fclose(savef);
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
    if (pstats.s_hpt <= 0)
	s_save[0] = '\0';
    if (s_save[0] != '\0' && (savef = fopen(s_save, "w")) != NULL)
	save_file(savef);
    endwin();
    exit(1);
}

/*
 * restore:
 *	Restore a saved game from a file, with checks against tampering.
 */
restore(savefile)
char *savefile;
{
    register int inf;
    int syml, scfd;
    STAT sbuf2;
    char vbuf[MAXSTR];

    if ((inf = open(savefile, 0)) < 0)
	fatal("%s not found\n", savefile);
    fstat(inf, &sbuf2);
    syml = islink(savefile);
    /*
     * unlink now so the game can't be restarted from the same file
     */
#ifdef WIZARD
    if (!wizard)
#endif
	if (unlink(savefile) < 0)
	    fatal("Cannot unlink %s\n", savefile);

    encread(vbuf, strlen(version) + 1, inf);
    if (strcmp(vbuf, version) != 0)
	fatal("Sorry, the saved game is out of date.\n");

    scfd = sc_fd;		/* the image holds the saving game's score fd */
    brk(version + sbuf2.st_size);
    lseek(inf, 0L, 0);
    encread(version, (unsigned) sbuf2.st_size, inf);
    sc_fd = scfd;
    /*
     * leave inf open so we keep a hold of the (unlinked) inode
     */

    /*
     * The image just read put back the save-time sbuf; make sure this is
     * still the same untouched, unlinked file.
     */
#ifdef WIZARD
    if (!wizard)
#endif
    {
	if (0 && (sbuf2.st_ino != sbuf.st_ino || sbuf2.st_dev != sbuf.st_dev))
	    fatal("Sorry, the saved game is not in the same file.\n");
	if (sbuf2.st_ctime - sbuf.st_ctime > 15)
	    noscore = TRUE;
	if (sbuf2.st_nlink != 1 || syml)
	    fatal("Cannot restore from a linked file\n");
    }
    mpos = 0;
    dnum = rand_seed();		/* a little tougher on cheaters */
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
    while (size--)
    {
	*start++ ^= *ep++;
	if (*ep == '\0')
	    ep = encstr;
    }
    return (rd);
}
