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
    var cfgSsid: String?
    var cfgMqttUri: String?
    var cfgMqttUser: String?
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
    private(set) var uploadProgress: Double?    // firmware-feltöltés 0...1 (nil: nem fut)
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
        host = Self.normalize(UserDefaults.standard.string(forKey: "host") ?? "")   // régi, "%en0" zónás mentett cím javítása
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
    nonisolated static func normalize(_ raw: String) -> String {
        var h = raw.trimmingCharacters(in: .whitespacesAndNewlines)
        for scheme in ["http://", "https://"] where h.lowercased().hasPrefix(scheme) { h = String(h.dropFirst(scheme.count)) }
        if let slash = h.firstIndex(of: "/") { h = String(h[..<slash]) }
        h = h.replacingOccurrences(of: "%[^:]*", with: "", options: .regularExpression)   // IPv4 zóna (pl. "%en0") nélkül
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
        if uploadProgress != nil { return }   // feltöltés közben az ESP elfoglalt: nincs lekérdezés (ne tűnjön el az állapot)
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

    /// Firmware-frissítés WiFi-n: a .bin feltöltése az ESP /update címére (mint a weboldalon), állapotsávval.
    /// Az ESP csak kikapcsolt erősítőnél fogadja el; siker után újraindul, a relék KI maradnak.
    func uploadFirmware(_ data: Data, filename: String) async -> (ok: Bool, message: String) {
        guard !host.isEmpty, let url = URL(string: "http://\(host)/update") else { return (false, ClientError.noHost.errorDescription ?? "") }
        let boundary = "erosito-\(UUID().uuidString)"
        var body = Data()
        body.append(Data("--\(boundary)\r\nContent-Disposition: form-data; name=\"fw\"; filename=\"\(filename.replacingOccurrences(of: "\"", with: ""))\"\r\n".utf8))
        body.append(Data("Content-Type: application/octet-stream\r\n\r\n".utf8))
        body.append(data)
        body.append(Data("\r\n--\(boundary)--\r\n".utf8))
        var req = URLRequest(url: url)
        req.httpMethod = "POST"
        req.setValue("multipart/form-data; boundary=\(boundary)", forHTTPHeaderField: "Content-Type")
        req.setValue("Basic \(Data("admin:\(password)".utf8).base64EncodedString())", forHTTPHeaderField: "Authorization")
        let config = URLSessionConfiguration.ephemeral
        config.timeoutIntervalForRequest = 60   // a feltöltés végén az ESP ellenőrzi és menti a programot
        let uploadSession = URLSession(configuration: config)
        defer { uploadSession.finishTasksAndInvalidate() }
        let delegate = UploadProgressDelegate { p in Task { @MainActor [weak self] in if self?.uploadProgress != nil { self?.uploadProgress = p } } }
        uploadProgress = 0
        busy = true
        defer { busy = false; uploadProgress = nil }
        do {
            let (reply, response) = try await uploadSession.upload(for: req, from: body, delegate: delegate)
            let code = (response as? HTTPURLResponse)?.statusCode ?? 0
            let text = Self.pageText(String(decoding: reply, as: UTF8.self))
            switch code {
            case 200:
                quietUntil = Date().addingTimeInterval(30)   // újraindulás: pár másodpercig nem érhető el
                let size = ByteCountFormatter.string(fromByteCount: Int64(data.count), countStyle: .file)
                return (true, "Sikeres feltöltés (\(size)): az erősítő újraindul, a relék kikapcsolva maradnak; pár másodperc múlva újra elérhető.")
            case 401: return (false, ClientError.unauthorized.errorDescription ?? "")
            case 404: return (false, "Ebben a firmware-ben nincs WiFi-s frissítés (WIFI_OTA).")
            default: return (false, text.isEmpty ? "Sikertelen (HTTP \(code))." : text)
            }
        } catch {
            return (false, "A kapcsolat megszakadt: a régi program fut tovább. Próbáld újra.")
        }
    }

    /// Az ESP válaszoldalának szövege (az első bekezdés, HTML-jelölők nélkül)
    static func pageText(_ html: String) -> String {
        guard let a = html.range(of: "<p>"), let b = html.range(of: "</p>", range: a.upperBound..<html.endIndex) else { return "" }
        return String(html[a.upperBound..<b.lowerBound])
            .replacingOccurrences(of: "<[^>]+>", with: "", options: .regularExpression)
            .trimmingCharacters(in: .whitespacesAndNewlines)
    }

    /// Trigger figyelés be / ki (az ESP elmenti)
    func setTrigger(_ enabled: Bool) async {
        await send("/api/trigger", body: enabled ? "enabled=1" : "enabled=0")
    }

    /// Az erősítő beállításai (WiFi, MQTT, weboldal-jelszó, IP): ugyanaz a mentés, mint a weboldalon (/api/config).
    /// Az üresen hagyott mező nem változik. Siker esetén az app az új jelszót / fix IP-t használja.
    func saveConfig(_ fields: [(String, String)], newWebPass: String?) async -> (ok: Bool, message: String) {
        let body = (fields + [("json", "1")]).map { "\($0.0)=\(Self.formEncode($0.1))" }.joined(separator: "&")
        busy = true
        defer { busy = false }
        do {
            let data = try await request("/api/config", body: body)
            struct Reply: Decodable {
                let ok: Bool; let changed: Bool; let wifi: Bool; let webPass: Bool; let ipMode: String; let ip: String; let msg: String
                enum CodingKeys: String, CodingKey { case ok, changed, wifi, webPass = "web_pass", ipMode = "ip_mode", ip, msg }
            }
            let reply = try JSONDecoder().decode(Reply.self, from: data)
            var newHost = host
            if reply.ipMode == "fix", !reply.ip.isEmpty, reply.ip != host { newHost = reply.ip }
            let switched = newHost != host
            if reply.wifi { quietUntil = Date().addingTimeInterval(15) }   // az ESP ~1,5 s múlva bont, majd újracsatlakozik
            if reply.webPass, let newWebPass {
                configure(host: newHost, password: newWebPass)
            } else if switched {
                configure(host: newHost, password: password)
            }
            var text = reply.msg
            if switched { text += " Az app az új címre vált: \(newHost)." }
            if reply.wifi && reply.ipMode == "dhcp" { text += " Ha más hálózatra került, keresd meg újra." }
            return (reply.ok, text)
        } catch {
            return (false, (error as? LocalizedError)?.errorDescription ?? error.localizedDescription)
        }
    }

    /// x-www-form-urlencoded érték: csak betű, szám és -._~ marad, minden más (& = + szóköz, ékezet) kódolva
    nonisolated static func formEncode(_ value: String) -> String {
        var allowed = CharacterSet.alphanumerics.intersection(CharacterSet(charactersIn: "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789"))
        allowed.insert(charactersIn: "-._~")
        return value.addingPercentEncoding(withAllowedCharacters: allowed) ?? ""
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

/// A feltöltés haladása (URLSession hívja a saját szálán)
final class UploadProgressDelegate: NSObject, URLSessionTaskDelegate, @unchecked Sendable {
    private let onProgress: @Sendable (Double) -> Void
    init(_ onProgress: @escaping @Sendable (Double) -> Void) { self.onProgress = onProgress }
    func urlSession(_ session: URLSession, task: URLSessionTask, didSendBodyData bytesSent: Int64,
                    totalBytesSent: Int64, totalBytesExpectedToSend: Int64) {
        guard totalBytesExpectedToSend > 0 else { return }
        onProgress(Double(totalBytesSent) / Double(totalBytesExpectedToSend))
    }
}
