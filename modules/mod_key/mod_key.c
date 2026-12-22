/*
 *  Copyright © 2006-2013 SplinterGU (Fenix/Bennugd)
 *  Copyright © 2002-2006 Fenix Team (Fenix)
 *  Copyright © 1999-2002 José Luis Cebrián Pagüe (Fenix)
 *
 *  This file is part of Bennu - Game Development
 *
 *  This software is provided 'as-is', without any express or implied
 *  warranty. In no event will the authors be held liable for any damages
 *  arising from the use of this software.
 *
 *  Permission is granted to anyone to use this software for any purpose,
 *  including commercial applications, and to alter it and redistribute it
 *  freely, subject to the following restrictions:
 *
 *     1. The origin of this software must not be misrepresented; you must not
 *     claim that you wrote the original software. If you use this software
 *     in a product, an acknowledgment in the product documentation would be
 *     appreciated but is not required.
 *
 *     2. Altered source versions must be plainly marked as such, and must not be
 *     misrepresented as being the original software.
 *
 *     3. This notice may not be removed or altered from any source
 *     distribution.
 *
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#include "bgddl.h"

#include "xctype.h"

#include "libkey.h"
#include "instance.h"
#include "offsets.h"
#include "dlvaracc.h"

/* --------------------------------------------------------------------------- */

#ifdef __GNUC__
#define _inline inline
#endif

/* --------------------------------------------------------------------------- */
/*
 *  FUNCTION : _get_key
 *
 *  Returns the current status of a key (pressed or not)
 *
 *  PARAMS :
 *      key             Internal code of the key
 *
 *  RETURN VALUE :
 *      A non-zero positive value if the key is pressed, 0 otherwise
 */

static _inline int _get_key( int code )
{
    key_equiv * curr ;
    int found = 0 ;

    if ( !keystate ) return 0;

    curr = &key_table[code] ;

    while ( curr && found == 0 )
    {
        found = keystate[curr->sdlk_equiv] ;
        curr = curr->next ;
    }

    return found ;
}

/* --------------------------------------------------------------------------- */

/*
 * SORR PS4: menu navigation uses one key-down event per physical press.
 * The native DualShock backend exposes D-pad state through keystate, which
 * is level-triggered. Filter only menu-process calls so gameplay movement
 * can continue to use held keys.
 */
static int modkey_is_menu_process( INSTANCE * my )
{
    INSTANCE * current = my;
    int depth;

    for ( depth = 0; current && depth < 16; depth++ )
    {
        if ( current->proc && current->proc->name &&
             ( strcmp( current->proc->name, "SELECCIONADOR" ) == 0 ||
               strcmp( current->proc->name, "CONTROLADOR" ) == 0 ||
               strcmp( current->proc->name, "SCROLL_INTRO" ) == 0 ||
               strcmp( current->proc->name, "MAIN_MENU" ) == 0 ||
               strcmp( current->proc->name, "MENU" ) == 0 ||
               strcmp( current->proc->name, "ROUTE_MAP" ) == 0 ) )
            return 1;

        current = instance_getfather( current );
    }

    return 0;
}

static unsigned char modkey_menu_previous[65536][4];
static INSTANCE * modkey_menu_owner[65536];

static int modkey_direction_slot( int code )
{
    switch ( code )
    {
        case 72: return 0; /* Up */
        case 80: return 1; /* Down */
        case 75: return 2; /* Left */
        case 77: return 3; /* Right */
        default: return -1;
    }
}

static int modkey_key( INSTANCE * my, intptr_t * params )
{
    int code = ( int ) params[0];
    int value = _get_key( code );
    int slot, pid;

    if ( !my || !modkey_is_menu_process( my ) )
        return value;

    slot = modkey_direction_slot( code );
    if ( slot < 0 )
        return value;

    pid = ( int ) LOCDWORD( mod_key, my, PROCESS_ID );
    if ( pid < 0 || pid >= 65536 )
        return value;

    if ( modkey_menu_owner[pid] != my )
    {
        memset( modkey_menu_previous[pid], 0, sizeof( modkey_menu_previous[pid] ) );
        modkey_menu_owner[pid] = my;
    }

    if ( value )
    {
        if ( modkey_menu_previous[pid][slot] )
            return 0;
        modkey_menu_previous[pid][slot] = 1;
        return 1;
    }

    modkey_menu_previous[pid][slot] = 0;
    return 0;
}

/* --------------------------------------------------------------------------- */
/* exports                                                                     */
/* --------------------------------------------------------------------------- */

#include "mod_key_exports.h"

/* --------------------------------------------------------------------------- */
