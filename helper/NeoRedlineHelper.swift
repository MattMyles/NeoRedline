// NEO REDLINE Helper
// Receives neoredline://drop?midi=<base64url>&len=<bars>&name=<title> from the NEO // REDLINE plugin and
// places the MIDI on Logic Pro's selected track at the playhead, or right after a region that is in the way.
// Logic gives plugins no way to add regions, so this drives Logic's own menus through Accessibility:
//   playhead -> Navigate > Go To > Position, File > Import > MIDI File (lands on a new track),
//   Edit > Cut, select the target track, Edit > Paste (pastes at the playhead), delete the temporary track.
import Cocoa
import ApplicationServices

// MARK: - logging
let logURL: URL = {
    let fm = FileManager.default
    let dir = fm.homeDirectoryForCurrentUser.appendingPathComponent("Library/Logs")
    try? fm.createDirectory(at: dir, withIntermediateDirectories: true)
    return dir.appendingPathComponent("NEO REDLINE Helper.log")
}()
func log(_ s: String) {
    let line = "\(Date()) \(s)\n"
    FileHandle.standardError.write(line.data(using: .utf8)!)
    for url in [logURL, URL(fileURLWithPath: NSHomeDirectory() + "/Documents/DEV/NeoRedLine/helper/helper.log")] {
        if url.path.contains("DEV/NeoRedLine") && !FileManager.default.fileExists(atPath: url.deletingLastPathComponent().path) { continue }
        if let h = try? FileHandle(forWritingTo: url) { h.seekToEndOfFile(); h.write(line.data(using: .utf8)!); h.closeFile() }
        else { try? line.write(to: url, atomically: true, encoding: .utf8) }
    }
}

// MARK: - accessibility helpers
func attr(_ e: AXUIElement, _ a: String) -> AnyObject? {
    var v: AnyObject?
    return AXUIElementCopyAttributeValue(e, a as CFString, &v) == .success ? v : nil
}
func str(_ e: AXUIElement, _ a: String) -> String {
    if let s = attr(e, a) as? String { return s }
    if let n = attr(e, a) as? NSNumber { return n.stringValue }
    return ""
}
func role(_ e: AXUIElement) -> String { str(e, kAXRoleAttribute) }
func desc(_ e: AXUIElement) -> String { str(e, kAXDescriptionAttribute) }
func kids(_ e: AXUIElement) -> [AXUIElement] { (attr(e, kAXChildrenAttribute) as? [AXUIElement]) ?? [] }
func find(_ e: AXUIElement, depth: Int = 0, maxDepth: Int = 12, _ pred: (AXUIElement) -> Bool) -> [AXUIElement] {
    var out: [AXUIElement] = []
    if pred(e) { out.append(e) }
    if depth >= maxDepth { return out }
    for k in kids(e) { out += find(k, depth: depth + 1, maxDepth: maxDepth, pred) }
    return out
}
func press(_ e: AXUIElement) -> Bool { AXUIElementPerformAction(e, kAXPressAction as CFString) == .success }
func sleep(_ s: Double) { Thread.sleep(forTimeInterval: s) }

struct HelperError: Error, CustomStringConvertible { let description: String; init(_ s: String) { description = s } }

// MARK: - Logic model
final class Logic {
    let app: AXUIElement
    let pid: pid_t
    init() throws {
        guard let r = NSRunningApplication.runningApplications(withBundleIdentifier: "com.apple.logic10").first else { throw HelperError("Logic Pro is not running") }
        pid = r.processIdentifier
        app = AXUIElementCreateApplication(pid)
        AXUIElementSetMessagingTimeout(app, 3)
    }
    func activate() {
        for _ in 0..<20 {
            if NSWorkspace.shared.frontmostApplication?.processIdentifier == pid { return }
            NSRunningApplication(processIdentifier: pid)?.activate(options: [])
            Thread.sleep(forTimeInterval: 0.1)
        }
        log("warning: Logic did not come to the front")
    }

    var tracksWindow: AXUIElement? {
        ((attr(app, kAXWindowsAttribute) as? [AXUIElement]) ?? []).first { str($0, kAXTitleAttribute).hasSuffix("- Tracks") }
    }

    // menu bar: path of titles; "…" and "..." are ignored when matching
    func menu(_ path: [String], async: Bool = false) throws {
        log("menu: \(path.joined(separator: " > "))")
        func norm(_ s: String) -> String { s.replacingOccurrences(of: "…", with: "").replacingOccurrences(of: "...", with: "").trimmingCharacters(in: .whitespaces) }
        guard let bar = attr(app, kAXMenuBarAttribute) else { throw HelperError("no menu bar") }
        var cur = bar as! AXUIElement
        for (i, title) in path.enumerated() {
            var items = kids(cur)
            if role(cur) == kAXMenuBarItemRole as String || role(cur) == kAXMenuItemRole as String { items = kids(cur).flatMap { kids($0) } }
            guard let hit = items.first(where: { norm(str($0, kAXTitleAttribute)) == norm(title) }) else {
                throw HelperError("menu item not found: \(path.prefix(i + 1).joined(separator: " > "))")
            }
            if i == path.count - 1 {
                if async { let h = hit; DispatchQueue.global().async { _ = press(h) } }
                else { guard press(hit) else { throw HelperError("could not press \(title)") } }
            } else {
                cur = hit
            }
        }
        sleep(0.25)
    }

    struct Track { let index: Int; let name: String; let label: String; let focus: AXUIElement?; let selected: Bool }
    func tracks() -> [Track] {
        guard let w = tracksWindow else { return [] }
        let headers = find(w, maxDepth: 9) { role($0) == "AXLayoutItem" && desc($0).hasPrefix("Track ") && str($0, kAXHelpAttribute).hasPrefix("Track header") }
        return headers.compactMap { h in
            let d = desc(h)                                   // Track 2 “Deluxe Classic”
            let scanner = d.dropFirst(6)
            let num = Int(scanner.prefix { $0.isNumber }) ?? 0
            let name = d.components(separatedBy: "“").last?.replacingOccurrences(of: "”", with: "") ?? d
            let radio = kids(h).first { role($0) == "AXRadioButton" && desc($0) == "Has Focus" }
            return Track (index: num, name: name, label: d, focus: radio, selected: radio.map { str($0, kAXValueAttribute) == "1" } ?? false)
        }
    }

    struct Region { let start: Double; let end: Double; let name: String }
    // regions on one track lane, positions in bars (1 = start of bar 1)
    func regions(trackLabel: String, beatsPerBar: Double) -> [Region] {
        guard let w = tracksWindow else { return [] }
        guard let lane = find(w, maxDepth: 9, { role($0) == "AXLayoutArea" && desc($0) == trackLabel }).first else { return [] }
        return kids(lane).compactMap { item in
            let help = str(item, kAXHelpAttribute)
            guard help.hasPrefix("Region starts at") else { return nil }
            func pos(after key: String) -> Double? {
                guard let r = help.range(of: key) else { return nil }
                var rest = help[r.upperBound...]
                if let andR = rest.range(of: " and ") { rest = rest[..<andR.lowerBound] }
                let nums = rest.split(whereSeparator: { !$0.isNumber && $0 != " " }).first.map(String.init) ?? ""
                let parts = nums.split(separator: " ").compactMap { Double($0) }
                guard let bar = parts.first else { return nil }
                // "10 bars", "10 bars 3 beats", "10 bars 3 beats 2 divisions"...
                let words = rest.split(separator: " ").map(String.init)
                var beat = 1.0
                if let bi = words.firstIndex(where: { $0.hasPrefix("beat") }), bi > 0, let b = Double(words[bi - 1]) { beat = b }
                return bar + (beat - 1) / beatsPerBar
            }
            guard let s = pos(after: "starts at "), let e = pos(after: "ends at ") else { return nil }
            return Region(start: s, end: e, name: desc(item))
        }
    }

    func controlSlider(_ name: String) -> AXUIElement? {
        guard let w = tracksWindow else { return nil }
        guard let grp = find(w, maxDepth: 5, { desc($0) == "Playhead Position" }).first else { return nil }
        return kids(grp).first { desc($0) == name }
    }
    func playhead() -> (bar: Int, beat: Int)? {
        guard let b = controlSlider("bar"), let bt = controlSlider("beat") else { return nil }
        return (Int(str(b, kAXValueAttribute)) ?? 1, Int(str(bt, kAXValueAttribute)) ?? 1)
    }
    func beatsPerBar() -> Double {
        guard let w = tracksWindow, let ts = find(w, maxDepth: 5, { desc($0) == "Time Signature" }).first else { return 4 }
        return Double(str(ts, kAXValueAttribute).split(separator: "/").first ?? "4") ?? 4
    }

    // keyboard to the frontmost app (Logic)
    func key(_ code: CGKeyCode, _ flags: CGEventFlags = []) {
        let src = CGEventSource(stateID: .hidSystemState)
        for down in [true, false] {
            let e = CGEvent(keyboardEventSource: src, virtualKey: code, keyDown: down)
            e?.flags = flags
            e?.post(tap: .cghidEventTap)
            usleep(15000)
        }
    }
    func type(_ s: String) {
        let src = CGEventSource(stateID: .hidSystemState)
        for ch in s.utf16 {
            var c = ch
            for down in [true, false] {
                let e = CGEvent(keyboardEventSource: src, virtualKey: 0, keyDown: down)
                e?.keyboardSetUnicodeString(stringLength: 1, unicodeString: &c)
                e?.post(tap: .cghidEventTap)
            }
            usleep(12000)
        }
    }

    var importWindow: AXUIElement? {
        ((attr(app, kAXWindowsAttribute) as? [AXUIElement]) ?? []).first { str($0, kAXTitleAttribute) == "Import" }
    }
    // any text in the Import window (including its Go To sheet) that mentions this string
    func importShows(_ text: String) -> Bool {
        guard let w = importWindow else { return false }
        return !find(w, maxDepth: 10, { e in
            let r = role(e)
            guard r == "AXStaticText" || r == "AXTextField" || r == "AXCell" else { return false }
            return str(e, kAXValueAttribute).contains(text) || str(e, kAXTitleAttribute).contains(text) || desc(e).contains(text)
        }).isEmpty
    }
    // the Go To box's text field (a sheet on the Import window)
    func goToField() -> AXUIElement? {
        guard let w = importWindow else { return nil }
        for sh in find(w, maxDepth: 3, { role($0) == "AXSheet" }) {
            if let f = find(sh, maxDepth: 6, { role($0) == "AXTextField" || role($0) == "AXComboBox" }).first { return f }
        }
        return nil
    }
    func importHasFocus() -> Bool {
        guard NSWorkspace.shared.frontmostApplication?.processIdentifier == pid,
              let fw = attr(app, kAXFocusedWindowAttribute) else { return false }
        let t = str(fw as! AXUIElement, kAXTitleAttribute)
        return t == "Import" || importWindow != nil && (t.isEmpty || t == "Go to Folder")
    }
    func cancelButton() -> AXUIElement? {
        guard let w = importWindow else { return nil }
        return find(w, maxDepth: 6, { role($0) == "AXButton" && str($0, kAXTitleAttribute) == "Cancel" }).first
    }
    // the Go To box shows "Go to:" with a match once it has resolved the typed path
    func goToResolved() -> Bool {
        guard let w = importWindow else { return false }
        let sheets = find(w, maxDepth: 3, { role($0) == "AXSheet" })
        for sh in sheets {
            let hit = find(sh, maxDepth: 8, { e in
                let v = str(e, kAXValueAttribute) + str(e, kAXTitleAttribute) + desc(e)
                return v.hasPrefix("Go to:")
            })
            if !hit.isEmpty { return true }
        }
        return false
    }
    func importButton() -> AXUIElement? {
        guard let w = importWindow else { return nil }
        return find(w, maxDepth: 6, { role($0) == "AXButton" && str($0, kAXTitleAttribute) == "Import" }).first
    }

    func setPlayhead(bar: Int) throws {
        // Logic's position display steps one unit per write, so step each field until it matches:
        // bar -> target, beat/division/tick -> 1
        func stepTo(_ field: String, _ target: Int) -> Bool {
            guard let sl = controlSlider(field) else { return field != "bar" && field != "beat" }
            for _ in 0..<600 {
                guard let cur = Int(str(sl, kAXValueAttribute)) else { return false }
                if cur == target { return true }
                AXUIElementPerformAction(sl, (cur < target ? kAXIncrementAction : kAXDecrementAction) as CFString)
                usleep(8000)
            }
            return false
        }
        log("playhead -> bar \(bar)")
        let ok = stepTo("bar", bar) && stepTo("beat", 1)
        log("position display now \(playhead().map { "\($0.bar).\($0.beat)" } ?? "?")")
        if ok {
            sleep(0.15)
            if let p = playhead(), p.bar == bar, p.beat == 1 { return }
        }
        log("stepping the position display failed; using Go To Position")
        try menu(["Navigate", "Go To", "Position…"])
        sleep(0.5)
        type("\(bar) 1 1 1")
        key(36)   // return
        sleep(0.4)
        if let p = playhead(), p.bar == bar { return }
        throw HelperError("could not move the playhead to bar \(bar)")
    }

    func waitFor(_ timeout: Double, _ cond: () -> Bool) -> Bool {
        let end = Date().addingTimeInterval(timeout)
        while Date() < end { if cond() { return true }; sleep(0.15) }
        return cond()
    }
}

// MARK: - the drop
func drop(midi: Data, lengthBars: Int, title: String) throws {
    let L = try Logic()
    L.activate()
    sleep(0.3)
    let bpb = L.beatsPerBar()

    // 1. target track = the selected track
    let before = L.tracks()
    guard let target = before.first(where: { $0.selected }) else { throw HelperError("select the track to drop onto first") }
    log("target track: \(target.label)")

    // 2. where: the playhead's bar (or the next bar if mid-bar), then after any region in the way
    guard let ph = L.playhead() else { throw HelperError("could not read the playhead") }
    var start = Double(ph.beat == 1 ? ph.bar : ph.bar + 1)
    let len = Double(max(1, lengthBars))
    let regions = L.regions(trackLabel: target.label, beatsPerBar: bpb).sorted { $0.start < $1.start }
    var moved = true
    while moved {
        moved = false
        for r in regions where r.start < start + len - 1e-6 && r.end > start + 1e-6 {
            start = r.end.rounded(.up)
            moved = true
        }
    }
    let bar = Int(start)
    log("playhead \(ph.bar).\(ph.beat), \(regions.count) region(s) on track, dropping at bar \(bar)")

    // 3. write the file
    let dir = FileManager.default.homeDirectoryForCurrentUser.appendingPathComponent("Music/NEO REDLINE/Dropped")
    try FileManager.default.createDirectory(at: dir, withIntermediateDirectories: true)
    let safe = title.replacingOccurrences(of: "/", with: "-").replacingOccurrences(of: ":", with: "-")
    let file = dir.appendingPathComponent((safe.isEmpty ? "NEO REDLINE" : safe) + ".mid")
    try midi.write(to: file)

    // 4. playhead to the drop bar, import (Logic puts it on a new track at the playhead)
    try L.setPlayhead(bar: bar)
    L.activate()
    try L.menu(["File", "Import", "MIDI File…"], async: true)
    guard L.waitFor(4, { ((attr(L.app, kAXWindowsAttribute) as? [AXUIElement]) ?? []).contains { str($0, kAXSubroleAttribute) == "AXDialog" || role($0) == "AXSheet" || find($0, maxDepth: 1, { role($0) == "AXSheet" }).count > 0 } }) else {
        throw HelperError("the Import dialog did not open")
    }
    log("import dialog open")
    sleep(0.4)
    L.activate()
    // only type when the Import dialog itself has keyboard focus, never into anything else
    guard L.waitFor(3, { L.importHasFocus() }) else {
        if let c = L.cancelButton() { _ = press(c) }
        throw HelperError("the Import dialog didn't get keyboard focus (is another app in front?)")
    }
    // open the Go To box with one keystroke (only while the Import dialog has focus) ...
    guard L.importHasFocus() else { throw HelperError("the Import dialog lost keyboard focus") }
    L.key(5, [.maskCommand, .maskShift])      // ⇧⌘G
    guard L.waitFor(3, { L.goToField() != nil }), let field = L.goToField() else {
        if let c = L.cancelButton() { _ = press(c) }
        throw HelperError("the Go To box didn't open")
    }
    // ... then fill and confirm it through Accessibility: no typing, so nothing can land in another app
    // fill all but the last character, then type that one for real so the box treats it as typed input
    let path = file.path
    AXUIElementSetAttributeValue(field, kAXValueAttribute as CFString, String(path.dropLast()) as CFString)
    sleep(0.3)
    log("go-to filled; focus=\(L.importHasFocus()) front=\(NSWorkspace.shared.frontmostApplication?.bundleIdentifier ?? "?")")
    guard L.importHasFocus() else {
        if let c = L.cancelButton() { _ = press(c) }
        throw HelperError("the Import dialog lost keyboard focus")
    }
    L.key(119)                                // End: caret to the end of the field
    L.type(String(path.last!))
    if !L.waitFor(3, { L.goToResolved() }) { log("go-to suggestion not seen") }
    sleep(0.4)
    if L.importHasFocus() { L.key(36) }       // Return: go to the file (selects it)
    guard L.waitFor(4, { L.importButton().map { str($0, kAXEnabledAttribute) == "1" } ?? false }), let ib = L.importButton() else {
        if let f = L.goToField() { AXUIElementPerformAction(f, kAXCancelAction as CFString) }
        sleep(0.3)
        if let c = L.cancelButton() { _ = press(c) }
        throw HelperError("the Import dialog didn't select the file")
    }
    log("pressing Import")
    DispatchQueue.global().async { _ = press(ib) }
    let labelsBefore = Set(before.map { $0.label })
    guard L.waitFor(6, { L.tracks().count > before.count }) else { throw HelperError("the import did not create a region") }
    sleep(0.4)
    guard let temp = L.tracks().first(where: { !labelsBefore.contains($0.label) }) else { throw HelperError("could not find the imported track") }
    log("imported onto temporary \(temp.label)")
    L.activate()

    // 5. move the region: cut from the temporary track, paste on the target at the playhead
    try L.menu(["Edit", "Cut"])
    guard let tgt = L.tracks().first(where: { $0.name == target.name && $0.index == target.index }), let f = tgt.focus, press(f) else {
        throw HelperError("could not select \(target.label) again")
    }
    sleep(0.3)
    try L.setPlayhead(bar: bar)
    try L.menu(["Edit", "Paste"])
    log("pasted")
    _ = L.waitFor(3, { L.regions(trackLabel: target.label, beatsPerBar: bpb).contains { abs($0.start - Double(bar)) < 0.01 } })

    // 6. remove the temporary track, but only if it is really empty
    if let t = L.tracks().first(where: { $0.label == temp.label }),
       L.regions(trackLabel: t.label, beatsPerBar: bpb).isEmpty, let tf = t.focus, press(tf) {
        sleep(0.3)
        try? L.menu(["Track", "Delete Track"])
        sleep(0.3)
    }
    if let tf = L.tracks().first(where: { $0.name == target.name })?.focus { _ = press(tf) }
    log("done: \(title) on \(target.label) at bar \(bar)")
}

// MARK: - app
final class AppDelegate: NSObject, NSApplicationDelegate {
    var handled = false
    func applicationWillFinishLaunching(_ n: Notification) {
        NSAppleEventManager.shared().setEventHandler(self, andSelector: #selector(handleURL(_:reply:)),
                                                     forEventClass: AEEventClass(kInternetEventClass), andEventID: AEEventID(kAEGetURL))
    }
    func applicationDidFinishLaunching(_ n: Notification) {
        let opts = [kAXTrustedCheckOptionPrompt.takeUnretainedValue() as String: true] as CFDictionary
        if !AXIsProcessTrustedWithOptions(opts) {
            log("not trusted yet")
            let a = NSAlert()
            a.messageText = "NEO REDLINE Helper needs Accessibility access"
            a.informativeText = "It places NEO // REDLINE's MIDI on Logic's timeline by using Logic's own menus.\n\nTurn on NEO REDLINE Helper in System Settings → Privacy & Security → Accessibility, then click DROP MIDI again."
            a.addButton(withTitle: "Open Settings")
            a.addButton(withTitle: "Cancel")
            NSApp.activate(ignoringOtherApps: true)
            if a.runModal() == .alertFirstButtonReturn {
                NSWorkspace.shared.open(URL(string: "x-apple.systempreferences:com.apple.preference.security?Privacy_Accessibility")!)
            }
            NSApp.terminate(nil)
            return
        }
        // launched without a URL (e.g. double-clicked): nothing to do
        DispatchQueue.main.asyncAfter(deadline: .now() + 2) { if !self.handled { NSApp.terminate(nil) } }
    }
    @objc func handleURL(_ event: NSAppleEventDescriptor, reply: NSAppleEventDescriptor) {
        handled = true
        guard let s = event.paramDescriptor(forKeyword: keyDirectObject)?.stringValue, let comps = URLComponents(string: s) else { NSApp.terminate(nil); return }
        let q = Dictionary(uniqueKeysWithValues: (comps.queryItems ?? []).map { ($0.name, $0.value ?? "") })
        var b64 = (q["midi"] ?? "").replacingOccurrences(of: "-", with: "+").replacingOccurrences(of: "_", with: "/")
        while b64.count % 4 != 0 { b64 += "=" }
        guard AXIsProcessTrusted() else { return }   // the alert in didFinishLaunching handles it
        guard let midi = Data(base64Encoded: b64) else { log("bad midi payload"); NSApp.terminate(nil); return }
        DispatchQueue.global().async {
            do { try drop(midi: midi, lengthBars: Int(q["len"] ?? "4") ?? 4, title: q["name"] ?? "NEO REDLINE") }
            catch {
                log("failed: \(error)")
                DispatchQueue.main.async {
                    let a = NSAlert()
                    a.messageText = "NEO // REDLINE couldn't drop the MIDI"
                    a.informativeText = "\(error)"
                    NSApp.activate(ignoringOtherApps: true)
                    a.runModal()
                }
            }
            DispatchQueue.main.async { NSApp.terminate(nil) }
        }
    }
}

AXUIElementSetMessagingTimeout(AXUIElementCreateSystemWide(), 2.5)
// never hang around: give up after a minute whatever happens
DispatchQueue.global().asyncAfter(deadline: .now() + 60) { log("watchdog: giving up after 60 s"); exit(1) }

let app = NSApplication.shared
let delegate = AppDelegate()
app.delegate = delegate
app.setActivationPolicy(.accessory)
app.run()
