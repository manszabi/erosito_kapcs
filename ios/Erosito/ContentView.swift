// Felület: be / ki, trigger figyelés, állapot, firmware-frissítés; beállítások (keresés, kézi cím, jelszó, az erősítő WiFi / MQTT / jelszó / IP-beállítása)
import SwiftUI
import UniformTypeIdentifiers

struct ContentView: View {
    @Environment(ErositoClient.self) private var client
    @Environment(\.scenePhase) private var scenePhase
    @State private var showSettings = false

    private var isOn: Bool { client.status?.isOn ?? false }

    var body: some View {
        NavigationStack {
            List {
                if let error = client.lastError {
                    Section {
                        Label(error, systemImage: "exclamationmark.triangle.fill").foregroundStyle(.red)
                    }
                }
                Section("Erősítő") {
                    HStack {
                        Image(systemName: "power.circle.fill")
                            .font(.largeTitle)
                            .foregroundStyle(isOn ? .green : .secondary)
                        Text(client.status == nil ? "Nincs kapcsolat" : (isOn ? "Bekapcsolva" : "Kikapcsolva"))
                            .font(.title2.bold())
                        Spacer()
                        if client.busy { ProgressView() }
                    }
                    HStack {
                        Button { Task { await client.setPower(true) } } label: {
                            Label("Be", systemImage: "power").frame(maxWidth: .infinity)
                        }
                        .buttonStyle(.borderedProminent).tint(.green)
                        .disabled(client.status?.isLatched == true || client.status?.isHot == true)   // mentett DC / táp hiba: csak a fizikai gomb; túlmelegedés: lehűlésig semmi
                        Button { Task { await client.setPower(false) } } label: {
                            Label("Ki", systemImage: "power").frame(maxWidth: .infinity)
                        }
                        .buttonStyle(.borderedProminent).tint(.red)
                    }
                    .controlSize(.large)
                    .disabled(client.status == nil || client.busy)
                    if client.status?.isLatched == true {
                        Label("Mentett DC / tápfeszültség-hiba: bekapcsolni csak az erősítő gombjával lehet (hosszú nyomás).",
                              systemImage: "hand.raised.fill")
                            .font(.callout).foregroundStyle(.red)
                    }
                    if client.status?.isHot == true {
                        Label("A hűtőborda túlmelegedett: bekapcsolni csak lehűlés után lehet.", systemImage: "thermometer.high")
                            .font(.callout).foregroundStyle(.red)
                    }
                    Toggle("Trigger figyelés", isOn: Binding(
                        get: { client.status?.triggerEnabled ?? false },
                        set: { newValue in Task { await client.setTrigger(newValue) } }))
                    .disabled(client.status == nil || client.busy)
                }
                if let s = client.status {
                    Section("Állapot") {
                        row("Trigger jel", s.trigger == "ON" ? "aktív" : "nincs")
                        if s.isLatched, let l = s.latched { row("Mentett súlyos hiba", l, alert: true) }
                        row("NTC áthidalva (RL2)", s.rl2 == "ON" ? "igen" : "nem")
                        if let spk = s.spk, !spk.isEmpty { row("Hangszórók", spk == "ON" ? "csatlakoztatva" : "leválasztva") }
                        if s.dc == "ON" { row("DC a hangszórókimeneten", "VAN", alert: true) }
                        if let l = s.railL, let r = s.railR, !l.isEmpty, !r.isEmpty {
                            row("Erősítő táp (bal / jobb)", "\(l == "ON" ? "OK" : "nincs") / \(r == "ON" ? "OK" : "nincs")",
                                alert: s.isOn && (l != "ON" || r != "ON"))
                        }
                        if s.hasTempSensor { row("Hűtőborda", tempText(s), alert: s.isHot) }
                        if s.hold == true { row("Áramszünet utáni várakozás", "folyamatban") }
                        row("Hiba", s.fault ?? "-", alert: (s.fault ?? "nincs") != "nincs")
                        row("Figyelmeztetés", s.warning ?? "-", alert: (s.warning ?? "nincs") != "nincs")
                        row("Üzemidő", s.onHours.map { String(format: "%.1f óra", $0) } ?? "-")
                        row("Bekapcsolások", s.onCount.map(String.init) ?? "-")
                        row("Hálózatkiesések", s.mainsLoss.map(String.init) ?? "-")
                        row("WiFi jel", s.rssi.map { "\($0) dBm" } ?? "-")
                        row("IP-cím", s.ip ?? client.host)
                        row("Alaplap", s.board ?? "-")
                        row("Firmware", s.fw ?? "-")
                    }
                    FirmwareSection()
                }
            }
            .navigationTitle("Erősítő")
            .toolbar {
                Button { showSettings = true } label: { Image(systemName: "gearshape") }
            }
            .sheet(isPresented: $showSettings) { SettingsView() }
            .refreshable { await client.refresh() }
        }
        .onChange(of: scenePhase, initial: true) { _, phase in
            if phase == .active { client.startPolling() } else { client.stopPolling() }
        }
        .onAppear { if client.host.isEmpty { showSettings = true } }
    }

    private func tempText(_ s: AmpStatus) -> String {
        if s.isHot { return "TÚLMELEGEDETT" }
        if let c = s.tempCoolS, c > 0 { return "hűl (még \((c + 59) / 60) perc)" }
        return "rendben"
    }

    private func row(_ title: String, _ value: String, alert: Bool = false) -> some View {
        LabeledContent(title) {
            Text(value).foregroundStyle(alert ? .red : .secondary)
        }
    }
}

private func ipField(_ title: String, _ text: Binding<String>) -> some View {
    TextField(title, text: text)
        .keyboardType(.numbersAndPunctuation)
        .textInputAutocapitalization(.never)
        .autocorrectionDisabled()
}

struct SettingsView: View {
    @Environment(ErositoClient.self) private var client
    @Environment(Discovery.self) private var discovery
    @Environment(\.dismiss) private var dismiss
    @State private var host = ""
    @State private var password = ""

    var body: some View {
        NavigationStack {
            Form {
                Section {
                    ForEach(discovery.devices) { device in
                        Button { host = device.host } label: {
                            HStack {
                                VStack(alignment: .leading) {
                                    Text(device.name)
                                    Text(device.host).font(.caption).foregroundStyle(.secondary)
                                }
                                Spacer()
                                if host == device.host { Image(systemName: "checkmark") }
                            }
                        }
                    }
                    if discovery.devices.isEmpty {
                        Text(discovery.searching ? "Keresés…" : "Nem található eszköz")
                            .foregroundStyle(.secondary)
                    }
                    Button("Keresés újra") { discovery.start() }
                } header: {
                    Text("Talált eszközök")
                } footer: {
                    Text("A telefon és az erősítő ugyanazon a WiFi-hálózaton legyen.")
                }
                Section("Kézi megadás") {
                    TextField("IP-cím vagy erosito.local", text: $host)
                        .keyboardType(.URL)
                        .textInputAutocapitalization(.never)
                        .autocorrectionDisabled()
                }
                Section {
                    SecureField("Weboldal jelszó", text: $password)
                } header: {
                    Text("Az app belépése")
                } footer: {
                    Text("Felhasználó: admin. Ugyanaz a jelszó, mint az erősítő weboldalán (a „Mentés” csak az appban tárolja; az erősítő jelszava lent változtatható).")
                }
                EspSettingsSections(appPassword: $password, host: $host)
            }
            .navigationTitle("Eszköz")
            .toolbar {
                ToolbarItem(placement: .cancellationAction) {
                    Button("Mégse") { dismiss() }
                }
                ToolbarItem(placement: .confirmationAction) {
                    Button("Mentés") {
                        client.configure(host: host.trimmingCharacters(in: .whitespaces), password: password)
                        dismiss()
                    }
                    .disabled(host.trimmingCharacters(in: .whitespaces).isEmpty)
                }
            }
            .onAppear {
                host = client.host
                password = client.password
                discovery.start()
            }
            .onDisappear { discovery.stop() }
        }
    }
}

/// Firmware-frissítés WiFi-n: .bin a Fájlok appból, feltöltés állapotsávval (mint az ESP weboldalán)
struct FirmwareSection: View {
    @Environment(ErositoClient.self) private var client
    @State private var importing = false
    @State private var file: (name: String, data: Data)?
    @State private var result: (ok: Bool, text: String)?

    private var uploading: Bool { client.uploadProgress != nil }

    var body: some View {
        Section {
            Button { importing = true } label: {
                Label(file == nil ? "Fájl kiválasztása (.bin)" : "Másik fájl…", systemImage: "doc.badge.arrow.up")
            }
            .disabled(uploading)
            if let file {
                LabeledContent(file.name) {
                    Text(ByteCountFormatter.string(fromByteCount: Int64(file.data.count), countStyle: .file)).foregroundStyle(.secondary)
                }
            }
            if let p = client.uploadProgress {
                ProgressView(value: min(p, 1)) {
                    Text(p < 1 ? "Feltöltés: \(Int(p * 100))%" : "Ellenőrzés és mentés…").font(.callout)
                }
                .tint(.green)
            }
            if let result {
                Label(result.text, systemImage: result.ok ? "checkmark.circle.fill" : "exclamationmark.triangle.fill")
                    .font(.callout).foregroundStyle(result.ok ? .green : .red)
            }
            Button { Task { await upload() } } label: {
                Label("Feltöltés és újraindítás", systemImage: "arrow.up.circle.fill").frame(maxWidth: .infinity)
            }
            .buttonStyle(.borderedProminent)
            .disabled(file == nil || uploading || client.status?.isOn == true)
            if client.status?.isOn == true, file != nil {
                Text("Előbb kapcsold ki az erősítőt.").font(.callout).foregroundStyle(.secondary)
            }
        } header: {
            Text("Firmware frissítése")
        } footer: {
            Text("Jelenlegi: \(client.status?.fw ?? "-"). A .bin fájl az Arduino IDE-ben: Vázlat → Lefordított bináris exportálása; az iPhone-on a Fájlok appból (pl. iCloud Drive) választható. Csak kikapcsolt erősítőnél; utána az erősítő újraindul, a relék kikapcsolva maradnak.")
        }
        .fileImporter(isPresented: $importing, allowedContentTypes: [.data]) { picked in
            guard case .success(let url) = picked else { return }
            load(url)
        }
    }

    private func load(_ url: URL) {
        let scoped = url.startAccessingSecurityScopedResource()
        defer { if scoped { url.stopAccessingSecurityScopedResource() } }
        guard let data = try? Data(contentsOf: url) else {
            file = nil; result = (false, "A fájl nem olvasható."); return
        }
        // ESP32 programkép: 0xE9 kezdőbájt, a 12. bájton a chip azonosítója (C3 = 5, S3 = 9)
        guard url.pathExtension.lowercased() == "bin", data.count > 64 * 1024, data.count < 3_400_000, data.first == 0xE9 else {
            file = nil; result = (false, "Ez nem ESP32 firmware (.bin): válaszd a lefordított bináris fájlt (nem a bootloader / partitions / merged fájlt)."); return
        }
        let chip = Int(data[data.startIndex + 12]) | Int(data[data.startIndex + 13]) << 8
        let board = client.status?.board ?? ""
        let want = board.contains("C3") ? 5 : board.contains("S3") ? 9 : -1
        if want >= 0, chip != want {
            file = nil
            result = (false, "Ez a fájl \(chip == 5 ? "ESP32-C3" : chip == 9 ? "ESP32-S3" : "más chip")-ra készült, az erősítőben \(board) van.")
            return
        }
        file = (url.lastPathComponent, data)
        result = nil
    }

    private func upload() async {
        guard let file else { return }
        result = nil
        let r = await client.uploadFirmware(file.data, filename: file.name)
        result = (r.ok, r.message)
        if r.ok { self.file = nil }
    }
}

/// Az erősítő (ESP) beállításai: ugyanazok és ugyanúgy, mint a weboldalon (normál és AP mód).
/// Az üresen hagyott mező nem változik; törlés csak kifejezett jelöléssel (Nyílt WiFi, MQTT kikapcsolása, DHCP).
struct EspSettingsSections: View {
    @Environment(ErositoClient.self) private var client
    @Binding var appPassword: String
    @Binding var host: String
    @State private var ssid = ""
    @State private var wifiPass = ""
    @State private var wifiOpen = false
    @State private var mqttUri = ""
    @State private var mqttUser = ""
    @State private var mqttPass = ""
    @State private var mqttOff = false
    @State private var webPass = ""
    @State private var ipMode = "keep"
    @State private var ip = ""
    @State private var gw = ""
    @State private var mask = ""
    @State private var dns = ""
    @State private var loaded = false   // a mezők az első állapotból töltődnek
    @State private var message: (ok: Bool, text: String)?

    var body: some View {
        Group {
            Section {
                TextField("Hálózat neve (SSID)", text: $ssid).textInputAutocapitalization(.never).autocorrectionDisabled()
                SecureField("Jelszó (üresen: nem változik)", text: $wifiPass).disabled(wifiOpen)
                Toggle("Nyílt WiFi (jelszó nélkül)", isOn: $wifiOpen)
            } header: {
                Text("Az erősítő WiFi-je")
            } footer: {
                Text("Más hálózatra váltáskor a telefont is tedd át arra, majd keresd meg újra az erősítőt. Hibás adatnál 30 s után AP módba lép (Erosito-XXXX).")
            }
            Section("MQTT (Home Assistant)") {
                TextField("Cím, pl. mqtt://192.168.1.10:1883", text: $mqttUri).keyboardType(.URL)
                    .textInputAutocapitalization(.never).autocorrectionDisabled().disabled(mqttOff)
                TextField("Felhasználó", text: $mqttUser).textInputAutocapitalization(.never).autocorrectionDisabled().disabled(mqttOff)
                SecureField("Jelszó (üresen: nem változik)", text: $mqttPass).disabled(mqttOff)
                Toggle("MQTT kikapcsolása", isOn: $mqttOff)
            }
            Section {
                SecureField("Új jelszó (legalább 8 karakter; üresen: nem változik)", text: $webPass)
            } header: {
                Text("Az erősítő weboldal-jelszava")
            } footer: {
                Text("Csere után az app automatikusan az új jelszót használja; a többi böngészőben újra be kell lépni.")
            }
            Section {
                Picker("IP-cím", selection: $ipMode) {
                    Text("Nem változik").tag("keep")
                    Text("DHCP (a router adja)").tag("dhcp")
                    Text("Fix IP").tag("fix")
                }
                if ipMode == "fix" {
                    ipField("Fix IP-cím", $ip)
                    ipField("Átjáró (router)", $gw)
                    ipField("Maszk (üresen: nem változik)", $mask)
                    ipField("DNS (üresen: nem változik)", $dns)
                }
                if let error = client.status?.ipError, !error.isEmpty {
                    Text("IP-hiba: \(error) – az erősítő DHCP-t használ.").font(.callout).foregroundStyle(.red)
                }
            } header: {
                Text("Az erősítő IP-címe")
            } footer: {
                Text("Jelenleg: \(client.status?.ipMode ?? "-"). Hibás fix IP-t az erősítő nem ment el.")
            }
            Section {
                Button { Task { await save() } } label: {
                    Label("Mentés az erősítőn", systemImage: "square.and.arrow.down").frame(maxWidth: .infinity)
                }
                .buttonStyle(.borderedProminent)
                .disabled(!loaded || client.busy)
                if let message {
                    Label(message.text, systemImage: message.ok ? "checkmark.circle.fill" : "exclamationmark.triangle.fill")
                        .font(.callout).foregroundStyle(message.ok ? .green : .red)
                }
            } footer: {
                Text("Az üresen hagyott mező nem változik (mint a weboldalon). A relék nem kapcsolnak; WiFi- vagy IP-változáskor az erősítő pár másodpercre lecsatlakozik.")
            }
        }
        .onChange(of: client.status?.power, initial: true) { _, _ in load() }
    }

    private func load() {
        guard !loaded, let s = client.status else { return }
        ssid = s.cfgSsid ?? ""
        mqttUri = s.cfgMqttUri ?? ""
        mqttUser = s.cfgMqttUser ?? ""
        ip = s.cfgIp ?? ""
        gw = s.cfgGw ?? ""
        mask = s.cfgMask ?? ""
        dns = s.cfgDns ?? ""
        ipMode = (s.cfgIp ?? "").isEmpty ? "dhcp" : "fix"
        loaded = true
    }

    private func save() async {
        var f: [(String, String)] = [("ssid", ssid), ("mqtt_uri", mqttUri), ("mqtt_user", mqttUser)]
        if wifiOpen { f.append(("open", "1")) } else if !wifiPass.isEmpty { f.append(("pass", wifiPass)) }
        if mqttOff { f.append(("mqtt_off", "1")) } else if !mqttPass.isEmpty { f.append(("mqtt_pass", mqttPass)) }
        if !webPass.isEmpty { f.append(("web_pass", webPass)) }
        if ipMode != "keep" { f.append(("ip_mode", ipMode)) }
        if ipMode == "fix" { f += [("ip", ip), ("gw", gw), ("mask", mask), ("dns", dns)] }
        let r = await client.saveConfig(f, newWebPass: webPass.isEmpty ? nil : webPass)   // hogy elfogadta-e (8–32 bájt), az erősítő válasza mondja meg
        message = (r.ok, r.message)
        if r.ok {
            wifiPass = ""; mqttPass = ""; webPass = ""; wifiOpen = false; mqttOff = false
        }
        appPassword = client.password
        host = client.host
    }
}
