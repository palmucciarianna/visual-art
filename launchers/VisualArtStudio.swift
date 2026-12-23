import AppKit
import SwiftUI

struct ProjectItem: Identifiable {
    let id: String
    let icon: String
    let langIcon: String
    let title: String
    let subtitle: String
    let accent: Color
    let isReady: () -> Bool
    let readyText: String
    let setupText: String
}

final class StudioViewModel: ObservableObject {
    @Published var statusText: String
    @Published var refreshTick: Int = 0
    @Published var runningId: String? = nil

    let repoRoot: String
    private let home = FileManager.default.homeDirectoryForCurrentUser.path

    init(repoRoot: String) {
        self.repoRoot = repoRoot
        self.statusText = "Root: \(repoRoot)"
    }

    var projects: [ProjectItem] {
        [
            ProjectItem(
                id: "bouquet_py",
                icon: "🌸",
                langIcon: "🐍",
                title: "Digital Bouquet — Python",
                subtitle: "Procedural Voxel Cloud & Streaming MP4/GIF",
                accent: Color(red: 1.0, green: 0.49, blue: 0.71),
                isReady: { FileManager.default.fileExists(atPath: "\(self.home)/.cache/uv-envs/digital-bouquet") },
                readyText: "● Ready",
                setupText: "○ Setup"
            ),
            ProjectItem(
                id: "bouquet_cpp",
                icon: "🌸",
                langIcon: "⚡",
                title: "Digital Bouquet — C++ / OpenGL 4.1",
                subtitle: "GPU Instanced Voxel Cubes & GLSL 4.10",
                accent: Color(red: 0.96, green: 0.45, blue: 0.71),
                isReady: { FileManager.default.isExecutableFile(atPath: "\(self.home)/.cache/cpp-builds/digital-bouquet/digital_bouquet") },
                readyText: "● Built",
                setupText: "○ Build"
            ),
            ProjectItem(
                id: "tree_py",
                icon: "🎄",
                langIcon: "🐍",
                title: "Christmas Tree — Python",
                subtitle: "ModernGL Real-Time 3D & Instanced Foliage",
                accent: Color(red: 0.18, green: 0.83, blue: 0.75),
                isReady: { FileManager.default.fileExists(atPath: "\(self.home)/.cache/uv-envs/christmas-tree") },
                readyText: "● Ready",
                setupText: "○ Setup"
            ),
            ProjectItem(
                id: "tree_cpp",
                icon: "🎄",
                langIcon: "⚡",
                title: "Christmas Tree — C++ / OpenGL 4.1",
                subtitle: "GPU Instanced Pine Needles, Ornaments & Snow",
                accent: Color(red: 0.20, green: 0.83, blue: 0.60),
                isReady: { FileManager.default.isExecutableFile(atPath: "\(self.home)/.cache/cpp-builds/christmas-tree/christmas_tree") },
                readyText: "● Built",
                setupText: "○ Build"
            ),
        ]
    }

    func openParentFolder() {
        NSWorkspace.shared.open(URL(fileURLWithPath: repoRoot))
        statusText = "Opened parent folder: \(repoRoot)"
    }

    func launch(_ item: ProjectItem) {
        runningId = item.id
        statusText = "Launching \(item.title)..."
        let root = repoRoot
        let homeDir = home

        DispatchQueue.global(qos: .userInitiated).async {
            let proc = Process()
            proc.executableURL = URL(fileURLWithPath: "/bin/zsh")
            var env = ProcessInfo.processInfo.environment
            let currentPath = env["PATH"] ?? "/usr/bin:/bin"
            env["PATH"] = "/opt/homebrew/bin:\(homeDir)/.local/bin:\(currentPath)"
            proc.environment = env

            let script: String
            switch item.id {
            case "bouquet_py":
                let venv = "\(homeDir)/.cache/uv-envs/digital-bouquet"
                let pdir = "\(root)/digital-bouquet/python"
                script = """
                if [ ! -d "\(venv)" ]; then "\(pdir)/setup_mac.sh"; fi
                cd "\(pdir)" && UV_PROJECT_ENVIRONMENT="\(venv)" uv run python main.py --quality preview
                if [ -f "\(pdir)/output/digital_bouquet_preview.mp4" ]; then
                  open "\(pdir)/output/digital_bouquet_preview.mp4"
                elif [ -f "\(pdir)/output/digital_bouquet_preview.gif" ]; then
                  qlmanage -p "\(pdir)/output/digital_bouquet_preview.gif" >/dev/null 2>&1
                else
                  open "\(pdir)/output"
                fi
                """
            case "bouquet_cpp":
                let bdir = "\(homeDir)/.cache/cpp-builds/digital-bouquet"
                let pdir = "\(root)/digital-bouquet/cpp-opengl"
                script = """
                if [ ! -x "\(bdir)/digital_bouquet" ]; then "\(pdir)/setup_mac.sh"; fi
                cd "\(bdir)" && ./digital_bouquet
                """
            case "tree_py":
                let venv = "\(homeDir)/.cache/uv-envs/christmas-tree"
                let pdir = "\(root)/christmas-tree/python"
                script = """
                if [ ! -d "\(venv)" ]; then "\(pdir)/setup_mac.sh"; fi
                cd "\(pdir)" && UV_PROJECT_ENVIRONMENT="\(venv)" uv run python main.py
                """
            case "tree_cpp":
                let bdir = "\(homeDir)/.cache/cpp-builds/christmas-tree"
                let pdir = "\(root)/christmas-tree/cpp-opengl"
                script = """
                if [ ! -x "\(bdir)/christmas_tree" ]; then "\(pdir)/setup_mac.sh"; fi
                cd "\(bdir)" && ./christmas_tree
                """
            default:
                script = "true"
            }

            proc.arguments = ["-lc", script]
            let errPipe = Pipe()
            proc.standardError = errPipe

            do {
                try proc.run()
                proc.waitUntilExit()
                let code = proc.terminationStatus
                let errData = errPipe.fileHandleForReading.readDataToEndOfFile()
                let errStr = String(data: errData, encoding: .utf8) ?? ""
                DispatchQueue.main.async {
                    self.runningId = nil
                    self.refreshTick += 1
                    if code == 0 {
                        self.statusText = "✓ Finished \(item.title) — back in visual-art/"
                    } else {
                        self.statusText = "⚠ Exited (\(code)): \(errStr.split(separator: "\n").last ?? "")"
                    }
                }
            } catch {
                DispatchQueue.main.async {
                    self.runningId = nil
                    self.statusText = "Error: \(error.localizedDescription)"
                }
            }
        }
    }
}

struct ContentView: View {
    @ObservedObject var vm: StudioViewModel

    var body: some View {
        ZStack {
            Color(red: 0.043, green: 0.059, blue: 0.090)
                .ignoresSafeArea()

            VStack(alignment: .leading, spacing: 14) {
                VStack(alignment: .leading, spacing: 4) {
                    Text("✨ VISUAL ART STUDIO")
                        .font(.system(size: 22, weight: .bold, design: .rounded))
                        .foregroundColor(.white)
                    Text("Procedural 3D Graphics  •  Python (🐍) & C++17 / OpenGL 4.1 (⚡)")
                        .font(.system(size: 12))
                        .foregroundColor(Color(white: 0.65))
                }
                .padding(.bottom, 4)

                ForEach(vm.projects) { item in
                    let ready = item.isReady()
                    HStack(spacing: 12) {
                        HStack(spacing: 2) {
                            Text(item.icon)
                                .font(.system(size: 24))
                            Text(item.langIcon)
                                .font(.system(size: 16))
                        }
                        .frame(width: 56, alignment: .leading)

                        VStack(alignment: .leading, spacing: 3) {
                            Text(item.title)
                                .font(.system(size: 14, weight: .semibold))
                                .foregroundColor(.white)
                            Text(item.subtitle)
                                .font(.system(size: 11))
                                .foregroundColor(Color(white: 0.62))
                        }

                        Spacer()

                        Text(ready ? item.readyText : item.setupText)
                            .font(.system(size: 11, weight: .semibold))
                            .foregroundColor(ready ? Color(red: 0.29, green: 0.87, blue: 0.50) : Color(red: 0.98, green: 0.75, blue: 0.14))
                            .frame(width: 62, alignment: .trailing)

                        Button(action: { vm.launch(item) }) {
                            Text(vm.runningId == item.id ? "Running..." : "Launch")
                                .font(.system(size: 12, weight: .bold))
                                .foregroundColor(Color(red: 0.05, green: 0.07, blue: 0.10))
                                .padding(.horizontal, 14)
                                .padding(.vertical, 7)
                                .background(item.accent)
                                .cornerRadius(8)
                        }
                        .buttonStyle(.plain)
                        .disabled(vm.runningId != nil)
                    }
                    .padding(.horizontal, 14)
                    .padding(.vertical, 11)
                    .background(Color(red: 0.082, green: 0.106, blue: 0.149))
                    .overlay(
                        RoundedRectangle(cornerRadius: 12)
                            .stroke(Color(red: 0.15, green: 0.19, blue: 0.26), lineWidth: 1)
                    )
                    .cornerRadius(12)
                }

                Spacer(minLength: 4)

                HStack {
                    Button(action: { vm.openParentFolder() }) {
                        Text("📂 Open visual-art Folder")
                            .font(.system(size: 12, weight: .semibold))
                            .foregroundColor(.white)
                            .padding(.horizontal, 12)
                            .padding(.vertical, 7)
                            .background(Color(red: 0.12, green: 0.16, blue: 0.23))
                            .cornerRadius(8)
                    }
                    .buttonStyle(.plain)

                    Spacer()

                    Button(action: { NSApp.terminate(nil) }) {
                        Text("Exit")
                            .font(.system(size: 12, weight: .medium))
                            .foregroundColor(Color(white: 0.85))
                            .padding(.horizontal, 14)
                            .padding(.vertical, 7)
                            .background(Color(red: 0.12, green: 0.16, blue: 0.23))
                            .cornerRadius(8)
                    }
                    .buttonStyle(.plain)
                }

                Text(vm.statusText)
                    .font(.system(size: 11))
                    .foregroundColor(Color(white: 0.50))
                    .lineLimit(1)
                    .truncationMode(.middle)
            }
            .padding(22)
        }
        .frame(width: 640, height: 500)
    }
}

@main
struct VisualArtStudioApp: App {
    init() {
        NSApplication.shared.setActivationPolicy(.regular)
        NSApplication.shared.activate(ignoringOtherApps: true)
    }

    var body: some Scene {
        let root = ProcessInfo.processInfo.environment["VISUAL_ART_ROOT"] ?? FileManager.default.currentDirectoryPath
        WindowGroup("Visual Art Studio") {
            ContentView(vm: StudioViewModel(repoRoot: root))
        }
        .windowStyle(.hiddenTitleBar)
        .windowResizability(.contentSize)
    }
}
