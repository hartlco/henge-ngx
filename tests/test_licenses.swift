import Foundation

// Settings → Licenses against what the build scripts put in the app and what the
// repository vendors. Usage: test_licenses APP_RESOURCES REPOSITORY
@main
struct TestLicenses {
    static func main() throws {
        let app = URL(fileURLWithPath: CommandLine.arguments[1])
        let root = URL(fileURLWithPath: CommandLine.arguments[2])
        let files = FileManager.default

        // A Mac-only build has no Omarchy group and needs nothing from its folder.
        let macOnly = LicenseCatalog.groups(in: app)
        precondition(!macOnly.contains { $0.title == "Omarchy" })
        check(macOnly, in: app)

        // tools/omarchy/bundle.sh copies these; stand-ins are enough here.
        let bundle = try String(contentsOf: root.appendingPathComponent("tools/omarchy/bundle.sh"), encoding: .utf8)
        try files.createDirectory(at: app.appendingPathComponent("Omarchy/display"), withIntermediateDirectories: true)
        for name in ["MoltenVK-LICENSE.txt", "display/labwc.LICENSE", "display/mesa.LICENSE", "display/wlroots.LICENSE"] {
            precondition(bundle.contains(URL(fileURLWithPath: name).lastPathComponent), "bundle.sh no longer copies \(name)")
            try Data("license".utf8).write(to: app.appendingPathComponent("Omarchy/\(name)"))
        }
        precondition(bundle.contains("labwc-source.tar.gz"))
        let all = LicenseCatalog.groups(in: app)
        precondition(all.contains { $0.title == "Omarchy" })
        check(all, in: app)

        let entries = (all + [LicenseCatalog.own]).flatMap(\.entries)
        precondition(Set(entries.map(\.id)).count == entries.count, "two entries share a name")

        // Nothing is shipped without being shown.
        let shipped = try files.contentsOfDirectory(atPath: app.appendingPathComponent("Licenses").path)
        let shown = Set(entries.map(\.file))
        for name in shipped { precondition(shown.contains("Licenses/\(name)"), "no entry shows \(name)") }

        // Every vendored library has an entry. These two folders are henge-ngx's own.
        let own: Set = ["curl_include", "restore_config"]
        func key(_ s: String) -> String { s.lowercased().filter { $0.isLetter || $0 == "-" } }
        let names = Set(entries.map { key($0.name) })
        for library in try files.contentsOfDirectory(atPath: root.appendingPathComponent("third_party").path)
        where !library.hasPrefix(".") && !own.contains(library) {
            let name = library == "libusb-1.0" ? "libusb" : key(library)
            precondition(names.contains(name), "third_party/\(library) has no entry")
        }
        print("license texts: \(entries.count) entries, \(shipped.count) files, every vendored library covered")
    }

    static func check(_ groups: [LicenseCatalog.Group], in app: URL) {
        for entry in (groups + [LicenseCatalog.own]).flatMap(\.entries) {
            let text = try? String(contentsOf: app.appendingPathComponent(entry.file), encoding: .utf8)
            precondition(text?.isEmpty == false, "\(entry.name): \(entry.file) is missing, empty or not UTF-8")
            precondition(URL(string: entry.link)?.scheme == "https", "\(entry.name): bad link")
        }
    }
}
