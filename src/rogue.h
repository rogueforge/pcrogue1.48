/*
 * Rogue definitions and variable declarations
 *
 * @(#)rogue.h	1.4 (A.I. Design) 12/14/84
 */

#include <ctype.h>

/*
 * Options set for PC rogue
 */

/*
 * if DEBUG or WIZARD is changed
 * might as well recompile everything
 */
#define REV 1
#define VER 48

#ifndef SCOREFILE
#define SCOREFILE "rogue.scr"		/* the Makefile normally sets this */
#endif
#define SAVEFILE  "rogue.save"		/* in the player's home directory */
#define ENVFILE	  ".rogueopts"		/* ditto */
#define MACROSZ 41

#define ifterse0 ifterse
#define ifterse1 ifterse
#define ifterse2 ifterse
#define ifterse3 ifterse
#define ifterse4 ifterse

/*
 * bcopy(a, b):
 *	copy scalar/struct b into a.  (On the PC this was MANX
 *	movmem(&b, &a, sizeof a) -- movmem is source-first, so &b -> &a
 *	is a = b.)
 */
#define bcopy(a, b)	((a) = (b))
#define stpchr index
typedef unsigned char byte;
#ifndef bool			/* 4.3 BSD curses.h already defines bool */
typedef unsigned char bool;
#endif

/*
 * Maximum number of different things
 */
#define MAXROOMS	9
#define MAXTHINGS	9
#define MAXOBJ		9
#define MAXPACK		23
#define MAXTRAPS	10
#define AMULETLEVEL	26
#define	NUMTHINGS	7	/* number of types of things */
#define MAXPASS		13	/* upper limit on number of passages */
#define MAXNAME		20	/* Maximum Length of a scroll */
/* Maximum number of randomly generated things */
#define MAXITEMS	83

/*
 * All the fun defines
 */
#define shint		int		/* short integer (for very small #s) */
#define when		break;case
#define otherwise	break;default
#define until(expr)	while (!(expr))
#define next(ptr)	(*ptr).l_next
#define prev(ptr)	(*ptr).l_prev
#ifdef UNIX
#define winat(y, x)	(moat(y, x) != NULL ? moat(y, x)->t_disguise \
					    : chat(y, x))
#define DISTANCE(y1, x1, y2, x2) (((x2) - (x1)) * ((x2) - (x1)) \
				 + ((y2) - (y1)) * ((y2) - (y1)))
#endif
#ifdef UNIX
#define ce(a, b)	((a).x == (b).x && (a).y == (b).y)
#else
#define ce(a, b)	_ce(&(a), &(b))
#endif
#define hero		player.t_pos
#define pstats		player.t_stats
#define pack		player.t_pack
#define proom		player.t_room
#define max_hp		player.t_stats.s_maxhp
#define attach(a,b)	_attach(&a,b)
#define detach(a,b)	_detach(&a,b)
#define free_list(a)	_free_list(&a)
#define max(a, b)	((a) > (b) ? (a) : (b))
#define on(thing, flag)	(((thing).t_flags & (flag)) != 0)
#ifndef CTRL			/* 4.3 BSD <sgtty.h> already defines CTRL */
#define CTRL(ch)	('ch' & 037)
#endif
#ifdef NCURSES_VERSION
/*
 * ncurses build: modern ANSI cpp won't substitute the arg inside the
 * pre-ANSI 'ch' char literal (every CTRL(x) would collapse to one value),
 * so map the letters the game uses to their control codes explicitly.
 */
#undef CTRL
#define CTRL(c)		CTRL_##c
#define CTRL_D		004
#define CTRL_F		006
#define CTRL_G		007
#define CTRL_L		014
#define CTRL_R		022
#define CTRL_T		024
#endif
#define GOLDCALC	(rnd(50 + 10 * level) + 2)
#define ISRING(h, r)	(cur_ring[h] != NULL && cur_ring[h]->o_which == r)
#define ISWEARING(r)	(ISRING(LEFT, r) || ISRING(RIGHT, r))
#define ISMULT(type)	(type == POTION || type == SCROLL \
			 || type == FOOD || type == GOLD)
#define chat(y, x)	(_level[INDEX(y, x)])
#define flat(y, x)	(_flags[INDEX(y, x)])
#define unc(cp)		(cp).y, (cp).x
#define isfloor(c)	((c) == FLOOR || (c) == PASSAGE)
#define isgone(rp)	(((rp)->r_flags & ISGONE) \
			 && ((rp)->r_flags & ISMAZE) == 0)
#ifdef WIZARD
#define debug		if (wizard) msg
#endif

/*
 * Things that appear on the screens.  These glyph values are stored in the
 * map AND read back (via inch/winat) and compared to these same constants,
 * so a tile's value just has to equal its displayed character.  They are
 * the classic portable-ASCII Rogue set, for plain 4.3 BSD curses (7-bit).
 */
#define PASSAGE		'#'
#define DOOR		'+'
#define FLOOR		'.'
#define PLAYER		'@'
#define TRAP		'^'
#define STAIRS		'%'
#define GOLD		'*'
#define POTION		'!'
#define SCROLL		'?'
#define FOOD		':'
#define STICK		'/'
#define ARMOR		']'
#define AMULET		','
#define RING		'='
#define WEAPON		')'
#define VWALL		'|'
#define HWALL		'-'
/*
 * The corners are just '-' in ASCII, so they collapse into the HWALL
 * switch case.
 */
#define ULWALL		HWALL
#define URWALL		HWALL
#define LLWALL		HWALL
#define LRWALL		HWALL
/*
 * WALL_CORNERS: the four corner cases for switch statements that treat every
 * wall glyph alike.  Empty here: the corners share HWALL's value and would
 * be duplicate case labels.
 */
#define WALL_CORNERS
#define MAGIC		'$'
#define	BMAGIC		'+'
#define CALLABLE	-1

/*
 * Various constants
 */
#define BEARTIME	spread(3)
#define SLEEPTIME	spread(5)
#define HEALTIME	spread(30)
#define HOLDTIME	spread(2)
#define WANDERTIME	spread(70)
#define HUHDURATION	spread(20)
#define SEEDURATION	spread(300)
#define HUNGERTIME	spread(1300)
#define MORETIME	150
#define STOMACHSIZE	2000
#define STARVETIME	850
#define ESCAPE		27
/* return codes from the option editor's get_ functions */
#define NORM		0	/* option set normally */
#define QUIT		1	/* leave the option editor */
#define MINUS		2	/* back up to the previous option */
#define LEFT		0
#define RIGHT		1
#define BOLT_LENGTH	6
#define LAMPDIST	3

/*
 * Save against things
 */
#define VS_POISON	00
#define VS_PARALYZATION	00
#define VS_LUCK		01
#define VS_DEATH	00
#define VS_BREATH	02
#define VS_MAGIC	03

/*
 * Various flag bits
 */
/* flags for rooms */
#define ISDARK	 0x0001		/* room is dark */
#define ISGONE	 0x0002		/* room is gone (a corridor) */
#define	ISMAZE	 0x0004		/* room is a maze */

/* flags for objects */
#define ISCURSED 0x0001		/* object is cursed */
#define ISKNOW	 0x0002		/* player knows details about the object */
#define DIDFLASH 0x0004		/* has the vorpal weapon flashed */
#define ISEGO	 0x0008		/* weapon has control of player */
#define ISMISL	 0x0010		/* object is a missile type */
#define ISMANY	 0x0020		/* object comes in groups */
#define ISREVEAL 0x0040		/* Do you know who the enemy of the object is */

/* flags for creatures */
#define ISBLIND	 0x0001		/* creature is blind */
#define SEEMONST 0x0002		/* hero can detect unseen monsters */
#define ISRUN	 0x0004		/* creature is running at the player */
#define ISFOUND	 0x0008		/* creature has been seen (used for objects) */
#define ISINVIS	 0x0010		/* creature is invisible */
#define ISMEAN	 0x0020		/* creature can wake when player enters room */
#define ISGREED	 0x0040		/* creature runs to protect gold */
#define ISHELD	 0x0080		/* creature has been held */
#define ISHUH	 0x0100		/* creature is confused */
#define ISREGEN	 0x0200		/* creature can regenerate */
#define CANHUH	 0x0400		/* creature can confuse */
#define CANSEE	 0x0800		/* creature can see invisible creatures */
#define ISCANC	 0x1000		/* creature has special qualities cancelled */
#define ISSLOW	 0x2000		/* creature has been slowed */
#define ISHASTE	 0x4000		/* creature has been hastened */
#define ISFLY	 0x8000		/* creature is of the flying type */

/*
 * Flags for level map
 */
#define F_PASS		0x040		/* is a passageway */
#define F_MAZE		0x020		/* have seen this corridor before */
#define F_REAL		0x010		/* what you see is what you get */
#define F_PNUM		0x00f		/* passage number mask */
#define F_TMASK		0x007		/* trap number mask */

/*
 * Trap types
 */
#define T_DOOR	00
#define T_ARROW	01
#define T_SLEEP	02
#define T_BEAR	03
#define T_TELEP	04
#define T_DART	05
#define NTRAPS	6

/*
 * Potion types
 */
#define P_CONFUSE	0
#define P_PARALYZE	1
#define P_POISON	2
#define P_STRENGTH	3
#define P_SEEINVIS	4
#define P_HEALING	5
#define P_MFIND		6
#define	P_TFIND 	7
#define	P_RAISE		8
#define P_XHEAL		9
#define P_HASTE		10
#define P_RESTORE	11
#define P_BLIND		12
#define P_NOP		13
#define MAXPOTIONS	14

/*
 * Scroll types
 */
#define S_CONFUSE	0
#define S_MAP		1
#define S_HOLD		2
#define S_SLEEP		3
#define S_ARMOR		4
#define S_IDENT		5
#define S_SCARE		6
#define S_GFIND		7
#define S_TELEP		8
#define S_ENCH		9
#define S_CREATE	10
#define S_REMOVE	11
#define S_AGGR		12
#define S_NOP		13
#define S_VORPAL	14
#define MAXSCROLLS	15

/*
 * Weapon types
 */
#define MACE		0
#define SWORD		1
#define BOW		2
#define ARROW		3
#define DAGGER		4
#define TWOSWORD	5
#define DART		6
#define CROSSBOW	7
#define BOLT		8
#define SPEAR		9
#define FLAME		10	/* fake entry for dragon breath (ick) */
#define MAXWEAPONS	10	/* this should equal FLAME */

/*
 * Armor types
 */
#define LEATHER		0
#define RING_MAIL	1
#define STUDDED_LEATHER	2
#define SCALE_MAIL	3
#define CHAIN_MAIL	4
#define SPLINT_MAIL	5
#define BANDED_MAIL	6
#define PLATE_MAIL	7
#define MAXARMORS	8

/*
 * Ring types
 */
#define R_PROTECT	0
#define R_ADDSTR	1
#define R_SUSTSTR	2
#define R_SEARCH	3
#define R_SEEINVIS	4
#define R_NOP		5
#define R_AGGR		6
#define R_ADDHIT	7
#define R_ADDDAM	8
#define R_REGEN		9
#define R_DIGEST	10
#define R_TELEPORT	11
#define R_STEALTH	12
#define R_SUSTARM	13
#define MAXRINGS	14

/*
 * Rod/Wand/Staff types
 */

#define WS_LIGHT	0
#define WS_HIT		1
#define WS_ELECT	2
#define WS_FIRE		3
#define WS_COLD		4
#define WS_POLYMORPH	5
#define WS_MISSILE	6
#define WS_HASTE_M	7
#define WS_SLOW_M	8
#define WS_DRAIN	9
#define WS_NOP		10
#define WS_TELAWAY	11
#define WS_TELTO	12
#define WS_CANCEL	13
#define MAXSTICKS	14

/*
 * Now we define the structures and types
 */

/*
 * Help list
 */

struct h_list {
    char h_ch;
    char *h_desc;
};

/*
 * Coordinate data type
 */
typedef struct {
    shint x;
    shint y;
} coord;

typedef unsigned int str_t;

/*
 * Stuff about magic items
 */

struct magic_item {
    char *mi_name;
    shint mi_prob;
    short mi_worth;
};

struct array {
    char storage[MAXNAME + 1];
};

/*
 * Room structure
 */
struct room {
    coord r_pos;			/* Upper left corner */
    coord r_max;			/* Size of room */
    coord r_gold;			/* Where the gold is */
    int r_goldval;			/* How much the gold is worth */
    short r_flags;			/* Info about the room */
    shint r_nexits;			/* Number of exits */
    coord r_exit[12];			/* Where the exits are */
};

/*
 * Structure describing a fighting being
 */
struct stats {
    str_t s_str;			/* Strength */
    long s_exp;				/* Experience */
    shint s_lvl;			/* Level of mastery */
    shint s_arm;			/* Armor class */
    shint s_hpt;			/* Hit points */
    char *s_dmg;			/* String describing damage done */
    shint s_maxhp;			/* Max hit points */
};

/*
 * Structure for monsters and player
 */
union thing {
    struct {
	union thing *_l_next, *_l_prev;	/* Next pointer in link */
	coord _t_pos;			/* Position */
	char _t_turn;			/* If slowed, is it a turn to move */
	char _t_type;			/* What it is */
	byte _t_disguise;		/* What mimic looks like */
	byte _t_oldch;			/* Character that was where it was */
	coord *_t_dest;			/* Where it is running to */
	short _t_flags;			/* State word */
	struct stats _t_stats;		/* Physical description */
	struct room *_t_room;		/* Current room for thing */
	union thing *_t_pack;		/* What the thing is carrying */
    } _t;
    struct {
	union thing *_l_next, *_l_prev;	/* Next pointer in link */
	shint _o_type;			/* What kind of object it is */
	coord _o_pos;			/* Where it lives on the screen */
	char *_o_text;			/* What it says if you read it */
	char _o_launch;			/* What you need to launch it */
	char *_o_damage;		/* Damage if used like sword */
	char *_o_hurldmg;		/* Damage if thrown */
	shint _o_count;			/* Count for plural objects */
	shint _o_which;			/* Which object of a type it is */
	shint _o_hplus;			/* Plusses to hit */
	shint _o_dplus;			/* Plusses to damage */
	short _o_ac;			/* Armor class */
	short _o_flags;			/* Information about objects */
	char _o_enemy;			/* If it is enchanted, who it hates */
	shint _o_group;			/* Group number for this object */
    } _o;
};

typedef union thing THING;

#define l_next		_t._l_next
#define l_prev		_t._l_prev
#define t_pos		_t._t_pos
#define t_turn		_t._t_turn
#define t_type		_t._t_type
#define t_disguise	_t._t_disguise
#define t_oldch		_t._t_oldch
#define t_dest		_t._t_dest
#define t_flags		_t._t_flags
#define t_stats		_t._t_stats
#define t_pack		_t._t_pack
#define t_room		_t._t_room
#define o_type		_o._o_type
#define o_pos		_o._o_pos
#define o_text		_o._o_text
#define o_launch	_o._o_launch
#define o_damage	_o._o_damage
#define o_hurldmg	_o._o_hurldmg
#define o_count		_o._o_count
#define o_which		_o._o_which
#define o_hplus		_o._o_hplus
#define o_dplus		_o._o_dplus
#define o_ac		_o._o_ac
#define o_charges	o_ac
#define o_goldval	o_ac
#define o_flags		_o._o_flags
#define o_group		_o._o_group
#define o_enemy		_o._o_enemy

/*
 * Array containing information on all the various types of monsters
 */
struct monster {
    char *m_name;			/* What to call the monster */
    shint m_carry;			/* Probability of carrying something */
    short m_flags;			/* Things about the monster */
    struct stats m_stats;		/* Initial stats */
};

#define TOPSCORES	10
struct sc_ent {
	char sc_name[38];
	int sc_rank;
	int sc_gold;
	int sc_fate;
	int sc_level;
};

/*
 * External variables
 */

extern THING	*cur_armor, *cur_ring[2], *cur_weapon,
		*lvl_obj, *mlist, player;

extern coord	delta, oldpos;

extern struct room	*oldrp, passages[], rooms[];

extern struct stats	max_stats;

extern struct monster	monsters[];

extern struct magic_item	p_magic[], r_magic[], s_magic[],
				things[], ws_magic[];

/*
 * Function types
 */

coord	*find_dest();

THING	*find_mons(), *find_obj(), *get_item(), *new_item(),
	*new_thing(), *wake_monster();
struct room	*roomin();

#ifdef NCURSES_VERSION
/*
 * ncurses build: a few of the game's old global names collide with
 * ncurses/stdio functions.  <curses.h> is already included above, so
 * rename only the game's own uses -- the library keeps its
 * flash()/typeahead()/remove().
 */
#define flash		rogue_flash
#define typeahead	rogue_typeahead
#define remove		rogue_remove
#endif

#include "extern.h"

/*
 * The PC's colour and attribute requests.  4.3 BSD curses has only
 * standout() and standend(), so these do nothing.
 */
#define bold()				/* plain 4.3 curses: no bold, and */
#define high()				/* NOT standout() -- reverse-video */

#define uline()				/* plain: no underline (see above) */

/*
 * No colour: every colour becomes normal text.  The "bright" ones map to
 * bold(), which on plain 4.3 curses is itself a no-op -- better flat than
 * reverse-video everywhere.
 */
#define is_color	FALSE
#define green()
#define cyan()
#define red()
#define magenta()
#define brown()
#define blue()
#define yellow()	bold()
#define lred()		bold()
#define lblue()		bold()
#define lmagenta()	bold()
#define lgrey()		bold()
#define dgrey()

#define is_bw		(!is_color)

#define getxy		getrc		/* the game's cursor-position helper */

/*
 * Box-drawing corner/edge indices, and the box drawn around the
 * tombstone, in portable ASCII (+ - |).
 */
#define BX_UL	0
#define BX_UR	1
#define BX_LL	2
#define BX_LR	3
#define BX_VW	4
#define BX_HT	5
#define BX_HB	6
#define BX_SIZE	7

typedef byte boxch;
#define GLYPH_DBL	{ '+', '+', '+', '+', '|', '-', '-' }
#define BOXADD(y, x, g)		mvaddch((y), (x), (g))
#define BOXHLINE(r, c, g, n)	\
	do { move((r), (c)); repchr((g), (n)); } while (0)

extern boxch dbl_box[BX_SIZE];
