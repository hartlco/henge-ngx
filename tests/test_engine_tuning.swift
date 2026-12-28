import Foundation

// Keep this test independent of the app's log files.
enum HengeLog {
    static func log(_ section: String, _ message: String) {}
}

@main
struct TestEngineTuning {
    static func main() throws {
        let suite = "Henge.EngineTuning.Tests.\(UUID().uuidString)"
        let prefs = UserDefaults(suiteName: suite)!
        let docs = FileManager.default.temporaryDirectory.appendingPathComponent(suite)
        try FileManager.default.createDirectory(at: docs, withIntermediateDirectories: true)
        defer {
            prefs.removePersistentDomain(forName: suite)
            try? FileManager.default.removeItem(at: docs)
        }

        func check(_ expected: String, compact: String = "1") {
            EngineTuning.apply(preferences: prefs, documents: docs)
            precondition(getenv("HV_HOT_LOOPS").map { String(cString: $0) } == expected)
            precondition(getenv("HV_COMPACT").map { String(cString: $0) } == compact)
        }

        let key = EngineTuning.hotLoopsKey
        let override = docs.appendingPathComponent("henge-env.txt")
        check("1")
        precondition(prefs.object(forKey: key) == nil)
        prefs.set(false, forKey: key)
        check("0")
        try "HV_HOT_LOOPS=1".write(to: override, atomically: true, encoding: .utf8)
        check("1")
        try FileManager.default.removeItem(at: override)
        check("0")
        prefs.set(true, forKey: key)
        check("1")
        try "HV_HOT_LOOPS=0".write(to: override, atomically: true, encoding: .utf8)
        check("0")
        try FileManager.default.removeItem(at: override)
        prefs.removeObject(forKey: key)
        check("1")
        let compactKey = EngineTuning.compactJITKey
        precondition(prefs.object(forKey: compactKey) == nil)
        prefs.set(false, forKey: compactKey)
        check("1", compact: "0")
        try "HV_COMPACT=1".write(to: override, atomically: true, encoding: .utf8)
        check("1")
        try FileManager.default.removeItem(at: override)
        check("1", compact: "0")
        prefs.set(true, forKey: compactKey)
        check("1")
        try "HV_COMPACT=0".write(to: override, atomically: true, encoding: .utf8)
        check("1", compact: "0")
        try FileManager.default.removeItem(at: override)
        prefs.removeObject(forKey: compactKey)
        check("1")
        print("Engine tuning passed")
    }
}
