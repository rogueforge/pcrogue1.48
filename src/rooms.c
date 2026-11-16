/*
 * Create the layout for the new level
 *
 * @(#)rooms.c	1.4 (A.I. Design) 12/16/84
 */

#include <curses.h>
#include "rogue.h"

#define GOLDGRP 1

/*
 * do_rooms:
 *	Create rooms and corridors with a connectivity graph
 */
do_rooms()
{
    register int i, rm;
    struct room *rp;
    register THING *tp;
    int left_out;
    coord top;
    coord bsze;
    coord mp;
    int old_lev;
    int endline;

    endline = maxrow + 1;

    old_lev = level;
    /*
     * bsze is the maximum room size.  Bound the width to the map arrays
     * (MAXCOLS): the map is a fixed MAXCOLS*(MAXLINES-3) buffer, so a room
     * generated past column MAXCOLS-1 would index off the end and corrupt the
     * heap.  setup() already clamps COLS, but be defensive here too.
     */
    if (COLS > MAXCOLS)
	COLS = MAXCOLS;
    bsze.x = COLS / 3;
    bsze.y = endline / 3;
    /*
     * Clear things for a new level
     */
    for (rp = rooms; rp < &rooms[MAXROOMS]; rp++)
	rp->r_goldval = rp->r_nexits = rp->r_flags = 0;
    /*
     * Put the gone rooms, if any, on the level
     */
    left_out = rnd(4);
    for (i = 0; i < left_out; i++)
    {
	do
	    rp = &rooms[(rm = rnd_room())];
	while (rp->r_flags & ISMAZE);
	rp->r_flags |= ISGONE;
#ifdef TEST
	if (rm > 2 && ((level > 10 && rnd(20) < level - 9) || istest()))
#else TEST
	if (rm > 2 && level > 10 && rnd(20) < level - 9)
#endif TEST
	    rp->r_flags |= ISMAZE;
    }
    /*
     * dig and populate all the rooms on the level
     */
    for (i = 0, rp = rooms; i < MAXROOMS; rp++, i++)
    {
	/*
	 * Find upper left corner of box that this room goes in
	 */
	top.x = (i % 3) * bsze.x + 1;
	top.y = i / 3 * bsze.y;
	if (rp->r_flags & ISGONE)
	{
	    /*
	     * If the gone room is a maze room, draw the maze and set the
	     * size equal to the maximum possible.
	     */
	    if (rp->r_flags & ISMAZE)
	    {
		rp->r_pos.x = top.x;
		rp->r_pos.y = top.y;
		draw_maze(rp);
	    }
	    else
	    {
		/*
		 * Place a gone room.  Make certain that there is a blank line
		 * for passage drawing.
		 */
		do
		{
		    rp->r_pos.x = top.x + rnd(bsze.x - 2) + 1;
		    rp->r_pos.y = top.y + rnd(bsze.y - 2) + 1;
		    rp->r_max.x = -COLS;
		    rp->r_max.x = -endline;
		} while (!(rp->r_pos.y > 0 && rp->r_pos.y < endline - 1));
	    }
	    continue;
	}
	if (rnd(10) < (level - 1))
	    rp->r_flags |= ISDARK;
	/*
	 * Find a place and size for a random room
	 */
	do
	{
	    rp->r_max.x = rnd(bsze.x - 4) + 4;
	    rp->r_max.y = rnd(bsze.y - 4) + 4;
	    rp->r_pos.x = top.x + rnd(bsze.x - rp->r_max.x);
	    rp->r_pos.y = top.y + rnd(bsze.y - rp->r_max.y);
	} while (rp->r_pos.y == 0);
	draw_room(rp);
	/*
	 * Put the gold in
	 */
	if ((rnd(2) == 0) && (!saw_amulet || (level >= max_level)))
	{
	    THING *gold;

	    if ((gold = new_item()) != NULL)
	    {
		gold->o_goldval = rp->r_goldval = GOLDCALC;
		while (1)
		{
		    byte gch;

		    rnd_pos(rp, &rp->r_gold);
		    gch = chat(rp->r_gold.y, rp->r_gold.x);
		    if (isfloor(gch))
			break;
		}
		bcopy(gold->o_pos, rp->r_gold);
		gold->o_flags = ISMANY;
		gold->o_group = GOLDGRP;
		gold->o_type = GOLD;
		attach(lvl_obj, gold);
		chat(rp->r_gold.y, rp->r_gold.x) = GOLD;
	    }
	}
	/*
	 * Put the monster in
	 */
	if (rnd(100) < (rp->r_goldval > 0 ? 80 : 25))
	{
	    if ((tp = new_item()) != NULL)
	    {
		byte mch;

		do
		{
		    rnd_pos(rp, &mp);
		    mch = winat(mp.y, mp.x);
		} while (!isfloor(mch));
		new_monster(tp, randmonster(FALSE), &mp);
		give_pack(tp);
	    }
	}
    }
}

/*
 * draw_room:
 *	Draw a box around a room and lay down the floor
 */
draw_room(rp)
struct room *rp;
{
    register int y, x;

    /*
     * Here we draw normal rooms, one side at a time
     */
    vert(rp, rp->r_pos.x);			/* Draw left side */
    vert(rp, rp->r_pos.x + rp->r_max.x - 1);	/* Draw right side */
    horiz(rp, rp->r_pos.y);			/* Draw top */
    horiz(rp, rp->r_pos.y + rp->r_max.y - 1);	/* Draw bottom */
    chat(rp->r_pos.y, rp->r_pos.x) = ULWALL;
    chat(rp->r_pos.y, rp->r_pos.x + rp->r_max.x - 1) = URWALL;
    chat(rp->r_pos.y + rp->r_max.y - 1, rp->r_pos.x) = LLWALL;
    chat(rp->r_pos.y + rp->r_max.y - 1, rp->r_pos.x + rp->r_max.x - 1) = LRWALL;
    /*
     * Put the floor down
     */
    for (y = rp->r_pos.y + 1; y < rp->r_pos.y + rp->r_max.y - 1; y++)
	for (x = rp->r_pos.x + 1; x < rp->r_pos.x + rp->r_max.x - 1; x++)
	    chat(y, x) = FLOOR;
}

/*
 * vert:
 *	Draw a vertical line
 */
vert(rp, startx)
register struct room *rp;
register int startx;
{
    register int y;

    for (y = rp->r_pos.y + 1; y <= rp->r_max.y + rp->r_pos.y - 1; y++)
	chat(y, startx) = VWALL;
}

/*
 * horiz:
 *	Draw a horizontal line
 */
horiz(rp, starty)
struct room *rp;
int starty;
{
    register int x;

    for (x = rp->r_pos.x; x <= rp->r_pos.x + rp->r_max.x - 1; x++)
	chat(starty, x) = HWALL;
}

/*
 * rnd_pos:
 *	Pick a random spot in a room
 */
rnd_pos(rp, cp)
register struct room *rp;
register coord *cp;
{
    cp->x = rp->r_pos.x + rnd(rp->r_max.x - 2) + 1;
    cp->y = rp->r_pos.y + rnd(rp->r_max.y - 2) + 1;
}

/*
 * enter_room:
 *	Code that is executed whenver you appear in a room
 */
enter_room(cp)
register coord *cp;
{
    register struct room *rp;
    register int y, x;
    register THING *tp;

    rp = proom = roomin(cp);
    if (bailout || (rp->r_flags & ISGONE && (rp->r_flags & ISMAZE) == 0))
    {
#ifdef DEBUG
	msg("in a gone room");
#endif DEBUG
	return;
    }
    door_open(rp);
    if (!(rp->r_flags & ISDARK) && !on(player, ISBLIND)
	&& !(rp->r_flags & ISMAZE))
	for (y = rp->r_pos.y; y < rp->r_max.y + rp->r_pos.y; y++)
	{
	    move(y, rp->r_pos.x);
	    for (x = rp->r_pos.x; x < rp->r_max.x + rp->r_pos.x; x++)
	    {
		/*
		 * Displaying monsters is all handled in the
		 * chase code now
		 */
		tp = moat(y, x);
		if (tp == NULL || !see_monst(tp))
		    addch(chat(y, x));
		else
		{
		    tp->t_oldch = chat(y, x);
		    addch(tp->t_disguise);
		}
	    }
	}
}

/*
 * leave_room:
 *	Code for when we exit a room
 */
leave_room(cp)
register coord *cp;
{
    register int y, x;
    register struct room *rp;
    register byte floor;
    register byte ch;

    rp = proom;
    proom = &passages[flat(cp->y, cp->x) & F_PNUM];
    floor = ((rp->r_flags & ISDARK) && !on(player, ISBLIND)) ? ' ' : FLOOR;
    if (rp->r_flags & ISMAZE)
	floor = PASSAGE;
    for (y = rp->r_pos.y + 1; y < rp->r_max.y + rp->r_pos.y - 1; y++)
	for (x = rp->r_pos.x + 1; x < rp->r_max.x + rp->r_pos.x - 1; x++)
	    switch (ch = mvinch(y, x))
	    {
		case ' ':
		case PASSAGE:
		case TRAP:
		case STAIRS:
		    break;
		case FLOOR:
		    if (floor == ' ')
			addch(' ');
		    break;
		default:
		    /*
		     * to check for monster, we have to strip out
		     * standout bit
		     */
		    if (isupper(toascii(ch)))
			if (on(player, SEEMONST))
			{
			    standout();
			    addch(ch);
			    standend();
			    break;
			}
			else if (moat(y, x) != NULL)
			    moat(y, x)->t_oldch = '@';
		    addch(floor);
	    }
    door_open(rp);
}

/*
 * Maze drawing routines.  Based on the algorithm presented in the
 * December 1981 Byte "How to Build a Maze" by David Matuszek.
 *
 * @(#)maze.c	1.4 (A.I. Design) 12/14/84
 */

extern int maxrow;

#define MAXFRNT 100

#define FRONTIER 'F'
#define NOTHING ' '

static shint frcnt, ny, nx, topy, topx;
static shint maxx, maxy;
static shint *fr_y, *fr_x;

/*
 * draw_maze:
 *	Fill a room with a maze.
 */
draw_maze(rp)
struct room *rp;
{
    register int y, x;
    shint fy[MAXFRNT], fx[MAXFRNT];
    int psgcnt;
    coord spos;

    fr_y = fy;
    fr_x = fx;
    maxx = maxy = 0;
    topy = rp->r_pos.y;
    if (topy == 0)
	topy = ++rp->r_pos.y;
    topx = rp->r_pos.x;
    /*
     * Choose a random spot in the maze and initialize the frontier
     * to be the immediate neighbors of this random spot.
     */
    y = topy;
    x = topx;
    splat(y, x);
    new_frontier(y, x);
    /*
     * While there are new frontiers, connect them to the path and
     * possibly expand the frontier even more.
     */
    while (frcnt)
    {
	con_frnt();
	new_frontier(ny, nx);
    }
    /*
     * According to the Grand Beeking, every maze should have a loop
     * Don't worry if you don't understand this.
     */
    rp->r_max.x = maxx - rp->r_pos.x + 1;
    rp->r_max.y = maxy - rp->r_pos.y + 1;
    do
    {
	static coord ld[4] = {
	    -1, 0,
	    0, 1,
	    1, 0,
	    0, -1
	};
	coord *cp;
	int sh;

	rnd_pos(rp, &spos);
	for (psgcnt = 0, cp = ld, sh = 1; cp < &ld[4]; sh <<= 1, cp++)
	{
	    y = cp->y + spos.y; x = cp->x + spos.x;
	    if (!offmap(y, x) && chat(y, x) == PASSAGE)
		psgcnt += sh;
	}
    } while (chat(spos.y, spos.x) == PASSAGE || psgcnt % 5);
    splat(spos.y, spos.x);
}

/*
 * new_frontier:
 *	Add the cells two steps from (y, x) to the frontier.
 */
new_frontier(y, x)
int y, x;
{
    add_frnt(y - 2, x);
    add_frnt(y + 2, x);
    add_frnt(y, x - 2);
    add_frnt(y, x + 2);
}

/*
 * add_frnt:
 *	Add (y, x) to the frontier if it is in range and unused.
 */
add_frnt(y, x)
int y, x;
{
#ifdef DEBUG
    if (frcnt == MAXFRNT - 1)
	debug("MAZE DRAWING ERROR #3\n");
#endif
    if (inrange(y, x) && chat(y, x) == NOTHING)
    {
	chat(y, x) = FRONTIER;
	fr_y[frcnt] = y;
	fr_x[frcnt++] = x;
    }
}

/*
 * con_frnt:
 *	Connect randomly to one of the adjacent points in the spanning tree
 */
con_frnt()
{
    register int n, which, ydelt = 0, xdelt = 0;
    int choice[4];
    int cnt = 0, y, x;

    /*
     * Choose a random frontier
     */
    n = rnd(frcnt);
    ny = fr_y[n];
    nx = fr_x[n];
    fr_y[n] = fr_y[frcnt - 1];
    fr_x[n] = fr_x[--frcnt];

    /*
     * Count and collect the adjacent points we can connect to
     */
    if (maze_at(ny - 2, nx) > 0)
	choice[cnt++] = 0;
    if (maze_at(ny + 2, nx) > 0)
	choice[cnt++] = 1;
    if (maze_at(ny, nx - 2) > 0)
	choice[cnt++] = 2;
    if (maze_at(ny, nx + 2) > 0)
	choice[cnt++] = 3;
    /*
     * Choose one of the open places, connect to it and
     * then the task is complete
     */
    which = choice[rnd(cnt)];
    splat(ny, nx);
    switch (which)
    {
	when 0: which = 1; ydelt = -1;
	when 1: which = 0; ydelt = 1;
	when 2: which = 3; xdelt = -1;
	when 3: which = 2; xdelt = 1;
    }
    y = ny + ydelt;
    x = nx + xdelt;
    if (inrange(y, x))
	splat(y, x);
}

/*
 * maze_at:
 *	Is there maze passage at (y, x)?.
 */
maze_at(y, x)
{
    if (inrange(y, x) && chat(y, x) == PASSAGE)
	return 1;
    else
	return 0;
}

/*
 * splat:
 *	Make (y, x) part of the maze.
 */
splat(y, x)
{
    chat(y, x) = PASSAGE;
    flat(y, x) = F_MAZE|F_REAL;
    if (x > maxx)
	maxx = x;
    if (y > maxy)
	maxy = y;
}

#define MAXY (topy + ((maxrow + 1) / 3))
#define MAXX (topx + COLS / 3)

/*
 * inrange:
 *	Is (y, x) inside the room being mazed?.
 */
inrange(y, x)
int x, y;
{
    return (y >= topy && y < MAXY && x >= topx && x < MAXX);
}
