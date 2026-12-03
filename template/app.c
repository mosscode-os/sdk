/*
 * @NAME@: a new Mosscode app (made with tools/new-app.sh of the SDK).
 * Shows a heading, a count and a button; texts come from assets/strings.txt.
 */
#include "mosscode.h"

static mc_ui_id_t s_count_text, s_button;
static uint32_t s_count;

static void show(void)
{
    char num[12], text[64], line[64];
    mc_text_n("taps", s_count, text, sizeof(text)); /* "1 tap", "2 taps" in the active language */
    mc_text_fmt(line, sizeof(line), text, mc_itoa((int32_t)s_count, num));
    mc_ui_set_text(s_count_text, line);
}

MC_APP_MAIN
{
    mc_err_t err = mc_ui_add(MC_UI_ROOT, MC_UI_HEADING, mc_tr("title"), 0);
    if (err != MC_OK) {
        return err == MC_ERR_NOT_SUPPORTED ? MC_OK : err; /* no display: nothing to do */
    }
    mc_ui_add(MC_UI_ROOT, MC_UI_TEXT, "", &s_count_text);
    mc_ui_add(MC_UI_ROOT, MC_UI_BUTTON, mc_tr("tap"), &s_button);
    show();

    for (;;) {
        mc_ui_event_t ev;
        if (mc_ui_next_event(&ev, MC_UI_WAIT_FOREVER) != MC_OK || ev.kind == MC_UI_EV_QUIT) {
            return MC_OK;
        }
        if (ev.kind == MC_UI_EV_CLICK && ev.id == s_button) {
            s_count++;
            show();
        }
    }
}
