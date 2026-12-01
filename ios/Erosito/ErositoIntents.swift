// Siri, Parancsok app, Műveletgomb, Parancsok-widget: bekapcsolás, kikapcsolás, állapot
// (saját widget-bővítmény nincs: ingyenes Apple ID-s telepítésnél nem működne megbízhatóan;
//  a Parancsok app widgetjébe / a Főképernyőre ezek a parancsok tehetők ki)
import AppIntents
import Foundation

/// Az app beállításai (cím: UserDefaults, jelszó: Kulcskarika) alapján hívja az ESP-t
enum IntentRunner {
    private static let session: URLSession = {   // egy közös munkamenet (hívásonként új URLSession nem szabadulna fel)
        let config = URLSessionConfiguration.ephemeral
        config.timeoutIntervalForRequest = 5
        config.waitsForConnectivity = false
        return URLSession(configuration: config)
    }()

    static func call(_ path: String, body: String?) async throws -> Data {
        let host = ErositoClient.normalize(UserDefaults.standard.string(forKey: "host") ?? "")
        let password = Keychain.load(account: "web") ?? ""
        return try await ErositoAPI.request(host: host, password: password, path: path, body: body, session: session)
    }

    static func status() async throws -> AmpStatus {
        let decoder = JSONDecoder()
        decoder.keyDecodingStrategy = .convertFromSnakeCase
        let s = try decoder.decode(AmpStatus.self, from: try await call("/api/status", body: nil))
        guard s.power != nil else { throw ClientError.badResponse(200) }
        return s
    }

    static func describe(_ s: AmpStatus) -> String {
        var parts = [s.isOn ? "Az erősítő be van kapcsolva." : "Az erősítő ki van kapcsolva."]
        if s.isLatched { parts.append("Mentett DC / tápfeszültség-hiba: bekapcsolni csak a gombjával lehet.") }
        if s.isHot { parts.append("A hűtőborda túlmelegedett.") }
        else if let c = s.tempCoolS, c > 0 { parts.append("A hűtőborda hűl, még \((c + 59) / 60) perc.") }
        if let f = s.fault, f != "nincs", !f.isEmpty { parts.append("Hiba: \(f).") }
        return parts.joined(separator: " ")
    }

    static func message(_ error: Error) -> String {
        (error as? LocalizedError)?.errorDescription ?? error.localizedDescription
    }

    /// Be / ki parancs, majd a kapott állapot (a szabályok ugyanazok, mint a gombnál)
    static func power(_ on: Bool) async -> String {
        do {
            _ = try await call("/api/power", body: on ? "state=on" : "state=off")
        } catch {
            return message(error)
        }
        try? await Task.sleep(for: .milliseconds(800))
        guard let s = try? await status() else { return on ? "Bekapcsolás elküldve." : "Kikapcsolás elküldve." }
        if s.isOn == on { return on ? "Az erősítő bekapcsolt." : "Az erősítő kikapcsolt." }
        return on ? "A kérés elküldve, az erősítő még nem kapcsolt be (várakozás vagy tiltás). " + describe(s)
                  : "A kérés elküldve, a kikapcsolás folyamatban (a relé minimális ideje után)."
    }
}

struct PowerOnIntent: AppIntent {
    static let title: LocalizedStringResource = "Erősítő bekapcsolása"
    static var description: IntentDescription { IntentDescription("Bekapcsolja az erősítőt (mint a gomb vagy az app Be gombja).") }
    static var openAppWhenRun: Bool { false }

    func perform() async throws -> some IntentResult & ProvidesDialog {
        let text = await IntentRunner.power(true)
        return .result(dialog: "\(text)")
    }
}

struct PowerOffIntent: AppIntent {
    static let title: LocalizedStringResource = "Erősítő kikapcsolása"
    static var description: IntentDescription { IntentDescription("Kikapcsolja az erősítőt.") }
    static var openAppWhenRun: Bool { false }

    func perform() async throws -> some IntentResult & ProvidesDialog {
        let text = await IntentRunner.power(false)
        return .result(dialog: "\(text)")
    }
}

struct StatusIntent: AppIntent {
    static let title: LocalizedStringResource = "Erősítő állapota"
    static var description: IntentDescription { IntentDescription("Megmondja, be van-e kapcsolva az erősítő, és van-e hiba.") }
    static var openAppWhenRun: Bool { false }

    func perform() async throws -> some IntentResult & ReturnsValue<Bool> & ProvidesDialog {
        do {
            let s = try await IntentRunner.status()
            return .result(value: s.isOn, dialog: "\(IntentRunner.describe(s))")
        } catch {
            return .result(value: false, dialog: "\(IntentRunner.message(error))")
        }
    }
}

/// Siri-kifejezések és a Parancsok appban automatikusan megjelenő parancsok (a Siri magyarul nem beszél: angol kifejezések is)
struct ErositoShortcuts: AppShortcutsProvider {
    static var appShortcuts: [AppShortcut] {
        AppShortcut(intent: PowerOnIntent(),
                    phrases: ["\(.applicationName) bekapcsolása", "Kapcsold be: \(.applicationName)",
                              "Turn on \(.applicationName)", "Switch on \(.applicationName)"],
                    shortTitle: "Bekapcsolás", systemImageName: "power.circle.fill")
        AppShortcut(intent: PowerOffIntent(),
                    phrases: ["\(.applicationName) kikapcsolása", "Kapcsold ki: \(.applicationName)",
                              "Turn off \(.applicationName)", "Switch off \(.applicationName)"],
                    shortTitle: "Kikapcsolás", systemImageName: "power.circle")
        AppShortcut(intent: StatusIntent(),
                    phrases: ["\(.applicationName) állapota", "\(.applicationName) status"],
                    shortTitle: "Állapot", systemImageName: "info.circle")
    }
}
