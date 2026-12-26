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
#include <ctype.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <twintk.h>
#include <xtend/proc.h>
//#include <xtend/file.h>
#include "edit.h"
#include "protos.h"


void 
load_keymap (twt_term_t *terminal)

{
    char    *term_type;
    
    /* Pop-down menu esc sequences */
    twt_addseq(terminal, "\033f", FILE_TWC_MENU);
    twt_addseq(terminal, "\033e", EDIT_TWC_MENU);
    twt_addseq(terminal, "\033s", SEARCH_TWC_MENU);
    twt_addseq(terminal, "\033b", BUILD_TWC_MENU);
    twt_addseq(terminal, "\033o", OPTIONS_TWC_MENU);
    twt_addseq(terminal, "\033c", CUSTOM_TWC_MENU);
    twt_addseq(terminal, "\033h", HELP_TWC_MENU);
    twt_addseq(terminal, "\033k", RESUME_SEARCH);
    
    /* Pop down menus with ALT keys */
    twt_addseq(terminal, "\346", FILE_TWC_MENU);
    twt_addseq(terminal, "\345", EDIT_TWC_MENU);
    twt_addseq(terminal, "\363", SEARCH_TWC_MENU);
    twt_addseq(terminal, "\342", BUILD_TWC_MENU);
    twt_addseq(terminal, "\357", OPTIONS_TWC_MENU);
    twt_addseq(terminal, "\343", CUSTOM_TWC_MENU);
    twt_addseq(terminal, "\350", HELP_TWC_MENU);

    /* Various Esc followed by other keys */
    twt_addseq(terminal, "\033a", PAGE_TOP);
    /*twt_addseq(terminal, "\033g", GOTO_LINE);*/
    twt_addseq(terminal, "\033i", COMPILE_PROG);
    twt_addseq(terminal, "\033l", LAST_LINE);
    twt_addseq(terminal, "\033m", MARK_AREA);
    twt_addseq(terminal, "\033n", NEXT_ERROR);
    twt_addseq(terminal, "\033r", RUN_PROG);
    twt_addseq(terminal, "\033w", UPLOAD_PROG);
    twt_addseq(terminal, "\033p", PASTE_AREA);
    twt_addseq(terminal, "\033t", FIRST_LINE);
    twt_addseq(terminal, "\033u", UNDO);
    twt_addseq(terminal, "\033y", SYNTAX_CHECK);
    twt_addseq(terminal, "\033x", BUILD_PROG);
    twt_addseq(terminal, "\033\033", SAVE_FILE);
    twt_addseq(terminal, "\033/", QUICK_FIND);
    twt_addseq(terminal, "\033\r", INVOKE_MACRO);
    twt_addseq(terminal, "\033?", TWT_KEY_HELP);
    twt_addseq(terminal, "\033j", JOIN_LINES);
    twt_addseq(terminal, "\0331", MARK_COL1);
    
    term_type = getenv("TERM");
    if (term_type == NULL)
    {
        fprintf(stderr, "Terminal not defined in environment.\n");
        exit(1);
    }
}


/*
 * Process command line arguments
 */
 
int 
do_args (int argc, char *argv[], file_t files[], opt_t *options)

{
    extern int  errno;
    int     aw = NO_FILES, arg, a;
    char    startup_dir[APE_PATH_MAX + 1],
            *buttons[2] = OK_BUTTON;

    if (argc > 1)
    {
        if ( getcwd(startup_dir, APE_PATH_MAX) == NULL )
        {
            popup_mesg(strerror(errno),buttons,options);
        }
        for (arg = MIN(argc - 1, options->max_files); arg > 0; --arg)
        {
            if (*argv[arg] != '-')
            {
                chdir(startup_dir);     /* Open file may do a chdir() */
                if ((a = open_file(files, argv[arg], options, OPEN_FLAG_NORMAL)) != CANT_OPEN)
                    aw = a;
            }
        }
        if (aw == NO_FILES)
            aw = open_file(files, "untitled", options, OPEN_FLAG_NORMAL);
    }
    else
        aw = open_file(files, "untitled", options, OPEN_FLAG_NORMAL);
    return aw;
}


/* 
 * Check for a makefile and offer to set up the project
 */
 
int 
check_makefile (proj_t *project, char *makefile, file_t *file, opt_t *options)

{
    struct stat st;
    /* Need msg2 static sized array so message can be modified */
    /* Constant initializers to pointers are in read-only segment */
    char        msg[100],
                *buttons[3] = YES_NO_BUTTONS;
    int         retcode = 0;
    
    snprintf(msg, 99, "Use \"%s?\"", makefile);
    if ( stat(makefile,&st) == 0 )
    {
        msg[5] = *makefile;
        if ( tolower(popup_mesg(msg,buttons,options)) == 'y' )
        {
            init_makefile(project,makefile,file,options);
            retcode = 1;
        }
    }
    else
        retcode = -1;   /* File does not exist */
    TWW_RESTORE_WIN(file->window);
    return retcode;
}


/*
 * See if APE is running on the proper host
 */
 
void 
check_hostname (void)

{
    static char legal_host[APE_PATH_MAX + 1] = "Change this";
    char    this_host[APE_PATH_MAX + 1];

    gethostname(this_host, APE_PATH_MAX);
    if (strcmp(this_host, legal_host) != 0)
    {
        fprintf(stderr, "Warning: APE is not legally installed on %s.\n",
                this_host);
        fputs("Please review the license agreement.\n", stderr);
        fputs("Press return to continue...\n", stderr);
        getchar();
    }
}


void 
check_args (char *argv[])

{
    char    **p;
    
    for (p=argv; *p != NULL; ++p)
    {
        if ( **p == '-' )
        {
            switch(*(*p+1))
            {
                case    'h':
                default:
                    xt_va_usage("%s [-h[elp]] [filespec]\n",*argv);
                    break;
            }
        }
    }
}


int 
init_xterm (void)

{
    char    *display_name, *window_str, home[APE_PATH_MAX+1],
            xdefaults[APE_PATH_MAX+13];
    struct stat st;
    
    /* Set up .Xdefaults if it doesn't exist */
    xt_get_home_dir(home,APE_PATH_MAX);
    snprintf(xdefaults,APE_PATH_MAX + 12,"%s/.Xdefaults",home);
    if ( stat(xdefaults,&st) == -1 )
        if ( xt_spawnlp(P_WAIT,P_NOECHO,NULL,NULL,NULL,"xapedefaults",NULL) != 0 )
        {
            fprintf(stderr,
                "Installation problem: Unable to run \"xapedefaults\".\nPress return to continue...\n");
            fflush(stderr);
            getchar();
        }
        
    /* See if we're in the X11 env */
    if ( (display_name=getenv("DISPLAY")) == NULL )
        return -1;
    
    /* Get Window ID from env set by xterm */
    if ( (window_str = getenv("WINDOWID")) == NULL )
        return -1;
    else
        return strtol(window_str,NULL,10);
}


void 
register_signal_handlers (void)

{
    /* Request notification when background jobs end */
#ifdef SCO_SV
    sigset(SIGALRM, SIG_IGN);
    /*sigset(SIGCHLD, (sig_t)notify);*/
    sigset(SIGWINCH, (sig_t)win_resize);
    sigset(SIGINT, SIG_IGN);    /* Protect editor when running child */
    sigset(SIGTERM, (sig_t)kamakaze);
    signal(SIGQUIT, SIG_IGN);
#else
    signal(SIGALRM, SIG_IGN);
    /*signal(SIGCHLD, (sig_t)notify);*/
    signal(SIGWINCH, (sig_t)win_resize);
    signal(SIGINT, SIG_IGN);    /* Protect editor when running child */
    signal(SIGTERM, (sig_t)kamakaze);
    signal(SIGQUIT, SIG_IGN);
#endif
}


void 
setup_terminal (void)

{
    extern twt_term_t   *Terminal;
    
    if ((Terminal = twt_init_term(stdin, stdout, stderr,
                              NULL, TWT_MOUSE_ON)) == NULL)
    {
        fprintf(stderr, "APE: Cannot use \"%s\" terminal.\n",
                Terminal->term_type);
        exit(1);
    }
    if ((TWT_LINES(Terminal) < 24) || (TWT_COLS(Terminal) < 80))
    {
        fprintf(stderr, "APE: Sorry, terminal must have at least 24 lines and 80 columns.\n");
        exit(1);
    }

    /* Set terminal screen attributes */
    if ( Terminal->ena_acs != NULL )
        twt_raw_print(Terminal,Terminal->ena_acs);
    twt_set_modes(Terminal, TWC_MODE_NORMAL);
    twt_set_foreground(Terminal, TWC_WHITE);
    twt_set_background(Terminal, TWC_BLACK);
    twt_clear_screen(Terminal);
    TWT_CURSOR_NORMAL(Terminal);

#if 0
    /* Initialize xterm mouse if possible */
    if ( (Terminal->windowid = init_xterm()) != -1 )
    {
        define_cursor(XC_left_ptr);
    }
#endif
    TWT_FLUSH_OUT(Terminal);
}


#if 0
void 
define_cursor (int cursor_font)

{
    char    font[10];
    
    snprintf(font,9,"%d",cursor_font);
    
    /* Change mouse cursor appearance */
    xt_spawnlp(P_WAIT,P_NOECHO,NULL,NULL,NULL,"defcursor",font,NULL);
}
#endif


void 
init_compiler_lines (file_t files[], opt_t *options)

{
    size_t  c, f;
    
    for (f=0; f<options->max_files; ++f)
        if ( files[f].window != NULL )
            for (c=0; c<files[f].total_lines; ++c)
                files[f].line[c].compiler_line = c+1;
}


void    proj_init(proj_t *project)

{
    long    cpus;
    
    project->make_directory[0] = '\0';
    project->make_cmd[0] = '\0';
    project->makefile[0] = '\0';
    project->executable[0] = '\0';
    project->run_prefix[0] = '\0';
    project->run_cmd[0] = '\0';
    if ( (cpus = sysconf(_SC_NPROCESSORS_ONLN)) > 0 )
        snprintf(project->make_args, OPTION_LEN + 1, "-j %ld", cpus);
    else
        project->make_args[0] = '\0';
    project->run_args[0] = '\0';
    //project->make_var_names = NULL;
    //project->make_var_values = NULL;
    //project->make_targets = NULL;
    project->make_vars = 0;
}
