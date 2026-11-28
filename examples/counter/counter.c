/*
 * Counter: the first Mosscode WebAssembly app. Counts with two buttons,
 * stores the count in its own store and sends a notification every 10.
 */
#include "mosscode.h"

static mc_ui_id_t s_number, s_plus, s_minus, s_reset;
static int32_t s_count;

static void show(void)
{
    char buf[12];
    mc_ui_set_text(s_number, mc_itoa(s_count, buf));
}

static void store(void)
{
    mc_kv_set("count", &s_count, sizeof(s_count));
    if (s_count != 0 && s_count % 10 == 0) {
        char msg[48] = "Zählerstand ";
        char num[12];
        mc_strlcat(msg, mc_itoa(s_count, num), sizeof(msg));
        mc_strlcat(msg, " erreicht", sizeof(msg));
        mc_notify(msg);
    }
}

MC_APP_MAIN
{
    if (mc_kv_get("count", &s_count, sizeof(s_count)) != (int32_t)sizeof(s_count)) {
        s_count = 0;
    }

    mc_err_t err = mc_ui_add(MC_UI_ROOT, MC_UI_HEADING, "Zähler", 0);
    if (err != MC_OK) {
        return err == MC_ERR_NOT_SUPPORTED ? MC_OK : err;
    }
    mc_ui_add(MC_UI_ROOT, MC_UI_TEXT, "Läuft als WebAssembly in der Sandbox.", 0);
    mc_ui_add(MC_UI_ROOT, MC_UI_BIG, "", &s_number);
    mc_ui_add(MC_UI_ROOT, MC_UI_BUTTON, "+1", &s_plus);
    mc_ui_add(MC_UI_ROOT, MC_UI_BUTTON, "−1", &s_minus);
    mc_ui_add(MC_UI_ROOT, MC_UI_BUTTON, "Zurücksetzen", &s_reset);
    show();
    mc_log("Zähler gestartet");

    for (;;) {
        mc_ui_event_t ev;
        if (mc_ui_next_event(&ev, MC_UI_WAIT_FOREVER) != MC_OK || ev.kind == MC_UI_EV_QUIT) {
            return MC_OK;
        }
        if (ev.kind != MC_UI_EV_CLICK) {
            continue;
        }
        if (ev.id == s_plus) {
            s_count++;
        } else if (ev.id == s_minus) {
            s_count--;
        } else if (ev.id == s_reset) {
            s_count = 0;
        }
        show();
        store();
    }
}
