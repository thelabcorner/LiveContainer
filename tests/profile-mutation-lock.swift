import Foundation
#if canImport(Darwin)
import Darwin
#elseif canImport(Glibc)
import Glibc
#endif

@main
struct ProfileMutationLockTests {
    static func main() throws {
        let arguments = CommandLine.arguments
        if arguments.count == 3 && arguments[1] == "--hold" {
            let lock = try LCProfileMutationLock.acquire(in: URL(fileURLWithPath: arguments[2]))
            print("READY")
            fflush(stdout)
            _ = readLine()
            lock.release()
            return
        }

        let directory = FileManager.default.temporaryDirectory.appendingPathComponent(UUID().uuidString)
        try FileManager.default.createDirectory(at: directory, withIntermediateDirectories: true)
        defer { try? FileManager.default.removeItem(at: directory) }
        expect(!LCProfileMutationLock.hasActive(in: directory))

        let held = try LCProfileMutationLock.acquire(in: directory)
        expect(LCProfileMutationLock.hasActive(in: directory))
        held.release()
        expect(!LCProfileMutationLock.hasActive(in: directory))

        let child = Process()
        let output = Pipe()
        let input = Pipe()
        child.executableURL = URL(fileURLWithPath: arguments[0])
        child.arguments = ["--hold", directory.path]
        child.standardOutput = output
        child.standardInput = input
        try child.run()
        let ready = output.fileHandleForReading.availableData
        expect(String(data: ready, encoding: .utf8)?.contains("READY") == true)
        expect(LCProfileMutationLock.hasActive(in: directory))
        child.terminate()
        child.waitUntilExit()
        expect(!LCProfileMutationLock.hasActive(in: directory))
        let leftovers = try FileManager.default.contentsOfDirectory(atPath: directory.path)
        expect(!leftovers.contains(where: { $0.hasPrefix("mutation-") }))
        print("Profile mutation lock and crash recovery passed")
    }

    static func expect(_ condition: @autoclosure () -> Bool, file: StaticString = #filePath, line: UInt = #line) {
        precondition(condition(), "Failed at \(file):\(line)")
    }
}
