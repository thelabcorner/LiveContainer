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
    assert(LCProfileNoticeIsFresh(0));
    assert(LCProfileNoticeIsFresh(59.99));
    assert(!LCProfileNoticeIsFresh(60));
    assert(!LCProfileNoticeIsFresh(-1));
    assert(!LCProfileNoticeIsFresh(NAN));
}
