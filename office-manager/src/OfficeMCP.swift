import Cocoa
import UserNotifications

final class Manager: NSObject, NSApplicationDelegate {
    var window: NSWindow!
    var output = NSTextView()
    var codex = NSButton(checkboxWithTitle: "Codex", target: nil, action: nil)
    var claude = NSButton(checkboxWithTitle: "Claude Code (local Code tab or terminal)", target: nil, action: nil)
    var tapir = NSButton(checkboxWithTitle: "Archicad 29 · custom Tapir + Archicad MCP", target: nil, action: nil)
    var photoshop = NSButton(checkboxWithTitle: "Photoshop MCP · optional", target: nil, action: nil)
    var indesign = NSButton(checkboxWithTitle: "InDesign MCP · optional, managed local bridge", target: nil, action: nil)
    var daily = NSButton(checkboxWithTitle: "Check for updates daily and notify me", target: nil, action: nil)
    var buttons: [NSButton] = []
    let background = CommandLine.arguments.contains("--background-check")
    let guide = """
    FIRST SETUP
    1. Install your Adobe / Archicad applications and your AI client separately.
    2. Select your client and connections above, then click Connect selected tools.
    3. Quit and reopen Codex or Claude. Use a LOCAL Codex chat or Claude Code session on this Mac.
    4. If Tapir was installed or updated, save your project and restart Archicad yourself.
    5. Open Photoshop / InDesign before asking your AI client to use them. On the first request, allow the macOS Automation prompt. If access was denied, use System Settings → Privacy & Security → Automation and allow your MCP host to control Adobe.

    READ-ONLY CONNECTION TESTS — paste into your AI client
    Archicad: “Check my Archicad connection and report Tapir and MCP versions. Do not modify the project.” Expected: Tapir 99.0, build 99.0-20261126.1; MCP 99.0.7.
    Photoshop: “Check the Photoshop connection and list open documents. Do not edit or save anything.”
    InDesign: “Check the InDesign bridge and list open documents. Do not edit or save anything.”
    In Claude Code you can also inspect /mcp. Company-managed MCP policy may require IT approval.

    UPDATES
    The app checks the public office release feed and upstream projects. Install only the matched, signed office package offered here. New upstream versions are reported for integration; they do not replace our custom fork automatically. Downloaded installers are checked by checksum, developer identity and Gatekeeper before opening. Administrator approval is requested by macOS Installer, never stored here.
    Daily checks run only while your Mac account is logged in. Update checks need internet; installed MCP servers do not need npm or Python downloads. Adobe can require one-time Automation approval. This app does not alter macOS security settings.

    EXISTING SETTINGS
    Only selected connections are added or updated. Unselected existing connections are preserved. Backups are kept privately in Library/Application Support/Office MCP/Backups. Use one AI client at a time when changing the same document. Ordinary Claude Chat and ChatGPT setup are separate from this app.
    """
    func applicationDidFinishLaunching(_ notification: Notification) {
        if background {
            NSApp.setActivationPolicy(.prohibited)
            run("check") { result in
                let data = result["result"] as? [String: Any] ?? [:]
                let office = data["office"] as? [String: Any] ?? [:]
                let upstream = data["upstream"] as? [String: [String: Any]] ?? [:]
                let officeAvailable = office["available"] as? Bool == true
                if officeAvailable || upstream.values.contains(where: { $0["newer"] as? Bool == true }) {
                    let content = UNMutableNotificationContent()
                    content.title = officeAvailable ? "Office MCP update available" : "New upstream MCP versions available"
                    content.body = "Open Office MCP Setup to review and install the verified update."
                    UNUserNotificationCenter.current().add(UNNotificationRequest(identifier: "office-update", content: content, trigger: nil)) { _ in DispatchQueue.main.async { NSApp.terminate(nil) } }
                } else { NSApp.terminate(nil) }
            }
            return
        }
        NSApp.setActivationPolicy(.regular)
        let menu = NSMenu(); let root = NSMenuItem(); menu.addItem(root)
        let appMenu = NSMenu(); appMenu.addItem(withTitle: "Quit Office MCP Setup", action: #selector(NSApplication.terminate(_:)), keyEquivalent: "q"); root.submenu = appMenu; NSApp.mainMenu = menu
        window = NSWindow(contentRect: NSRect(x: 0, y: 0, width: 800, height: 760), styleMask: [.titled, .closable, .miniaturizable, .resizable], backing: .buffered, defer: false)
        window.title = "Office MCP Setup · 99.0.8"
        let stack = NSStackView(); stack.orientation = .vertical; stack.alignment = .leading; stack.spacing = 12; stack.edgeInsets = NSEdgeInsets(top: 24, left: 24, bottom: 24, right: 24)
        let title = NSTextField(labelWithString: "Connect your design tools"); title.font = .systemFont(ofSize: 26, weight: .semibold); stack.addArrangedSubview(title)
        let subtitle = NSTextField(wrappingLabelWithString: "Set up Archicad, Photoshop and InDesign for Codex or Claude Code. Review office and upstream updates in one place."); stack.addArrangedSubview(subtitle)
        for control in [codex, claude, tapir, photoshop, indesign, daily] { stack.addArrangedSubview(control) }
        codex.state = .on; tapir.state = FileManager.default.fileExists(atPath: "/Applications/Graphisoft/Archicad 29") ? .on : .off; daily.state = .on
        let row = NSStackView(); row.orientation = .horizontal; row.spacing = 10
        for (label, action) in [("Connect selected tools", #selector(connect)), ("Check updates", #selector(check)), ("Download office update", #selector(download)), ("Setup guide", #selector(help))] {
            let b = NSButton(title: label, target: self, action: action); b.bezelStyle = .rounded; buttons.append(b); row.addArrangedSubview(b)
        }
        stack.addArrangedSubview(row)
        output.isEditable = false; output.font = .systemFont(ofSize: 13); output.textContainerInset = NSSize(width: 12, height: 12)
        let scroll = NSScrollView(); scroll.hasVerticalScroller = true; scroll.documentView = output; scroll.borderType = .bezelBorder; scroll.translatesAutoresizingMaskIntoConstraints = false
        stack.addArrangedSubview(scroll); scroll.heightAnchor.constraint(greaterThanOrEqualToConstant: 340).isActive = true
        stack.translatesAutoresizingMaskIntoConstraints = false; window.contentView!.addSubview(stack)
        NSLayoutConstraint.activate([stack.leadingAnchor.constraint(equalTo: window.contentView!.leadingAnchor), stack.trailingAnchor.constraint(equalTo: window.contentView!.trailingAnchor), stack.topAnchor.constraint(equalTo: window.contentView!.topAnchor), stack.bottomAnchor.constraint(equalTo: window.contentView!.bottomAnchor), scroll.widthAnchor.constraint(equalTo: stack.widthAnchor, constant: -48)])
        output.string = guide
        window.center(); window.makeKeyAndOrderFront(nil); NSApp.activate(ignoringOtherApps: true)
        if CommandLine.arguments.contains("--preview") { return }
        run("status") { response in
            if let result = response["result"] as? [String: Any], let selection = result["selection"] as? [String: Any], let clients = selection["clients"] as? [String], let components = selection["components"] as? [String] {
                self.codex.state = clients.contains("codex") ? .on : .off; self.claude.state = clients.contains("claude") ? .on : .off
                self.tapir.state = components.contains("archicad-mcp") ? .on : .off; self.photoshop.state = components.contains("photoshop-mcp") ? .on : .off; self.indesign.state = components.contains("indesign-mcp") ? .on : .off; self.daily.state = selection["daily"] as? Bool == true ? .on : .off
            }
            self.check()
        }
    }
    func run(_ action: String, payload: [String: Any]? = nil, completion: @escaping ([String: Any]) -> Void) {
        buttons.forEach { $0.isEnabled = false }
        DispatchQueue.global(qos: .userInitiated).async {
            let task = Process(); let stdin = Pipe(); let stdout = Pipe(); let stderr = Pipe()
            #if arch(arm64)
            let cpu = "arm64"
            #else
            let cpu = "x86_64"
            #endif
            task.executableURL = URL(fileURLWithPath: "/Library/Application Support/Tapir Office/99.0.7/\(cpu)/python/bin/python3")
            task.arguments = ["-I", Bundle.main.resourceURL!.appendingPathComponent("manager.py").path, action]; task.standardInput = stdin; task.standardOutput = stdout; task.standardError = stderr
            var response: [String: Any]
            do {
                try task.run()
                if let data = payload { stdin.fileHandleForWriting.write(try JSONSerialization.data(withJSONObject: data)) }; try? stdin.fileHandleForWriting.close()
                let data = stdout.fileHandleForReading.readDataToEndOfFile(); task.waitUntilExit()
                response = (try? JSONSerialization.jsonObject(with: data)) as? [String: Any] ?? ["ok": false, "error": "Setup did not complete. Reinstall the signed office package and try again."]
            } catch { response = ["ok": false, "error": error.localizedDescription] }
            DispatchQueue.main.async { self.buttons.forEach { $0.isEnabled = true }; completion(response) }
        }
    }
    @objc func connect() {
        var clients: [String] = []; if codex.state == .on { clients.append("codex") }; if claude.state == .on { clients.append("claude") }
        var components: [String] = []; if tapir.state == .on { components.append("archicad-mcp") }; if photoshop.state == .on { components.append("photoshop-mcp") }; if indesign.state == .on { components.append("indesign-mcp") }
        output.string = "Configuring selected connections…"
        run("configure", payload: ["clients": clients, "components": components, "daily": daily.state == .on]) { response in
            if response["ok"] as? Bool == true {
                self.output.string = ((response["result"] as? [String: Any])?["message"] as? String ?? "Configured.") + "\n\n" + self.guide
                if self.daily.state == .on { UNUserNotificationCenter.current().requestAuthorization(options: [.alert, .sound]) { _, _ in } }
            } else { self.output.string = response["error"] as? String ?? "Setup failed." }
        }
    }
    @objc func check() {
        output.string = "Checking office and upstream releases…"
        run("check") { response in
            guard let r = response["result"] as? [String: Any] else { self.output.string = response["error"] as? String ?? "Unable to check updates."; return }
            var text = "Installed setup app: 99.0.8\nTapir: 99.0 · build 99.0-20261126.1 · MCP: 99.0.7\n\n"
            if let office = r["office"] as? [String: Any] { text += office["available"] as? Bool == true ? "OFFICE UPDATE AVAILABLE: \(office["version"] ?? "")\nClick Download office update to verify and open the installer.\n" : "Your office package is current.\n" }
            if let upstream = r["upstream"] as? [String: [String: Any]] {
                text += "\nUPSTREAM RELEASES\n"
                for name in upstream.keys.sorted() { let item = upstream[name]!; text += "\(name): \(item["version"] ?? "check unavailable") · packaged \(item["packaged"] ?? "")\(item["newer"] as? Bool == true ? " — newer upstream; office integration needed" : "")\n" }
            }
            if let errors = r["errors"] as? [String], !errors.isEmpty { text += "\nUpdate check incomplete:\n" + errors.joined(separator: "\n") + "\nInstalled connections are unchanged.\n" }
            text += "\n" + self.guide; self.output.string = text
        }
    }
    @objc func download() {
        output.string = "Downloading and verifying the newer signed office package…"
        run("download") { response in
            if let r = response["result"] as? [String: Any], let package = r["package"] as? String {
                self.output.string = r["message"] as? String ?? "Installer ready."; if NSWorkspace.shared.open(URL(fileURLWithPath: package)) { NSApp.terminate(nil) }
            } else { self.output.string = response["error"] as? String ?? "Update could not be verified." }
        }
    }
    @objc func help() { output.string = guide }
    func applicationShouldTerminateAfterLastWindowClosed(_ sender: NSApplication) -> Bool { true }
}
if CommandLine.arguments.contains("--self-test") { print("Office MCP Setup 99.0.8 loaded successfully"); exit(0) }
let app = NSApplication.shared
let delegate = Manager(); app.delegate = delegate; app.run()
