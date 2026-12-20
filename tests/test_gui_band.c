/*
 * The GUI half of the band lock (README "Usage"): the settings dialog's band
 * combo, built by band_combo_new(), is selectable without the socket options
 * and not selectable with either of them (built with -DLORAHAM_VOICE_868);
 * without the 868 switch it holds 433 only and is never selectable. The talk key held while the settings
 * dialog opens: the transmission has ended by then. The talk key let go and pressed again: one
 * transmission at a time, and no press is lost. The voice source is compiled in with
 * LORAHAM_VOICE_NO_MAIN and GTK; it needs a display, which CI gives it through
 * xvfb-run: `xvfb-run -a ./run_tests.sh gui` (it fails without a display).
 */
#define LORAHAM_VOICE_NO_MAIN
#include "../loraham_voice_v107.c"

static int g_ok = 0, g_fail = 0;

static void expect(const char *name, int cond)
{
    if (cond) {
        g_ok++;
        printf("[ OK ] %s\n", name);
    } else {
        g_fail++;
        printf("[FAIL] %s\n", name);
    }
    fflush(stdout);
}

/* A fresh combo for these arguments: its sensitivity and its active band. */
static void combo_for(int argc, char **argv, int *sensitive, int *active)
{
    g_data_socket_opt = NULL;
    g_conf_socket_opt = NULL;
    if (voice_parse_args(argc, argv) != 0) {
        *sensitive = *active = -1;
        return;
    }
    GtkWidget *c = band_combo_new();
    g_object_ref_sink(c);
    *sensitive = gtk_widget_get_sensitive(c);
    *active = gtk_combo_box_get_active(GTK_COMBO_BOX(c));
    g_object_unref(c);
}

/* While the settings dialog is open: what the transmission sent last, and the talk key; then close the dialog. */
static int g_sock = -1, g_ended, g_key_off;
static gboolean in_dialog(gpointer ud)
{
    unsigned char buf[4096];
    ssize_t r, n = 0;
    (void)ud;
    while ((r = recv(g_sock, buf, sizeof(buf), MSG_DONTWAIT)) > 0)
        n = r;                                    /* a datagram socket: one packet per read */
    g_ended = n == (ssize_t)sizeof(PktEnd_t) && buf[3] == PKT_FIN;
    g_key_off = !ptt_active && !strncmp(gtk_button_get_label(GTK_BUTTON(g_btn_ptt)), "SPRECHEN", 8);
    GList *all = gtk_window_list_toplevels();
    for (GList *i = all; i; i = i->next)
        if (GTK_IS_DIALOG(i->data))
            gtk_dialog_response(GTK_DIALOG(i->data), GTK_RESPONSE_CANCEL);
    g_list_free(all);
    return G_SOURCE_REMOVE;
}

/* The type of the next packet on the stand-in socket; 0: none came within 10 s. */
static int next_packet(void)
{
    unsigned char buf[4096];
    struct timeval limit = { 10, 0 };
    setsockopt(g_sock, SOL_SOCKET, SO_RCVTIMEO, &limit, sizeof(limit));
    return recv(g_sock, buf, sizeof(buf), 0) >= 4 ? buf[3] : 0;
}

/* Let go and pressed again right after the first packet, while the transmission still runs. */
static void pressed_again_at_once(void)
{
    int type, headers = 0, ends = 0;
    gui_ptt_press(NULL, NULL);
    expect("talk key: a transmission starts", next_packet() == PKT_HDR);
    gui_ptt_release(NULL, NULL);
    gui_ptt_press(NULL, NULL);
    while ((type = next_packet()) == PKT_HDR)
        headers++;
    expect("let go and pressed again: the running transmission goes on, no second one beside it",
           type == PKT_VOICE && headers == 0);
    gui_ptt_release(NULL, NULL);
    while ((type = next_packet()) && type != PKT_FIN)
        ;
    expect("let go: it ends", type == PKT_FIN);
    gui_ptt_press(NULL, NULL);                    /* during the pause that follows the closing packet */
    expect("pressed again while it ends: a new transmission follows", next_packet() == PKT_HDR);
    tx_stop_and_wait();
    for (unsigned char buf[4096]; recv(g_sock, buf, sizeof(buf), MSG_DONTWAIT) >= 4; )
        ends += buf[3] == PKT_FIN;
    expect("let go: it ends once", ends == 1);
}

static void settings_while_talking(void)
{
    gui_ptt_press(NULL, NULL);
    expect("talk key, before the settings: a transmission starts", next_packet() == PKT_HDR);
    g_idle_add(in_dialog, NULL);
    gui_config_dialog();
    expect("talk key held, then the settings: the transmission has ended when they show", g_ended);
    expect("the talk key is off and its button says so", g_key_off);
}

int main(int argc, char **argv)
{
    if (!gtk_init_check(&argc, &argv)) {
        printf("[FAIL] gtk_init_check: no display (run it under xvfb-run)\n");
        return 1;
    }
    int sens, act;
    char *a0[] = { "voice", NULL };
    char *a1[] = { "voice", "--data-socket", "/x/lora-t1.sock", NULL };
    char *a2[] = { "voice", "--conf-socket", "/x/loraconf-t1.sock", NULL };
    char *a3[] = { "voice", "--data-socket", "/x/d", "--conf-socket", "/x/c", NULL };

#if VOICE_868
    CFG.active_band = 0;
    combo_for(1, a0, &sens, &act);
    expect("no options: the band combo is selectable", sens == 1);
    expect("no options: it shows the active band (433)", act == 0);
    CFG.active_band = 1;
    combo_for(1, a0, &sens, &act);
    expect("no options, band 868: selectable, shows 868", sens == 1 && act == 1);
#else
    CFG.active_band = 0;
    combo_for(1, a0, &sens, &act);
    expect("without the 868 switch, no options: the band combo is not selectable", sens == 0);
    expect("without the 868 switch: it shows 433", act == 0);
    GtkWidget *c = band_combo_new();
    g_object_ref_sink(c);
    expect("without the 868 switch: the combo holds one entry (433), no 868",
           gtk_tree_model_iter_n_children(gtk_combo_box_get_model(GTK_COMBO_BOX(c)), NULL) == 1);
    g_object_unref(c);
#endif
    CFG.active_band = 0;
    combo_for(3, a1, &sens, &act);
    expect("--data-socket: the band combo is not selectable", sens == 0);
    expect("--data-socket: it still shows the active band", act == 0);
    combo_for(3, a2, &sens, &act);
    expect("--conf-socket: the band combo is not selectable", sens == 0);
    combo_for(5, a3, &sens, &act);
    expect("both options: the band combo is not selectable", sens == 0);

    int sv[2];
    if (socketpair(AF_UNIX, SOCK_DGRAM, 0, sv) || !c2_init(CFG.codec_mode_idx)) {
        expect("the stand-in socket and the encoder", 0);
        return 1;
    }
    data_fd = sv[0];
    g_sock = sv[1];
    tone_test = 1;                                /* no audio device needed */
    g_win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    g_btn_ptt = gtk_button_new();
    pressed_again_at_once();
    settings_while_talking();

    printf("%d OK, %d FAIL\n", g_ok, g_fail);
    return g_fail ? 1 : 0;
}
