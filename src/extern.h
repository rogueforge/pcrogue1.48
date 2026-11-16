/*
 * Defines for things used in mach_dep.c
 *
 * @(#)extern.h	5.1 (Berkeley) 5/11/82
 */

/*
 * Don't change the constants, since they are used for sizes in many
 * places in the program.
 */

#include <stdarg.h>
#include <unistd.h>

#define MAXSTR		80	/* maximum length of strings */
#define MAXLINES	25	/* maximum number of screen lines used */
#define MAXCOLS		80	/* maximum number of screen columns used */

#define LINES		rg_lines	/* the size of the screen, as */
#define COLS		rg_cols		/* the game was started with */

/*
 * The screen is not drawn while a saved game is played back, and the
 * keys typed at a prompt are taken as the terminal took them when the
 * game started (see rg.c)
 */
#undef refresh
#define refresh()	rg_wrefresh(stdscr)
#define wrefresh(win)	rg_wrefresh(win)
#undef erasechar
#define erasechar()	rg_erasechar()
#undef killchar
#define killchar()	rg_killchar()

/*
 * procedure declarations
 */
char	*balloc();

/*
 * Now all the global variables
 */
extern int	maxitems;
extern int	maxrow;
extern char	*end_sb, *end_mem, *startmem;
extern char	*_top, *_base;
extern int	LINES, COLS;
extern int	is_saved;
extern WINDOW	*hw, *kw;		/* overlay scratch window */
extern int	reinit;
extern int	revno, verno;
extern int	is_me;
extern int	iguess;
extern int	bailout;
extern int	sc_fd;

extern char	s_menu[], s_score[], s_save[];
extern char	nullstr[], *it, *tbuf, *you, *no_mem;

extern struct array	s_names[], _guesses[];
extern char	*s_guess[], *p_guess[], *r_guess[], *ws_guess[];
extern char	f_damage[];

extern bool	amulet, after, again, askme, door_stop, expert, fastmode,
		faststate, fight_flush, firstmove, in_shell,
		noscore, passgo, playing, running, save_msg, saw_amulet,
		slow_invent, terse, was_trapped, wizard;

extern bool	p_know[], r_know[], s_know[], ws_know[];

extern char	*a_names[], fruit[], *flash_msg,
		*he_man[], *helpcoms[], *helpobjs[],
		home[], huh[], macro[], *intense, outbuf[], *p_colors[],
		*prbuf, *r_stones[], *release, runch,
		*type_ahead, take, *w_names[], whoami[],
		*ws_made[], *ws_type[];

extern byte	*_level, *_flags;

extern int	a_chances[], a_class[], count, dnum, food_left,
		fung_hit, group, hungry_state, inpack, lastscore,
		level, max_level, mpos, no_command, no_food, no_move,
		ntraps, purse, quiet, total;

extern long	seed, *e_levels;

extern char	*_whoami;

/*
 * Function types
 */

THING	*moat();

char	*charge_str(), *ctime(), *getenv(), *inv_name(),
	*killname(), *malloc(), *noterse(), *nothing(), *num(), *ring_num(),
	*strcat(), *strcpy(), *tr_name(),
	*vowelstr(), *calloc();

int	msg(char *fmt, ...), addmsg(char *fmt, ...),
	ifterse(char *tfmt, char *fmt, ...), fatal(char *msg, ...),
	chopmsg(char *s, char *shmsg, char *lnmsg, ...);

int	auto_save(), doctor(), endit(), leave(), nohaste(), quit(),
	rollwand(), runners(), sight(), stomach(), swander(), tstp(),
	turn_see(), unconfuse(), unsee();
