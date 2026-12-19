/*
 * The default build, without -DLORAHAM_VOICE_868 (README "868 MHz band"): the
 * app runs on 433 MHz only. The voice source is compiled in with
 * LORAHAM_VOICE_NO_MAIN and -DNO_GTK, so it needs no display, terminal or audio:
 *   - a loraham_voice.conf with active_band=1 and 868_* keys loads as band 433,
 *     the 868 parameter set untouched (its compiled-in defaults);
 *   - the band is fixed: the toggle (cfg_cycle field 1) does nothing, the field
 *     reads "433 MHz (fest)", and the settings end with the 433 rows (15 fields);
 *   - without socket options the 433 default sockets are taken, and against a
 *     listening CONF socket apply_lora_params() sends the 433 set;
 *   - a save writes active_band=0 and the 433_* keys, and no 868_* key.
 */
#define LORAHAM_VOICE_NO_MAIN
#ifndef NO_GTK
#define NO_GTK
#endif
#ifdef LORAHAM_VOICE_868
#error "this test is the build without the 868 switch"
#endif
#include "../loraham_voice_v107.c"

#include <poll.h>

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

static int listen_at(const char *path)
{
    struct sockaddr_un a;
    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd < 0)
        return -1;
    memset(&a, 0, sizeof(a));
    a.sun_family = AF_UNIX;
    strncpy(a.sun_path, path, sizeof(a.sun_path) - 1);
    unlink(path);
    if (bind(fd, (struct sockaddr *)&a, sizeof(a)) != 0 || listen(fd, 4) != 0) {
        close(fd);
        unlink(path);
        return -1;
    }
    return fd;
}

/* Accept one client within 2 s and wait (2 s) for its bytes; -1 if none connected. */
static int accept_read(int lfd, char *buf, size_t n)
{
    struct pollfd pl = { lfd, POLLIN, 0 };
    buf[0] = '\0';
    if (poll(&pl, 1, 2000) != 1)
        return -1;
    int c = accept(lfd, NULL, NULL);
    if (c < 0)
        return -1;
    struct pollfd p = { c, POLLIN, 0 };
    (void)poll(&p, 1, 2000);
    ssize_t r = recv(c, buf, n - 1, MSG_DONTWAIT);
    buf[r > 0 ? r : 0] = '\0';
    close(c);
    return 0;
}

int main(void)
{
    char tmpl[] = "/tmp/loraham-voice-868off.XXXXXX";
    char path[160], other[160], buf[300], line[128];
    if (!mkdtemp(tmpl))
        return 1;

    /* Load: a file written for 868. */
    snprintf(conf_path, sizeof(conf_path), "%s/loraham_voice.conf", tmpl);
    FILE *f = fopen(conf_path, "w");
    if (!f)
        return 1;
    fputs("active_band=1\n868_freq=869.900\n868_sf=9\n433_freq=433.500\n", f);
    fclose(f);
    config_load();
    expect("active_band=1 in the file loads as 433 (0)", CFG.active_band == 0);
    expect("the 868 keys are not read (868 freq keeps its default)", fabs(CFG.lora868.freq - 869.525) < 1e-9 &&
                                                                     CFG.lora868.sf == 11);
    expect("the 433 keys are read", fabs(CFG.lora433.freq - 433.500) < 1e-9);

    /* The band is fixed, with no socket option. */
    char *a0[] = { "voice", NULL };
    expect("no arguments parse", voice_parse_args(1, a0) == 0);
    expect("no options: the band is fixed", band_fixed());
    CFG.active_band = 0;
    cfg_cycle(1);
    expect("the toggle does nothing", CFG.active_band == 0);
    cfg_get_val(1, buf, sizeof(buf));
    expect("the field reads 433 MHz (fest)", strcmp(buf, "433 MHz (fest)") == 0);
    expect("the settings end with the 433 rows", N_CFG_FIELDS == 15);

    /* The 433 sockets, and the 433 set on the CONF socket. */
    expect("no options: the 433 data default",
           strcmp(data_sock_path(), "/run/loraham/lora433.sock") == 0);
    expect("no options: the 433 CONF default",
           strcmp(conf_sock_path(), "/run/loraham/loraconf433.sock") == 0);
    snprintf(path, sizeof(path), "%s/lora-t1.sock", tmpl);
    snprintf(other, sizeof(other), "%s/loraconf-t1.sock", tmpl);
    int ld = listen_at(path), lc = listen_at(other);
    expect("test listeners up", ld >= 0 && lc >= 0);
    g_data_socket_opt = path;
    g_conf_socket_opt = other;
    expect("sockets_connect() connects both", sockets_connect() == 1);
    expect("the data connection arrives", accept_read(ld, buf, sizeof(buf)) == 0);
    apply_lora_params();
    expect("apply_lora_params() sends the 433 set",
           accept_read(lc, buf, sizeof(buf)) == 0 && strncmp(buf, "SET FREQ=433.500 ", 17) == 0);
    close(data_fd);
    close(conf_fd);
    data_fd = conf_fd = -1;
    close(ld);
    close(lc);
    unlink(path);
    unlink(other);

    /* Save: no 868 key. */
    config_save();
    int has868 = 0, band0 = 0, has433 = 0;
    f = fopen(conf_path, "r");
    while (f && fgets(line, sizeof(line), f)) {
        has868 |= strncmp(line, "868_", 4) == 0;
        band0 |= strcmp(line, "active_band=0\n") == 0;
        has433 |= strncmp(line, "433_freq=433.500", 16) == 0;
    }
    if (f)
        fclose(f);
    expect("the save writes active_band=0", band0);
    expect("the save writes the 433 keys", has433);
    expect("the save writes no 868_ key", !has868);
    unlink(conf_path);

    /* The help of this build. */
    char help[2048] = "";
    FILE *hf = fmemopen(help, sizeof(help), "w");
    if (hf) {
        voice_usage(hf);
        fclose(hf);
    }
    expect("the help names the 433 sockets and no 868", strstr(help, "(default: /run/loraham/lora433.sock)") &&
                                                        strstr(help, "(default: /run/loraham/loraconf433.sock)") &&
                                                        !strstr(help, "868"));

    expect("the temporary directory removed (nothing left in it)", rmdir(tmpl) == 0);
    printf("%d OK, %d FAIL\n", g_ok, g_fail);
    return g_fail ? 1 : 0;
}
