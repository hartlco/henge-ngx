import SwiftUI
import AVFAudio

/// Permission belongs to iPadOS. The switch belongs to this running Mac only.
/// Never start the hardware until the guest has started its capture stream.
@MainActor
final class GuestMicrophone: ObservableObject {
    @Published private(set) var enabled = false
    @Published private(set) var capturing = false
    @Published private(set) var requesting = false
    @Published var failure: String?
    private var permissionTicket = 0
    private var token: UInt64 = 0
    private var engine: AVAudioEngine?
    private var watching: Task<Void, Never>?
    private var changedSession = false

    var status: String {
        if requesting { return "Waiting for microphone permission" }
        if capturing { return "Sharing microphone audio with this Mac" }
        if enabled { return "Ready when macOS requests audio" }
        return "Off. The Mac receives silence."
    }

    func toggle() {
        if enabled || requesting { disable(); return }
        guard hv_audio_mic_state() != 0 else {
            failure = "Start the Mac with Mac audio output enabled. An older saved session may need a full shutdown and start."
            return
        }
        permissionTicket += 1
        let ticket = permissionTicket
        requesting = true
        AVAudioApplication.requestRecordPermission { [weak self] granted in
            Task { @MainActor in
                guard let self, ticket == self.permissionTicket else { return }
                self.requesting = false
                guard granted else {
                    self.failure = "Allow henge-ngx to use the microphone in Settings → Privacy & Security → Microphone."
                    return
                }
                self.enabled = true
                self.watching = Task { @MainActor [weak self] in
                    while !Task.isCancelled {
                        self?.update()
                        try? await Task.sleep(nanoseconds: 200_000_000)
                    }
                }
            }
        }
    }

    func disable() {
        permissionTicket += 1
        requesting = false
        enabled = false
        watching?.cancel()
        watching = nil
        stopCapture()
    }

    private func update() {
        guard enabled else { return }
        guard UIApplication.shared.applicationState == .active else {
            stopCapture()
            return
        }
        switch hv_audio_mic_state() {
        case 0: disable()
        case 2:
            if engine?.isRunning == true { return }
            stopCapture()
            do { try startCapture() }
            catch {
                disable()
                failure = "Microphone unavailable. " + error.localizedDescription
            }
        default: stopCapture()
        }
    }

    // Create the audio tap off the main actor's isolation. Core Audio calls it
    // on its own thread. The C side copies samples before the block returns.
    private nonisolated static func inputTap(_ token: UInt64) -> AVAudioNodeTapBlock {
        { buffer, _ in
            guard let samples = buffer.floatChannelData?[0] else { return }
            hv_audio_mic_samples(token, samples, buffer.frameLength, buffer.format.sampleRate)
        }
    }

    private func startCapture() throws {
        let session = AVAudioSession.sharedInstance()
        try session.setCategory(.playAndRecord, mode: .default, options: [.mixWithOthers, .defaultToSpeaker])
        changedSession = true
        try session.setActive(true)
        let audio = AVAudioEngine()
        let input = audio.inputNode
        let format = input.outputFormat(forBus: 0)
        guard format.sampleRate > 0, format.channelCount > 0,
              format.commonFormat == .pcmFormatFloat32, !format.isInterleaved else {
            throw NSError(domain: "HengeAudio", code: 1, userInfo: [
                NSLocalizedDescriptionKey: "No usable microphone is connected."])
        }
        token = hv_audio_mic_begin()
        guard token != 0 else { stopCapture(); return }
        input.installTap(onBus: 0, bufferSize: 512, format: nil, block: Self.inputTap(token))
        engine = audio
        audio.prepare()
        try audio.start()
        capturing = true
        HengeLog.log("microphone", "capture active at \(Int(format.sampleRate)) Hz")
    }

    private func stopCapture() {
        if token != 0 {
            hv_audio_mic_end(token)
            token = 0
        }
        if let engine {
            engine.inputNode.removeTap(onBus: 0)
            engine.stop()
            self.engine = nil
            HengeLog.log("microphone", "capture stopped")
        }
        if capturing { capturing = false }
        if changedSession {
            let session = AVAudioSession.sharedInstance()
            try? session.setCategory(.playback, mode: .default, options: [.mixWithOthers])
            try? session.setActive(true)
            changedSession = false
        }
    }
}
