#ifndef LC_PROFILE_EXPIRY_H
#define LC_PROFILE_EXPIRY_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <math.h>

typedef struct {
    const uint8_t *bytes;
    size_t length;
} LCProfileBytes;

// Provisioning profiles are CMS SignedData with an encapsulated plist.
// Only read the signed payload; never scan arbitrary bytes for an XML marker.
static inline bool LCProfileReadDER(LCProfileBytes *input, uint8_t tag, LCProfileBytes *value) {
    if (input->length < 2 || input->bytes[0] != tag) return false;
    size_t offset = 2;
    size_t length = input->bytes[1];
    if (length & 0x80) {
        size_t count = length & 0x7f;
        if (count == 0 || count > sizeof(size_t) || count > input->length - offset ||
            input->bytes[offset] == 0) return false;
        length = 0;
        for (size_t i = 0; i < count; i++) length = (length << 8) | input->bytes[offset++];
        if (length < 128) return false;
    }
    if (length > input->length - offset) return false;
    *value = (LCProfileBytes){input->bytes + offset, length};
    input->bytes += offset + length;
    input->length -= offset + length;
    return true;
}

static inline bool LCProfileReadOID(LCProfileBytes *input, uint8_t type) {
    const uint8_t oid[] = {0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x07, type};
    LCProfileBytes value;
    return LCProfileReadDER(input, 0x06, &value) &&
           value.length == sizeof(oid) && memcmp(value.bytes, oid, sizeof(oid)) == 0;
}

static inline bool LCProfileGetPlist(LCProfileBytes input, LCProfileBytes *plist) {
    LCProfileBytes outer, wrapper, signedData, ignored, content, explicitContent;
    return LCProfileReadDER(&input, 0x30, &outer) && input.length == 0 &&
           LCProfileReadOID(&outer, 2) &&
           LCProfileReadDER(&outer, 0xa0, &wrapper) && outer.length == 0 &&
           LCProfileReadDER(&wrapper, 0x30, &signedData) && wrapper.length == 0 &&
           LCProfileReadDER(&signedData, 0x02, &ignored) &&
           LCProfileReadDER(&signedData, 0x31, &ignored) &&
           LCProfileReadDER(&signedData, 0x30, &content) &&
           LCProfileReadOID(&content, 1) &&
           LCProfileReadDER(&content, 0xa0, &explicitContent) && content.length == 0 &&
           LCProfileReadDER(&explicitContent, 0x04, plist) && explicitContent.length == 0;
}

static inline bool LCProfileNeedsRefresh(double secondsRemaining) {
    return secondsRemaining < 24.0 * 60.0 * 60.0;
}

// A profile observation is not proof of the device's current state indefinitely:
// another sideloader can replace profiles without notifying LiveContainer.
static inline bool LCProfileEvidenceNeedsRedirect(double observationAge, double secondsRemaining) {
    return isfinite(observationAge) && isfinite(secondsRemaining) &&
           observationAge >= 0 && observationAge <= 10.0 * 60.0 &&
           LCProfileNeedsRefresh(secondsRemaining);
}

static inline bool LCProfileRedirectCooldownElapsed(bool hasRedirect, double age) {
    if (!hasRedirect) return true;
    return isfinite(age) && age >= 15.0 * 60.0;
}

static inline bool LCProfileEvidenceShouldProbe(bool hasEvidence, double observationAge,
                                                 double secondsRemaining, bool hasAttempt,
                                                 double attemptAge) {
    bool usable = hasEvidence && isfinite(observationAge) && observationAge >= 0 &&
                  isfinite(secondsRemaining);
    if (usable && observationAge <= 10.0 * 60.0) return false;
    if (usable && observationAge < 24.0 * 60.0 * 60.0 &&
        secondsRemaining > 30.0 * 60.0 * 60.0) return false;
    double retry = usable && secondsRemaining <= 30.0 * 60.0 * 60.0
        ? 15.0 * 60.0 : 60.0 * 60.0;
    if (hasAttempt && isfinite(attemptAge) && attemptAge >= 0 && attemptAge < retry) return false;
    return true;
}

static inline bool LCProfileEvidenceNeedsAttention(bool hasEvidence, double observationAge,
                                                    double secondsRemaining, bool hasAttempt,
                                                    double attemptAge) {
    bool usable = hasEvidence && isfinite(observationAge) && observationAge >= 0 &&
                  isfinite(secondsRemaining);
    if (usable && (observationAge <= 10.0 * 60.0 ||
                   (observationAge < 24.0 * 60.0 * 60.0 && secondsRemaining > 30.0 * 60.0 * 60.0))) return false;
    return hasAttempt && isfinite(attemptAge) && attemptAge >= 30.0;
}

static inline bool LCProfileNoticeIsFresh(double ageSeconds) {
    return ageSeconds >= 0 && ageSeconds < 60;
}

#endif
