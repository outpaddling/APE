/*
    Copyright (c) 1993-Present, Jason W. Bacon, Acadix Software Systems
    All rights reserved.

    Redistribution and use in source and binary forms, with or without
    modification, are permitted provided that the following conditions are
    met:

    Redistributions of source code must retain the above copyright notice,
    this list of conditions and the following disclaimer. Redistributions
    in binary form must reproduce the above copyright notice, this list of
    conditions and the following disclaimer in the documentation and/or
    other materials provided with the distribution. 

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
    IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
    TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
    PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
    OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
    SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
    LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
    DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
    THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
    (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
    OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE. 
*/

#include <string.h>
#include <stdlib.h>
#include <stdarg.h>
#include <ctype.h>
#include <twintk.h>
#include <xtend/string.h>
#include "edit.h"
#include "protos.h"

extern tw_term_t  *Terminal;

/***************************************************************
 * Print a message in the Swin window, blanking out a specified
 * number of columns first.
 ***************************************************************/

void    sprintw(int start_col, int field_len, char *format,...)

{
    extern tw_win_t    *Swin;
    int     c, len;
    char    string[1024] = "";
    va_list arg_ptr;

    va_start(arg_ptr, format);

    vsnprintf(string, 1024, format, arg_ptr);
    
    if ( Swin == NULL )
    {
	fprintf(stderr,"%s\n",string);
	return;
    }
    
    if ((len = strlen(string)) > field_len)
    {
	len = field_len;
	string[field_len] = '\0';
    }

    /* Print message */
    tw_wmove_to(Swin, 0, start_col);
    tw_wputs(Swin, string);

    /* Clear to end of field */
    for (c = len; c < field_len; ++c)
	tw_wputc(Swin, ' ');
    tw_wmove_to(Swin,0,start_col+len);
    va_end(arg_ptr);
}


void 
stat_mesg (char *mesg)

{
    sprintw(2,TW_PST_LEN,mesg);
}


/**********************************************
 * Create global windows for edit status, etc.
 **********************************************/

void 
global_wins (opt_t *options)

{
    extern tw_win_t    *Swin, *Bar_win;
    extern tw_term_t   *Terminal;

    /* Set up menu bar on top of screen */
    Bar_win = tw_wnew_win(Terminal, 1, TW_TCOLS(Terminal), 0, 0,
	TW_IMAGE_NO_AUTO_SCROLL|NOCOLOR(options)|NOACS(options));
    draw_menu_bar(options);

    /* Set up status bar at bottom of screen */
    Swin = tw_wnew_win(Terminal, 1, TW_TCOLS(Terminal)-1, TW_TLINES(Terminal) - 1, 0,
	TW_IMAGE_NO_AUTO_SCROLL|NOCOLOR(options)|NOACS(options));
    draw_status_bar(options);
}


void 
draw_menu_bar (opt_t *options)

{
    char    menu_bar[256];
    extern tw_win_t    *Bar_win;
    
    tw_clear_image(&Bar_win->image);
    snprintf(menu_bar, 256, "  .File  .Edit  .Search  .Build  .Options  .Custom  %*s  .Help       ",
	TW_WCOLS(Bar_win)-59," ");
    tw_imove_to(&Bar_win->image,0,0);
    tw_whigh_print(Bar_win,options->bar_fg,options->bar_bg,
	options->bar_hl_fg,options->bar_hl_bg,menu_bar);
    TW_WREDRAW_WIN(Bar_win);   /* Should be able to use TW_WRESTORE_WIN */
}


/***************************************************************************
 *  Description:
 *  
 *  Arguments:
 *
 *  Returns:
 *
 *  History: 
 *  Date        Name        Modification
 *
 *  Bugs:
 *      Should take file_t argument so it can draw the correct edit
 *      mode and row, col instead of just printing <insert>
 ***************************************************************************/

void    draw_status_bar(opt_t *options)

{
    extern tw_term_t   *Terminal;
    extern tw_win_t    *Swin;

    if ( TW_TCOLOR_TERM(Terminal) && !MONO_MODE(options) )
    {
	tw_wset_foreground(Swin,options->status_fg);
	tw_wset_background(Swin,options->status_bg);
    }
    else if ( TW_THAS_REVERSE_MODE(Terminal) )
	TW_WSET_MODES(Swin, TW_MODE_REVERSE);
    else
	TW_WSET_MODES(Swin, TW_MODE_HIGHLIGHT);
	
    sprintw(2, TW_WCOLS(Swin), BAR_HELP);
    sprintw(TW_WCOLS(Swin)-22,8,"<insert>");
    tw_tmove_to(Terminal,TW_TLINES(Terminal)-1,TW_TCOLS(Terminal)-2);
    tw_tinsert_ch(Terminal,' ');
}


tw_win_t    *panel_win(int rows, int cols,
		    int start_row, int start_col, opt_t *options)

{
    extern tw_term_t   *Terminal;
    tw_win_t   *win;
    
    win = tw_wnew_win(Terminal, rows, cols,
	    start_row, start_col,
	    TW_IMAGE_NO_AUTO_SCROLL | TW_IMAGE_SHADOW | NOACS(options) | NOCOLOR(options));
    tw_wshadow(win);
    set_popup_color(win, options);
    TW_WSET_BORDER(win, options->border);
    tw_wdraw_border(win);
    TW_WRESTORE_WIN(win);
    return win;
}


tw_win_t   *centered_panel_win(int rows, int cols, opt_t *options)

{
    return panel_win(rows, cols, TW_WCENTER_WIN, TW_WCENTER_WIN, options);
}


int     panel_get_string(file_t *file, opt_t *options,
	    size_t len, const char *prompt, const char *help,
	    tw_wstr_t string_type, char *string)

{
    int     status;
    tw_win_t   *win = NULL;
    tw_panel_t panel = TW_PPANEL_INIT;

    /* Set up input window */
    win = centered_panel_win(7, 65, options);
    tw_pinit_string(&panel, 2, 3, len, 40, string_type,
		(char *)prompt, (char *)help, string);

    status = tw_pinput_panel(win, &panel, TW_WLINES(win) - 3);
    tw_wdel_win(&win);
    
    TW_WRESTORE_WIN(file->window);
    
    return status;
}

