/**
 * MagicLantern GuiMainTask override
 * This was previously camera-specific
 **/

/*
 * Copyright (C) 2009 Trammell Hudson <hudson+ml@osresearch.net>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the
 * Free Software Foundation, Inc.,
 * 51 Franklin Street, Fifth Floor,
 * Boston, MA  02110-1301, USA.
 */

#include <gui.h>

#include <dryos.h>
#include <property.h>
#include <bmp.h>
#include <config.h>
#include <consts.h>
#include <lens.h>
#include <config-defines.h>
#include <boot-hack.h>
#include <menu.h>

/**
 * Supported cameras [E] Means it's enabled
 * [E] 1100D: counter_0x0c <-> msg_queue_0x30
 * [E] 600D : counter_0x0c <-> msg_queue_0x30
 * [E] 60D  : counter_0x0c <-> msg_queue_0x30
 * [E] 650D : counter_0x0c <-> msg_queue_0x30
 * [E] EOSM : counter_0x0c <-> msg_queue_0x30
 * [E] 700D : counter_0x0c <-> msg_queue_0x30
 * [E] 100D : counter_0x0c <-> msg_queue_0x30
 * [E] 5D3  : counter_0x0c <-> msg_queue_0x30
 * [E] 6D   : counter_0x0c <-> msg_queue_0x30
 */

/**
 * Easy to support cameras
 * [E] 550D : counter_0x04 <-> msg_queue_0x38
 * [D] 7D   : counter_0x04 <-> msg_queue_0x38
 */

/**
 * Unsupported cameras for now
 * 5D2  : counter_0x04 <-> msg_queue_0x34
 * 50D  : counter_0x04 <-> msg_queue_0x34
 * 500D : counter_0x04 <-> msg_queue_0x34
 */

struct semaphore * gui_sem;

// return 0 if you want to block this event
static int handle_buttons(struct event * event)
{
    ASSERT(event->type == 0)

    if (event->type != 0) return 1; // only handle events with type=0 (buttons)
#ifdef CONFIG_200D2
    extern void stage2_log_fmt(const char *fmt, ...);
    int r_start = handle_common_events_startup(event);
    extern int ml_started;
    if (event->param != GMT_OLC_INFO_CHANGED)
    {
        extern int gui_state;
        extern int dofpreview;
        extern int gui_menu_shown(void);
        stage2_log_fmt("[CP2-BTN] param=0x%x obj=0x%x arg=0x%x start=%d ml=%d gs=%d dof=%d menu=%d\n",
            (unsigned)event->param, (unsigned)event->obj, (unsigned)event->arg,
            r_start, ml_started, gui_state, dofpreview, gui_menu_shown());
    }
    if (r_start == 0) return 0;
    if (!ml_started) return 1;

    int r_feat = handle_common_events_by_feature(event);
    if (event->param != GMT_OLC_INFO_CHANGED)
    {
        extern int gui_menu_shown(void);
        stage2_log_fmt("[CP2-BTN] param=0x%x feat=%d menu_after=%d\n",
            (unsigned)event->param, r_feat, gui_menu_shown());
    }
    if (r_feat == 0) return 0;

    return 1;
#else
    if (handle_common_events_startup(event) == 0) return 0;
    extern int ml_started;
    if (!ml_started) return 1;

// SJE Want to log button presses?  Uncomment the following line
//    DryosDebugMsg(0,15,"event: %08x", event->param);
    if (handle_common_events_by_feature(event) == 0) return 0;

    return 1;
#endif
}

/** TODO: rename stuff in this structure, don't use camera names maybe?
 * Other possibility, move in-structure offset to platform dir and define
 * per camera. */
struct gui_main_struct {
  void *          obj;                     // off_0x00;
  uint32_t        counter_550d;
  uint32_t        off_0x08;
  uint32_t        counter;                 // off_0x0c;
  uint32_t        off_0x10;
  uint32_t        off_0x14;
  struct msg_queue *    msg_queue_m50;     // off_0x18;
  struct msg_queue *    msg_queue_eosr;    // off_0x1C;
  uint32_t        off_0x20;
  uint32_t        off_0x24;
  uint32_t        off_0x28;
  uint32_t        off_0x2c;
  struct msg_queue *    msg_queue;         // off_0x30;
  struct msg_queue *    off_0x34;          // off_0x34;
  struct msg_queue *    msg_queue_550d;    // off_0x38;
  uint32_t        off_0x3c;
};

extern struct gui_main_struct gui_main_struct;

void ml_gui_main_task()
{
    struct event * event = NULL;
    int index = 0;
    void* funcs[GMT_NFUNCS];
    memcpy(funcs, (void*)GMT_FUNCTABLE, 4*GMT_NFUNCS);

#ifdef CONFIG_200D2
    extern void stage2_log(const char *msg);
    stage2_log("[CP2] ml_gui_main_task entry\n");
#endif

    gui_init_end(); // no params?

    while(1)
    {
#ifdef CONFIG_200D2
        static int cp2_wait_logged = 0;
        if (!cp2_wait_logged)
        {
            cp2_wait_logged = 1;
            stage2_log("[CP2] before msg_queue_receive\n");
        }
#endif
        #if defined(CONFIG_550D) || defined(CONFIG_7D)
        msg_queue_receive(gui_main_struct.msg_queue_550d, &event, 0);
        gui_main_struct.counter_550d--;
        #elif defined(CONFIG_R) || defined(CONFIG_RP) || defined(CONFIG_850D) || defined (CONFIG_R5) || defined(CONFIG_SX70) || defined(CONFIG_M6II) || defined(CONFIG_200D2)
        msg_queue_receive(gui_main_struct.msg_queue_eosr, &event, 0);
        gui_main_struct.counter_550d--;
        #elif defined(CONFIG_M50) || defined(CONFIG_SX740)
        msg_queue_receive(gui_main_struct.msg_queue_m50, &event, 0);
        gui_main_struct.counter_550d--;
        #else
        msg_queue_receive(gui_main_struct.msg_queue, &event, 0);
        gui_main_struct.counter--;
        #endif

        if (event == NULL) {
            continue;
        }

        index = event->type;

#ifdef CONFIG_200D2
        {
            extern void stage2_log_fmt(const char *fmt, ...);
            static int cp2_ev_count = 0;
            int is_noise = (event->type == 0 && event->param == GMT_OLC_INFO_CHANGED);
            if (!is_noise && (cp2_ev_count < 60 || event->param == BGMT_TRASH))
            {
                if (cp2_ev_count < 60)
                {
                    cp2_ev_count++;
                }
                stage2_log_fmt("[CP2-EV] type=0x%x param=0x%x obj=0x%x arg=0x%x magic_off=%d\n",
                    (unsigned)event->type, (unsigned)event->param,
                    (unsigned)event->obj, (unsigned)event->arg, magic_is_off());
            }
        }
#endif

        if (!magic_is_off())
        {

            if (event->type == 0)
            {
                if (handle_buttons(event) == 0) { // ML button/event handler
                    continue;
                }
            }
            else
            {
                if (handle_other_events(event) == 0) {
                    continue;
                }
            }
        }

        if (IS_FAKE(event)) {
           event->arg = 0;      /* do not pass the "fake" flag to Canon code */
        }

        if (event->type == 0 && event->param < 0) {
            continue;           /* do not pass internal ML events to Canon code */
        }

        if ((index >= GMT_NFUNCS) || (index < 0)) {
            continue;
        }

        void(*f)(struct event *) = funcs[index];
        if (f != NULL)
        {
#ifdef CONFIG_200D2
            static int cp2_disp_logged = 0;
            if (cp2_disp_logged < 3)
            {
                cp2_disp_logged++;
                stage2_log("[CP2] before GMT_FUNCTABLE dispatch\n");
            }
#endif
            f(event);
        }
    }
}

TASK_OVERRIDE( gui_main_task, ml_gui_main_task);
