import Foundation

@main
struct ProfileEvidenceMatchingTests {
    static func main() {
        expect(LCProfileEvidenceMatching.matchesString("TEAM.*", "TEAM.com.example", wildcard: true))
        expect(!LCProfileEvidenceMatching.matchesString("TEAM.*", "OTHER.com.example", wildcard: true))
        expect(!LCProfileEvidenceMatching.matchesString("TEAM.*", "TEAM.com.example", wildcard: false))
        expect(LCProfileEvidenceMatching.authorizesValue(["TEAM.*"], ["TEAM.group"], wildcard: true))
        expect(!LCProfileEvidenceMatching.authorizesValue(["TEAM.*"], ["OTHER.group"], wildcard: true))
        expect(!LCProfileEvidenceMatching.authorizesValue(["group.*"], ["group.example"], wildcard: false))
        expect(!LCProfileEvidenceMatching.authorizesValue(true, 1, wildcard: false))
        expect(LCProfileEvidenceMatching.authorizesValue(true, true, wildcard: false))
        expect(LCProfileEvidenceMatching.authorizesValue(["nested": ["allowed"]], ["nested": ["allowed"]], wildcard: false))
        expect(!LCProfileEvidenceMatching.authorizesValue(["nested": ["allowed"]], ["nested": ["denied"]], wildcard: false))
        let earlier = Date(timeIntervalSince1970: 100)
        let later = Date(timeIntervalSince1970: 200)
        expect(LCProfileEvidenceMatching.canUse(bestExpiration: earlier, unresolvedExpiration: nil))
        expect(LCProfileEvidenceMatching.canUse(bestExpiration: later, unresolvedExpiration: earlier))
        expect(!LCProfileEvidenceMatching.canUse(bestExpiration: earlier, unresolvedExpiration: later))

        let allowed: [String: any Sendable] = [
            "application-identifier": "TEAM.*",
            "keychain-access-groups": ["TEAM.*"],
            "aps-environment": "development",
            "get-task-allow": true
        ]
        let requested: [String: any Sendable] = [
            "application-identifier": "TEAM.com.example",
            "keychain-access-groups": ["TEAM.com.example"],
            "aps-environment": "development",
            "get-task-allow": true
        ]
        expect(LCProfileEvidenceMatching.authorizesEntitlements(allowed, requested))
        var missing = requested
        missing["com.example.missing"] = true
        expect(!LCProfileEvidenceMatching.authorizesEntitlements(allowed, missing))
        var unsupportedWildcard = allowed
        unsupportedWildcard["aps-environment"] = "*"
        expect(!LCProfileEvidenceMatching.authorizesEntitlements(unsupportedWildcard, requested))
        print("Profile entitlement matching passed")
    }

    static func expect(_ condition: @autoclosure () -> Bool, file: StaticString = #filePath, line: UInt = #line) {
        precondition(condition(), "Failed at \(file):\(line)")
    }
}
