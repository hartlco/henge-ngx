import SwiftUI
import UIKit

/// Settings → Licenses: the GPL's notice, then every library with its license text.
struct LicensesView: View {
    private let groups = LicenseCatalog.groups(in: LicenseTextView.resources)

    var body: some View {
        Form {
            Section {
                Text("henge-ngx is free software, based on [Henge](\(LicenseCatalog.upstream)) by Leviidev. You can share it and change it under the terms of the GNU General Public License.")
                Text("It comes with no warranty, to the extent the law allows.")
                Link("Source code", destination: URL(string: LicenseCatalog.source)!)
                rows(LicenseCatalog.own.entries)
            }
            .listRowBackground(Desk.card)
            ForEach(groups) { group in
                Section(group.title) { rows(group.entries) }
                    .listRowBackground(Desk.card)
            }
        }
        .scrollContentBackground(.hidden)
        .background(Desk.page)
        .navigationTitle("Licenses")
    }

    private func rows(_ entries: [LicenseCatalog.Entry]) -> some View {
        ForEach(entries) { entry in
            NavigationLink(value: entry) {
                VStack(alignment: .leading, spacing: 2) {
                    Text(entry.name)
                    Text(entry.license).font(.footnote).foregroundStyle(.secondary)
                }
            }
        }
    }
}

struct LicenseDetailView: View {
    let entry: LicenseCatalog.Entry

    var body: some View {
        LicenseTextView(entry: entry)
            .ignoresSafeArea(.container, edges: .bottom)
            .background(Desk.page)
            .navigationTitle(entry.name)
            .navigationBarTitleDisplayMode(.inline)
    }
}

/// A text view, because it lays out only what's on screen: the crate notices are 10,000 lines.
private struct LicenseTextView: UIViewRepresentable {
    static let resources = Bundle.main.resourceURL ?? Bundle.main.bundleURL
    let entry: LicenseCatalog.Entry

    func makeUIView(context: Context) -> UITextView {
        let view = UITextView()
        view.isEditable = false
        view.isFindInteractionEnabled = true
        view.adjustsFontForContentSizeCategory = true
        view.backgroundColor = .clear
        view.alwaysBounceVertical = true
        view.textContainerInset = UIEdgeInsets(top: 16, left: 16, bottom: 32, right: 16)
        view.attributedText = text
        return view
    }

    func updateUIView(_ view: UITextView, context: Context) {}

    private var text: NSAttributedString {
        let body = UIFont.preferredFont(forTextStyle: .body)
        let small = UIFont.preferredFont(forTextStyle: .footnote)
        let text = NSMutableAttributedString(string: "\(entry.note)\n", attributes: [.font: body, .foregroundColor: UIColor.label])
        if let url = URL(string: entry.link) {
            text.append(NSAttributedString(string: entry.link, attributes: [.font: body, .link: url]))
        }
        let file = Self.resources.appendingPathComponent(entry.file)
        let license = (try? String(contentsOf: file, encoding: .utf8)) ?? "This build is missing the license text. It's also in the source code."
        text.append(NSAttributedString(string: "\n\n\(license)", attributes: [.font: small, .foregroundColor: UIColor.label]))
        return text
    }
}
