/*
 * File with various monster functions in it
 *
 * @(#)monsters.c	1.4 (A.I. Design) 12/14/84
 */

#include <curses.h>
#include "rogue.h"

/*
 * List of monsters in rough order of vorpalness
 */

static char *lvl_mons =  "K BHISOR LCA NYTWFP GMXVJD";
static char *wand_mons = "KEBHISORZ CAQ YTW PUGM VJ ";

/*
 * randmonster:
 *	Pick a monster to show up.  The lower the level,
 *	the meaner the monster.
 */
randmonster(wander)
bool wander;
{
    register int d;
    register char *mons;

    mons = wander ? wand_mons : lvl_mons;
    do
    {
	int r10 = rnd(5) + rnd(6);

	d = level + (r10 - 5);
	if (d < 1)
	    d = rnd(5) + 1;
	if (d > 26)
	    d = rnd(5) + 22;
    } while (mons[--d] == ' ');
    return mons[d];
}

/*
 * new_monster:
 *	Pick a new monster and add it to the list
 */
new_monster(tp, type, cp)
THING *tp;
byte type;
coord *cp;
{
    register struct monster *mp;
    register int lev_add;

    if ((lev_add = level - AMULETLEVEL) < 0)
	lev_add = 0;
    attach(mlist, tp);
    tp->t_type = type;
    tp->t_disguise = type;
    bcopy(tp->t_pos, *cp);
    tp->t_oldch = '@';
    tp->t_room = roomin(cp);
    mp = &monsters[tp->t_type - 'A'];
    tp->t_stats.s_lvl = mp->m_stats.s_lvl + lev_add;
    tp->t_stats.s_maxhp = tp->t_stats.s_hpt = roll(tp->t_stats.s_lvl, 8);
    tp->t_stats.s_arm = mp->m_stats.s_arm - lev_add;
    tp->t_stats.s_dmg = mp->m_stats.s_dmg;
    tp->t_stats.s_str = mp->m_stats.s_str;
    tp->t_stats.s_exp = mp->m_stats.s_exp + lev_add * 10 + exp_add(tp);
    tp->t_flags = mp->m_flags;
    tp->t_turn = TRUE;
    tp->t_pack = NULL;
    if (ISWEARING(R_AGGR))
	start_run(cp);
    if (type == 'F')
	tp->t_stats.s_dmg = f_damage;
    if (type == 'X')
	switch (rnd(level > 25 ? 9 : 8))
	{
	    when 0: tp->t_disguise = GOLD;
	    when 1: tp->t_disguise = POTION;
	    when 2: tp->t_disguise = SCROLL;
	    when 3: tp->t_disguise = STAIRS;
	    when 4: tp->t_disguise = WEAPON;
	    when 5: tp->t_disguise = ARMOR;
	    when 6: tp->t_disguise = RING;
	    when 7: tp->t_disguise = STICK;
	    when 8: tp->t_disguise = AMULET;
	}
}

/*
 * f_restor():
 *	restor initial damage string for flytraps
 */
f_restor()
{
    register struct monster *mp = &monsters['F' - 'A'];

    fung_hit = 0;
    strcpy(f_damage, mp->m_stats.s_dmg);
}

/*
 * expadd:
 *	Experience to add for this monster's level/hit points
 */
exp_add(tp)
register THING *tp;
{
    register int mod;

    if (tp->t_stats.s_lvl == 1)
	mod = tp->t_stats.s_maxhp / 8;
    else
	mod = tp->t_stats.s_maxhp / 6;
    if (tp->t_stats.s_lvl > 9)
	mod *= 20;
    else if (tp->t_stats.s_lvl > 6)
	mod *= 4;
    return mod;
}

/*
 * wanderer:
 *	Create a new wandering monster and aim it at the player
 */
wanderer()
{
    int i;
    register struct room *rp;
    register THING *tp;
    coord cp;
    register int cnt = 0;

    /*
     * can we allocate a new monster
     */
    if ((tp = new_item()) == NULL)
	return;
    do
    {
	if (cnt++ >= 500)
	{
	    discard(tp);
	    return;
	}
	i = rnd_room();
	if ((rp = &rooms[i]) == proom)
	    continue;
	rnd_pos(rp, &cp);
    } while (!(rp != proom && moat(cp.y, cp.x) == NULL
	&& step_ok(winat(cp.y, cp.x))));
    new_monster(tp, randmonster(TRUE), &cp);
#ifdef TEST
    if (bailout && me())
	msg("wanderer bailout");
#endif TEST
#ifdef WIZARD
    if (wizard)
	msg("started a wandering %s", monsters[tp->t_type - 'A'].m_name);
#endif
    start_run(&tp->t_pos);
}

/*
 * wake_monster:
 *	What to do when the hero steps next to a monster
 */
THING *
wake_monster(y, x)
int y, x;
{
    register THING *tp;
    register struct room *rp;
    register byte ch;
    register int dst;

    if ((tp = moat(y, x)) == NULL)
	return tp;
    ch = tp->t_type;
    /*
     * Every time he sees mean monster, it might start chasing him
     */
    if (!on(*tp, ISRUN) && rnd(3) != 0 && on(*tp, ISMEAN) && !on(*tp, ISHELD)
	&& !ISWEARING(R_STEALTH))
    {
	tp->t_dest = &hero;
	tp->t_flags |= ISRUN;
    }
    if (ch == 'M' && !on(player, ISBLIND) && !on(*tp, ISFOUND)
	&& !on(*tp, ISCANC) && on(*tp, ISRUN))
    {
	rp = proom;
	dst = DISTANCE(y, x, hero.y, hero.x);
	if ((rp != NULL && !(rp->r_flags & ISDARK)) || dst < LAMPDIST)
	{
	    tp->t_flags |= ISFOUND;
	    if (!save(VS_MAGIC))
	    {
		if (on(player, ISHUH))
		    lengthen(unconfuse, rnd(20) + HUHDURATION);
		else
		    fuse(unconfuse, 0, rnd(20) + HUHDURATION);
		player.t_flags |= ISHUH;
		msg("the medusa's gaze has confused you");
	    }
	}
    }
    /*
     * Let greedy ones guard gold
     */
    if (on(*tp, ISGREED) && !on(*tp, ISRUN))
    {
	tp->t_flags = tp->t_flags|ISRUN;
	if (proom->r_goldval)
	    tp->t_dest = &proom->r_gold;
	else
	    tp->t_dest = &hero;
    }
    return tp;
}

/*
 * give_pack:
 *	Give a pack to a monster if it deserves one
 */
give_pack(tp)
THING *tp;
{
    /*
     * check if we can allocate a new item
     */
    if (total < MAXITEMS && rnd(100) < monsters[tp->t_type - 'A'].m_carry)
	attach(tp->t_pack, new_thing());
}

/*
 * pick_mons:
 *	Choose a sort of monster for the enemy of a vorpally enchanted weapon
 */
pick_mons()
{
    register char *cp = lvl_mons + strlen(lvl_mons);

    while (--cp >= lvl_mons && rnd(10))
	;
    while (cp >= lvl_mons && *cp == ' ')
	cp--;
    if (cp < lvl_mons)
	return 'M';
    return *cp;
}

/*
 * moat(x,y):
 *	returns pointer to monster at coordinate
 *	if no monster there return NULL
 */
THING *
moat(my, mx)
int my, mx;
{
    register THING *tp;

    for (tp = mlist; tp != NULL; tp = next(tp))
	if (tp->t_pos.x == mx && tp->t_pos.y == my)
	    return (tp);
    return (NULL);
}

/*
 * Code for handling the various special properties of the slime
 *
 * @(#)slime.c	1.0 (A.I. Design 1.42) 1/17/85
 */

static coord slimy;

/*
 * slime_split:
 *	Called when it has been decided that A slime should divide itself
 */
slime_split(tp)
THING *tp;
{
    register THING *nslime;

    if (new_slime(tp) == 0 || (nslime = new_item()) == NULL)
	return;
    msg("The slime divides.  Ick!");
    new_monster(nslime, 'S', &slimy);
    if (cansee(slimy.y, slimy.x))
    {
	nslime->t_oldch = chat(slimy.y, slimy.x);
	mvaddch(slimy.y, slimy.x, 'S');
    }
    start_run(&slimy);
}

/*
 * new_slime:
 *	Find a spot for a new slime next to tp, or next to another
 *	slime; nonzero if there was one.
 */
new_slime(tp)
THING *tp;
{
    register int y, x, ty, tx, ret;
    THING *ntp;
    coord sp;

    ret = 0;
    tp->t_flags |= ISFLY;
    if (plop_monster((ty = tp->t_pos.y), (tx = tp->t_pos.x), &sp) == 0)
    {
	/*
	 * There were no open spaces next to this slime, look for other
	 * slimes that might have open spaces next to them.
	 */
	for (y = ty - 1; y <= ty + 1; y++)
	    for (x = tx - 1; x <= tx + 1; x++)
		if (winat(y, x) == 'S' && (ntp = moat(y, x)))
		{
		    if (ntp->t_flags & ISFLY)
			continue;		/* Already done this one */
		    if (new_slime(ntp))
		    {
			y = ty + 2;
			x = tx + 2;
		    }
		}
    }
    else
    {
	ret = 1;
	slimy = sp;
    }
    tp->t_flags &= ~ISFLY;
    return ret;
}

/*
 * plop_monster:
 *	Pick a random empty spot next to (r, c) for a monster;
 *	nonzero if there was one.
 */
plop_monster(r, c, cp)
int r, c;
coord *cp;
{
    register int y, x;
    char appear = 0;
    byte ch;

    for (y = r - 1; y <= r + 1; y++)
	for (x = c - 1; x <= c + 1; x++)
	{
	    /*
	     * Don't put a monster in top of the player.
	     */
	    if ((y == hero.y && x == hero.x) || offmap(y, x))
		continue;
	    /*
	     * Or anything else nasty
	     */
	    if (moat(y, x) == NULL && step_ok(ch = winat(y, x)))
	    {
		if (ch == SCROLL && find_obj(y, x)->o_which == S_SCARE)
		    continue;
		if (rnd(++appear) == 0)
		{
		    cp->y = y;
		    cp->x = x;
		}
	    }
	}
    return appear;
}
