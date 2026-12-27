#include "../LiveContainer/LCProfileExpiry.h"
#include <assert.h>
#include <math.h>

int main(void) {
    // Small CMS envelope, with a signed payload distinct from trailing fields.
    uint8_t profile[] = {
        0x30, 0x2b,
        0x06, 0x09, 0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x07, 0x02,
        0xa0, 0x1e, 0x30, 0x1c,
        0x02, 0x01, 0x01, 0x31, 0x00,
        0x30, 0x13,
        0x06, 0x09, 0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x07, 0x01,
        0xa0, 0x06, 0x04, 0x04, 't', 'e', 's', 't',
        0x31, 0x00
    };
    LCProfileBytes plist;
    assert(LCProfileGetPlist((LCProfileBytes){profile, sizeof(profile)}, &plist));
    assert(plist.length == 4 && memcmp(plist.bytes, "test", 4) == 0);
    for (size_t i = 0; i < sizeof(profile); i++)
        assert(!LCProfileGetPlist((LCProfileBytes){profile, i}, &plist));
    profile[12] ^= 1;
    assert(!LCProfileGetPlist((LCProfileBytes){profile, sizeof(profile)}, &plist));

    uint8_t longValue[139] = {0x04, 0x81, 0x88};
    LCProfileBytes input = {longValue, sizeof(longValue)};
    assert(LCProfileReadDER(&input, 0x04, &plist) && input.length == 0 && plist.length == 136);
    longValue[1] = 0x80;
    input = (LCProfileBytes){longValue, sizeof(longValue)};
    assert(!LCProfileReadDER(&input, 0x04, &plist));
    longValue[1] = 0x82;
    longValue[2] = 0;
    assert(!LCProfileReadDER(&input, 0x04, &plist));

    assert(!LCProfileNeedsRefresh(86400.001));
    assert(!LCProfileNeedsRefresh(86400));
    assert(LCProfileNeedsRefresh(86399.999));
    assert(LCProfileNeedsRefresh(0));
    assert(LCProfileNeedsRefresh(-1));
    assert(!LCProfileNeedsRefresh(NAN));
    assert(LCProfileEvidenceNeedsRedirect(0, 86399));
    assert(LCProfileEvidenceNeedsRedirect(600, -1));
    assert(!LCProfileEvidenceNeedsRedirect(601, -1));
    assert(!LCProfileEvidenceNeedsRedirect(-1, -1));
    assert(!LCProfileEvidenceNeedsRedirect(NAN, -1));
    assert(!LCProfileEvidenceNeedsRedirect(0, 86400));
    assert(!LCProfileEvidenceNeedsRedirect(0, NAN));
    assert(!LCProfileEvidenceNeedsRedirect(0, -INFINITY));
    assert(LCProfileRedirectCooldownElapsed(false, 0));
    assert(!LCProfileRedirectCooldownElapsed(true, 899));
    assert(LCProfileRedirectCooldownElapsed(true, 900));
    assert(!LCProfileRedirectCooldownElapsed(true, -1));
    assert(!LCProfileRedirectCooldownElapsed(true, NAN));
    assert(LCProfileEvidenceShouldProbe(false, 0, 0, false, 0));
    assert(!LCProfileEvidenceShouldProbe(false, 0, 0, true, 3599));
    assert(LCProfileEvidenceShouldProbe(false, 0, 0, true, 3600));
    assert(!LCProfileEvidenceShouldProbe(true, 600, 10, false, 0));
    assert(!LCProfileEvidenceShouldProbe(true, 601, 108001, false, 0));
    assert(!LCProfileEvidenceShouldProbe(true, 86399, 108001, false, 0));
    assert(LCProfileEvidenceShouldProbe(true, 86400, 108001, false, 0));
    assert(!LCProfileEvidenceShouldProbe(true, 86400, 108001, true, 3599));
    assert(LCProfileEvidenceShouldProbe(true, 86400, 108001, true, 3600));
    assert(LCProfileEvidenceShouldProbe(true, 601, 108000, false, 0));
    assert(!LCProfileEvidenceShouldProbe(true, 601, 10, true, 899));
    assert(LCProfileEvidenceShouldProbe(true, 601, 10, true, 900));
    assert(LCProfileEvidenceShouldProbe(true, -1, 999999, false, 0));
    assert(LCProfileEvidenceShouldProbe(true, NAN, 999999, true, -1));
    assert(!LCProfileEvidenceNeedsAttention(false, 0, 0, false, 0));
    assert(!LCProfileEvidenceNeedsAttention(false, 0, 0, true, 29));
    assert(LCProfileEvidenceNeedsAttention(false, 0, 0, true, 30));
    assert(!LCProfileEvidenceNeedsAttention(true, 10, 10, true, 60));
    assert(!LCProfileEvidenceNeedsAttention(true, 601, 108001, true, 60));
    assert(LCProfileEvidenceNeedsAttention(true, 86400, 108001, true, 60));
    assert(LCProfileEvidenceNeedsAttention(true, 601, 108000, true, 60));
    assert(!LCProfileEvidenceNeedsAttention(false, 0, 0, true, NAN));
    assert(LCProfileNoticeIsFresh(0));
    assert(LCProfileNoticeIsFresh(59.99));
    assert(!LCProfileNoticeIsFresh(60));
    assert(!LCProfileNoticeIsFresh(-1));
    assert(!LCProfileNoticeIsFresh(NAN));
}
