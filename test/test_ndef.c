/* Host test of lib/mosscode_ndef.c (tools/test.sh). The same cases as the OS
 * library mc_ndef, plus the vCard helpers. */
#include <stdio.h>
#include <string.h>

#include "mosscode_ndef.h"

static int s_failed;

#define CHECK(c)                                                                                                       \
    do {                                                                                                               \
        if (!(c)) {                                                                                                    \
            printf("%s:%d: %s\n", __FILE__, __LINE__, #c);                                                             \
            s_failed++;                                                                                                \
        }                                                                                                              \
    } while (0)
#define CHECK_EQ(a, b) CHECK((long long)(a) == (long long)(b))
#define CHECK_STR(a, b) CHECK(strcmp((a), (b)) == 0)

int main(void)
{
    uint8_t msg[600];
    mc_ndef_writer_t w;
    mc_ndef_writer_init(&w, msg, sizeof(msg));
    CHECK_EQ(mc_ndef_add_text(&w, "de", "Hallo Moos"), MC_OK);
    CHECK_EQ(mc_ndef_add_uri(&w, "https://www.example.org/moos"), MC_OK);
    CHECK_EQ(mc_ndef_add_vcard(&w, "Flechte", "+49 30 1234", NULL), MC_OK);
    /* first record: MB, SR, well-known "T"; the last one ends the message */
    CHECK_EQ(msg[0], 0x91);
    CHECK_EQ(mc_ndef_count(msg, w.len), 3);

    size_t pos = 0;
    mc_ndef_record_t r;
    char lang[8], text[64];
    CHECK_EQ(mc_ndef_next(msg, w.len, &pos, &r), MC_OK);
    CHECK_EQ(mc_ndef_kind(&r), MC_NDEF_TEXT);
    CHECK_EQ(mc_ndef_text(&r, lang, sizeof(lang), text, sizeof(text)), MC_OK);
    CHECK_STR(lang, "de");
    CHECK_STR(text, "Hallo Moos");
    CHECK_EQ(mc_ndef_next(msg, w.len, &pos, &r), MC_OK);
    CHECK_EQ(mc_ndef_kind(&r), MC_NDEF_URI);
    CHECK_EQ(r.payload[0], 0x02); /* "https://www." as a code */
    CHECK_EQ(mc_ndef_uri(&r, text, sizeof(text)), MC_OK);
    CHECK_STR(text, "https://www.example.org/moos");
    CHECK_EQ(mc_ndef_next(msg, w.len, &pos, &r), MC_OK);
    CHECK_EQ(mc_ndef_kind(&r), MC_NDEF_VCARD);
    const char card[] = "BEGIN:VCARD\r\nVERSION:3.0\r\nFN:Flechte\r\nTEL:+49 30 1234\r\nEND:VCARD\r\n";
    CHECK_EQ(r.payload_len, sizeof(card) - 1);
    CHECK(memcmp(r.payload, card, sizeof(card) - 1) == 0);
    CHECK_EQ(mc_ndef_vcard_get(&r, "FN", text, sizeof(text)), MC_OK);
    CHECK_STR(text, "Flechte");
    CHECK_EQ(mc_ndef_vcard_get(&r, "tel", text, sizeof(text)), MC_OK);
    CHECK_STR(text, "+49 30 1234");
    CHECK_EQ(mc_ndef_vcard_get(&r, "EMAIL", text, sizeof(text)), MC_ERR_NOT_FOUND);
    CHECK_EQ(msg[w.last] & 0x40, 0x40); /* ME on the last record only */
    CHECK_EQ(msg[0] & 0x40, 0);
    CHECK_EQ(mc_ndef_next(msg, w.len, &pos, &r), MC_ERR_NOT_FOUND);

    /* a vCard from elsewhere: parameters, lower case, LF only */
    mc_ndef_writer_init(&w, msg, sizeof(msg));
    const char other[] = "BEGIN:VCARD\nversion:2.1\nfn:Moos\nTEL;TYPE=cell:0171 5\nEMAIL;type=work:m@example.org \nEND:VCARD";
    CHECK_EQ(mc_ndef_add_mime(&w, "Text/X-VCard", other, sizeof(other) - 1), MC_OK);
    pos = 0;
    CHECK_EQ(mc_ndef_next(msg, w.len, &pos, &r), MC_OK);
    CHECK_EQ(mc_ndef_kind(&r), MC_NDEF_VCARD);
    CHECK_EQ(mc_ndef_vcard_get(&r, "FN", text, sizeof(text)), MC_OK);
    CHECK_STR(text, "Moos");
    CHECK_EQ(mc_ndef_vcard_get(&r, "TEL", text, sizeof(text)), MC_OK);
    CHECK_STR(text, "0171 5");
    CHECK_EQ(mc_ndef_vcard_get(&r, "EMAIL", text, sizeof(text)), MC_OK);
    CHECK_STR(text, "m@example.org");
    CHECK_EQ(mc_ndef_vcard_get(&r, "TE", text, sizeof(text)), MC_ERR_NOT_FOUND);
    mc_ndef_writer_init(&w, msg, sizeof(msg));
    CHECK_EQ(mc_ndef_add_vcard(&w, "Zwei\nZeilen", NULL, NULL), MC_ERR_INVALID_ARG);
    CHECK_EQ(w.len, 0);

    /* cut texts stay whole characters */
    char small[6];
    pos = 0;
    mc_ndef_writer_init(&w, msg, sizeof(msg));
    mc_ndef_add_text(&w, "de", "Grün");
    mc_ndef_next(msg, w.len, &pos, &r);
    CHECK_EQ(mc_ndef_text(&r, NULL, 0, small, 4), MC_ERR_BUF_TOO_SMALL);
    CHECK_STR(small, "Gr");

    /* a long payload uses the 4-byte length */
    static char big[300];
    memset(big, 'm', sizeof(big) - 1);
    mc_ndef_writer_init(&w, msg, sizeof(msg));
    CHECK_EQ(mc_ndef_add_text(&w, "en", big), MC_OK);
    CHECK_EQ(msg[0] & 0x10, 0);
    CHECK_EQ(mc_ndef_count(msg, w.len), 1);
    mc_ndef_writer_init(&w, msg, 100);
    CHECK_EQ(mc_ndef_add_text(&w, "en", big), MC_ERR_FULL);
    CHECK_EQ(w.len, 0);

    /* broken messages */
    const uint8_t cut[] = {0xD1, 0x01, 0x10, 'T', 0x02};
    CHECK_EQ(mc_ndef_count(cut, sizeof(cut)), MC_ERR_INVALID_ARG);
    const uint8_t chunk[] = {0xB1, 0x01, 0x01, 'T', 0x00};
    CHECK_EQ(mc_ndef_count(chunk, sizeof(chunk)), MC_ERR_NOT_SUPPORTED);
    const uint8_t utf16[] = {0xD1, 0x01, 0x05, 'T', 0x82, 'e', 'n', 'x', 0x00};
    pos = 0;
    CHECK_EQ(mc_ndef_next(utf16, sizeof(utf16), &pos, &r), MC_OK);
    CHECK_EQ(mc_ndef_text(&r, NULL, 0, text, sizeof(text)), MC_ERR_NOT_SUPPORTED);

    /* the example from mosscode.h */
    const uint8_t example[] = {0xD1, 0x01, 0x0C, 0x55, 0x04, 'e', 'x', 'a', 'm', 'p', 'l', 'e', '.', 'o', 'r', 'g'};
    mc_ndef_writer_init(&w, msg, sizeof(msg));
    CHECK_EQ(mc_ndef_add_uri(&w, "https://example.org"), MC_OK);
    CHECK_EQ(w.len, sizeof(example));
    CHECK(memcmp(msg, example, sizeof(example)) == 0);

    printf(s_failed ? "test_ndef: %d failed\n" : "test_ndef: ok\n", s_failed);
    return s_failed != 0;
}
