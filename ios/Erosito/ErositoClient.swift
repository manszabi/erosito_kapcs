// Kapcsolat az ESP weboldalával: /api/status, /api/power, /api/trigger (Basic jelszó: admin / weboldal jelszó)
import Foundation
import Observation

/// Az ESP /api/status válasza (minden mező opcionális, így egy régebbi firmware sem okoz hibát)
struct AmpStatus: Decodable, Sendable {
    var power: String?
    var rl2: String?
    var spk: String?
    var dc: String?
    var railL: String?
    var railR: String?
    var latched: String?
    var temp: String?          // hűtőborda hőkapcsoló: "ON" = túlmelegedett, "OFF" = rendben, "" = nincs (AMP_PROTECTION false)
    var tempCoolS: Int?        // a lehűlés utáni várakozásból hátralévő másodpercek
    var fw: String?            // firmware verzió
    var trigger: String?
    var trigEnabled: Bool?
    var hold: Bool?
    var fault: String?
    var warning: String?
    var onHours: Double?
    var onCount: Int?
    var mainsLoss: Int?
    var faults: Int?
    var optoNow: Int?
    var rssi: Int?
    var wifi: String?
    var ip: String?
    var mqtt: String?
    var board: String?
    var ipMode: String?
    var ipError: String?
    var cfgIp: String?
    var cfgGw: String?
    var cfgMask: String?
    var cfgDns: String?

    var isOn: Bool { power == "ON" }
    /// Mentett DC / tápfeszültség-hiba: csak az erősítő fizikai gombja kapcsolhat be
    var isLatched: Bool { (latched ?? "nincs") != "nincs" && !(latched ?? "").isEmpty }
    var triggerEnabled: Bool { trigEnabled ?? false }
    var isHot: Bool { temp == "ON" }
    var hasTempSensor: Bool { !(temp ?? "").isEmpty }
}

enum ClientError: LocalizedError {
    case noHost, unauthorized, badResponse(Int), unreachable(String), rejected(String)

    var errorDescription: String? {
        switch self {
        case .noHost: "Nincs kiválasztott eszköz (fogaskerék ikon)."
        case .unauthorized: "Hibás jelszó."
        case .badResponse(let code): code == 200 ? "Hibás állapotválasz az eszköztől." : "Váratlan válasz az eszköztől (HTTP \(code))."
        case .unreachable(let host): "Az eszköz nem érhető el: \(host)"
        case .rejected(let text): text
        }
    }
}

@MainActor
@Observable
final class ErositoClient {
    private(set) var host: String
    private(set) var password: String
    private(set) var status: AmpStatus?
    private(set) var lastError: String?
    private(set) var busy = false
    private var pollTask: Task<Void, Never>?
    private var failures = 0                    // egymás utáni sikertelen lekérdezések
    private var quietUntil = Date.distantPast   // IP-váltás után az ESP pár másodpercig nem érhető el: ezt nem jelezzük hibaként
    private var actionErrorUntil = Date.distantPast   // egy parancs hibaüzenete ennyi ideig látszik (a sikeres lekérdezés nem törli)

    private let session: URLSession = {
        let config = URLSessionConfiguration.ephemeral
        config.timeoutIntervalForRequest = 4
        config.waitsForConnectivity = false
        return URLSession(configuration: config)
    }()

    init() {
        host = UserDefaults.standard.string(forKey: "host") ?? ""
        password = Keychain.load(account: "web") ?? ""
    }

    /// Eszköz és jelszó mentése (cím: UserDefaults, jelszó: Kulcskarika)
    func configure(host rawHost: String, password newPassword: String) {
        let newHost = Self.normalize(rawHost)
        host = newHost
        password = newPassword
        UserDefaults.standard.set(newHost, forKey: "host")
        Keychain.save(newPassword, account: "web")
        status = nil
        failures = 0
        Task { await refresh() }
    }

    /// "http://192.168.1.50/" -> "192.168.1.50": séma, útvonal és szóközök nélkül
    static func normalize(_ raw: String) -> String {
        var h = raw.trimmingCharacters(in: .whitespacesAndNewlines)
        for scheme in ["http://", "https://"] where h.lowercased().hasPrefix(scheme) { h = String(h.dropFirst(scheme.count)) }
        if let slash = h.firstIndex(of: "/") { h = String(h[..<slash]) }
        return h
    }

    /// Állapot lekérdezése 2 s-onként, amíg az app előtérben van
    func startPolling() {
        pollTask?.cancel()
        pollTask = Task { [weak self] in
            while !Task.isCancelled {
                await self?.refresh()
                try? await Task.sleep(for: .seconds(2))
            }
        }
    }

    func stopPolling() {
        pollTask?.cancel()
        pollTask = nil
    }

    func refresh() async {
        do {
            let data = try await request("/api/status", body: nil)
            let decoder = JSONDecoder()
            decoder.keyDecodingStrategy = .convertFromSnakeCase
            let decoded = try decoder.decode(AmpStatus.self, from: data)
            guard decoded.power != nil else { throw ClientError.badResponse(200) }   // üres / sérült válasz ne látsszon "Kikapcsolva"-nak
            status = decoded
            if Date() >= actionErrorUntil { lastError = nil }
            failures = 0
        } catch {
            if Date() < quietUntil { return }
            failures += 1
            if failures >= 3 { status = nil }   // ne mutasson elavult állapotot (pl. "Bekapcsolva"), ha az eszköz nem érhető el
            lastError = (error as? LocalizedError)?.errorDescription ?? error.localizedDescription
        }
    }

    /// Be / ki: ugyanazok a szabályok, mint a gombnál (minimális kikapcsolt idő, RL2 minimum, hibák)
    func setPower(_ on: Bool) async {
        await send("/api/power", body: on ? "state=on" : "state=off")
    }

    /// Trigger figyelés be / ki (az ESP elmenti)
    func setTrigger(_ enabled: Bool) async {
        await send("/api/trigger", body: enabled ? "enabled=1" : "enabled=0")
    }

    /// Az erősítő IP-címe: fix (ip + átjáró, maszk és DNS opcionális) vagy üres IP-vel DHCP.
    /// Hibás beállításnál az ESP DHCP-t használ. Siker esetén az app az új címre vált.
    func setNetworkIP(ip: String, gateway: String, mask: String, dns: String) async -> String {
        var form = URLComponents()
        form.queryItems = [URLQueryItem(name: "ip", value: ip), URLQueryItem(name: "gw", value: gateway),
                           URLQueryItem(name: "mask", value: mask), URLQueryItem(name: "dns", value: dns)]
        busy = true
        defer { busy = false }
        do {
            let data = try await request("/api/netip", body: form.percentEncodedQuery ?? "")
            struct Reply: Decodable { let ok: Bool; let mode: String; let ip: String; let error: String }
            let reply = try JSONDecoder().decode(Reply.self, from: data)
            quietUntil = Date().addingTimeInterval(15)   // az ESP ~1,5 s múlva bont, majd újracsatlakozik
            if reply.mode == "fix", !reply.ip.isEmpty {
                configure(host: reply.ip, password: password)
                return "Mentve: fix IP \(reply.ip). Az app erre a címre váltott."
            }
            if !reply.error.isEmpty { return "Hibás beállítás (\(reply.error)): az erősítő DHCP-t használ. Keresd meg újra." }
            return "Mentve: DHCP. Az új címet a keresés találja meg."
        } catch {
            return (error as? LocalizedError)?.errorDescription ?? error.localizedDescription
        }
    }

    private func send(_ path: String, body: String) async {
        busy = true
        defer { busy = false }
        do {
            _ = try await request(path, body: body)
            try? await Task.sleep(for: .milliseconds(300))
            await refresh()
        } catch {
            lastError = (error as? LocalizedError)?.errorDescription ?? error.localizedDescription
            actionErrorUntil = Date().addingTimeInterval(8)   // pl. "csak a gombbal": ne tűnjön el a következő lekérdezéssel
        }
    }

    private func request(_ path: String, body: String?) async throws -> Data {
        try await ErositoAPI.request(host: host, password: password, path: path, body: body, session: session)
    }
}

/// HTTP-kérés az ESP-hez (az app és a Siri / Parancsok közös kódja; nem a fő szálhoz kötött)
enum ErositoAPI {
    static func request(host: String, password: String, path: String, body: String?, session: URLSession) async throws -> Data {
        guard !host.isEmpty, let url = URL(string: "http://\(host)\(path)") else { throw ClientError.noHost }
        var req = URLRequest(url: url)
        let token = Data("admin:\(password)".utf8).base64EncodedString()
        req.setValue("Basic \(token)", forHTTPHeaderField: "Authorization")
        if let body {
            req.httpMethod = "POST"
            req.httpBody = Data(body.utf8)
            req.setValue("application/x-www-form-urlencoded", forHTTPHeaderField: "Content-Type")
        }
        let data: Data
        let response: URLResponse
        do {
            (data, response) = try await session.data(for: req)
        } catch {
            throw ClientError.unreachable(host)
        }
        guard let http = response as? HTTPURLResponse else { throw ClientError.badResponse(0) }
        if http.statusCode == 401 { throw ClientError.unauthorized }
        if http.statusCode == 409 { throw ClientError.rejected(String(decoding: data, as: UTF8.self)) }   // pl. mentett DC / táp hiba: csak gombbal
        guard http.statusCode == 200 else { throw ClientError.badResponse(http.statusCode) }
        return data
    }
}
