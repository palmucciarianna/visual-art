import AppKit
import SwiftUI

struct ProjectItem: Identifiable {
    let id: String
    let icon: String
    let langIcon: String
    let title: String
    let subtitle: String
    let accent: Color
    let uvEnv: String?
    let cppBuild: String?
    let cppDir: String?
    let cppExe: String?
    let pyDir: String?
    let pyArgs: String?

    var readyText: String { uvEnv != nil ? "● Ready" : "● Built" }
    var setupText: String { uvEnv != nil ? "○ Setup" : "○ Build" }

    func isReady(home: String) -> Bool {
        if let env = uvEnv {
            return FileManager.default.fileExists(atPath: "\(home)/.cache/uv-envs/\(env)")
        }
        if let b = cppBuild, let exe = cppExe {
            return FileManager.default.isExecutableFile(atPath: "\(home)/.cache/cpp-builds/\(b)/\(exe)")
        }
        return false
    }
}

final class StudioViewModel: ObservableObject {
    @Published var statusText: String
    @Published var refreshTick: Int = 0
    @Published var runningId: String? = nil

    let repoRoot: String
    let home = FileManager.default.homeDirectoryForCurrentUser.path

    init(repoRoot: String) {
        self.repoRoot = repoRoot
        self.statusText = "Root: \(repoRoot)"
    }

    let projects: [ProjectItem] = [
        ProjectItem(id: "bouquet_py", icon: "🌸", langIcon: "🐍", title: "Digital Bouquet — Python", subtitle: "Procedural Voxel Cloud & QuickLook GIF/MP4", accent: Color(red: 1.00, green: 0.49, blue: 0.71), uvEnv: "digital-bouquet", cppBuild: nil, cppDir: nil, cppExe: nil, pyDir: "digital-bouquet/python", pyArgs: "main.py --quality preview"),
        ProjectItem(id: "bouquet_cpp", icon: "🌸", langIcon: "⚡", title: "Digital Bouquet — C++ / OpenGL 4.1", subtitle: "GPU Instanced Voxel Cubes & GLSL 4.10", accent: Color(red: 0.96, green: 0.45, blue: 0.71), uvEnv: nil, cppBuild: "digital-bouquet", cppDir: "digital-bouquet/cpp-opengl", cppExe: "digital_bouquet", pyDir: nil, pyArgs: nil),
        ProjectItem(id: "tree_py", icon: "🎄", langIcon: "🐍", title: "Christmas Tree — Python", subtitle: "ModernGL Real-Time 3D & Instanced Foliage", accent: Color(red: 0.18, green: 0.83, blue: 0.75), uvEnv: "christmas-tree", cppBuild: nil, cppDir: nil, cppExe: nil, pyDir: "christmas-tree/python", pyArgs: "main.py"),
        ProjectItem(id: "tree_cpp", icon: "🎄", langIcon: "⚡", title: "Christmas Tree — C++ / OpenGL 4.1", subtitle: "GPU Instanced Pine Needles, Ornaments & Snow", accent: Color(red: 0.20, green: 0.83, blue: 0.60), uvEnv: nil, cppBuild: "christmas-tree", cppDir: "christmas-tree/cpp-opengl", cppExe: "christmas_tree", pyDir: nil, pyArgs: nil),
        ProjectItem(id: "ice_py", icon: "❄️", langIcon: "🐍", title: "Ice Flower — Python", subtitle: "ModernGL Crystalline Petals & Frozen Lake", accent: Color(red: 0.49, green: 0.83, blue: 0.99), uvEnv: "ice-flower", cppBuild: nil, cppDir: nil, cppExe: nil, pyDir: "ice-flower/python", pyArgs: "main.py"),
        ProjectItem(id: "ice_cpp", icon: "❄️", langIcon: "⚡", title: "Ice Flower — C++ / OpenGL 4.1", subtitle: "3D Faceted Ice Crystals & Fresnel Glow", accent: Color(red: 0.38, green: 0.65, blue: 0.98), uvEnv: nil, cppBuild: "ice-flower", cppDir: "ice-flower/cpp-opengl", cppExe: "ice_flower", pyDir: nil, pyArgs: nil),
        ProjectItem(id: "fw_py", icon: "🎆", langIcon: "🐍", title: "Fireworks — Python", subtitle: "ModernGL Night Sky, Skyline & Additive Trails", accent: Color(red: 0.98, green: 0.75, blue: 0.14), uvEnv: "fireworks", cppBuild: nil, cppDir: nil, cppExe: nil, pyDir: "fireworks/python", pyArgs: "main.py"),
        ProjectItem(id: "fw_cpp", icon: "🎆", langIcon: "⚡", title: "Fireworks — C++ / OpenGL 4.1", subtitle: "GPU Particle Bursts, Gravity & City Silhouette", accent: Color(red: 0.98, green: 0.57, blue: 0.24), uvEnv: nil, cppBuild: "fireworks", cppDir: "fireworks/cpp-opengl", cppExe: "fireworks", pyDir: nil, pyArgs: nil),
        ProjectItem(id: "rose_py", icon: "🌹", langIcon: "🐍", title: "Rose — Python", subtitle: "ModernGL 3D Crimson Petals & Velvet Shading", accent: Color(red: 0.96, green: 0.25, blue: 0.37), uvEnv: "rose", cppBuild: nil, cppDir: nil, cppExe: nil, pyDir: "rose/python", pyArgs: "main.py"),
        ProjectItem(id: "rose_cpp", icon: "🌹", langIcon: "⚡", title: "Rose — C++ / OpenGL 4.1", subtitle: "3D Parametric Rose, Stem, Leaves & Fresnel", accent: Color(red: 0.88, green: 0.11, blue: 0.28), uvEnv: nil, cppBuild: "rose", cppDir: "rose/cpp-opengl", cppExe: "rose", pyDir: nil, pyArgs: nil),
        ProjectItem(id: "garden_py", icon: "🌼", langIcon: "🐍", title: "Her Garden — Python", subtitle: "ModernGL Day/Night Cycle & Glowing Fireflies", accent: Color(red: 0.64, green: 0.90, blue: 0.21), uvEnv: "her-garden", cppBuild: nil, cppDir: nil, cppExe: nil, pyDir: "her-garden/python", pyArgs: "main.py"),
        ProjectItem(id: "garden_cpp", icon: "🌼", langIcon: "⚡", title: "Her Garden — C++ / OpenGL 4.1", subtitle: "Swaying Blossoms, Hills & Firefly Shaders", accent: Color(red: 0.52, green: 0.80, blue: 0.09), uvEnv: nil, cppBuild: "her-garden", cppDir: "her-garden/cpp-opengl", cppExe: "her_garden", pyDir: nil, pyArgs: nil),
        ProjectItem(id: "morph_py", icon: "🦋", langIcon: "🐍", title: "Ring / Butterfly — Python", subtitle: "ModernGL Shader Morphing & Stardust Glow", accent: Color(red: 0.75, green: 0.52, blue: 0.99), uvEnv: "ring-butterfly", cppBuild: nil, cppDir: nil, cppExe: nil, pyDir: "ring-butterfly/python", pyArgs: "main.py"),
        ProjectItem(id: "morph_cpp", icon: "🦋", langIcon: "⚡", title: "Ring / Butterfly — C++ / OpenGL 4.1", subtitle: "1,600+ GPU Morphing Particles", accent: Color(red: 0.66, green: 0.33, blue: 0.97), uvEnv: nil, cppBuild: "ring-butterfly", cppDir: "ring-butterfly/cpp-opengl", cppExe: "ring_butterfly", pyDir: nil, pyArgs: nil),
        ProjectItem(id: "ny2027_py", icon: "🏔️", langIcon: "🐍", title: "New Year 2027 — Python", subtitle: "Pygame Night Landscape, Reflections & Fireworks", accent: Color(red: 0.38, green: 0.75, blue: 0.99), uvEnv: "new-year-2027", cppBuild: nil, cppDir: nil, cppExe: nil, pyDir: "new-year-2027/python", pyArgs: "main.py"),
        ProjectItem(id: "ny2027_cpp", icon: "🏔️", langIcon: "⚡", title: "New Year 2027 — C++ / Raylib", subtitle: "Raylib Mountains, Ripples, Fireworks & 2027", accent: Color(red: 0.25, green: 0.60, blue: 0.95), uvEnv: nil, cppBuild: "new-year-2027", cppDir: "new-year-2027/cpp-raylib", cppExe: "new_year_2027", pyDir: nil, pyArgs: nil),
        ProjectItem(id: "bot_py", icon: "🌷", langIcon: "🐍", title: "Botanical Bouquet — Python", subtitle: "Pygame Growing Stems, Leaves, Buds & Roses", accent: Color(red: 0.98, green: 0.44, blue: 0.52), uvEnv: "botanical-bouquet", cppBuild: nil, cppDir: nil, cppExe: nil, pyDir: "botanical-bouquet/python", pyArgs: "main.py"),
        ProjectItem(id: "bot_cpp", icon: "🌷", langIcon: "⚡", title: "Botanical Bouquet — C++ / Raylib", subtitle: "Raylib Procedural Botanical Rose Bouquet", accent: Color(red: 0.90, green: 0.28, blue: 0.42), uvEnv: nil, cppBuild: "botanical-bouquet", cppDir: "botanical-bouquet/cpp-raylib", cppExe: "botanical_bouquet", pyDir: nil, pyArgs: nil),
    ]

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
            if let envName = item.uvEnv, let pyDir = item.pyDir, let pyArgs = item.pyArgs {
                let venv = "\(homeDir)/.cache/uv-envs/\(envName)"
                let pdir = "\(root)/\(pyDir)"
                let post = (item.id == "bouquet_py") ? """
                \nif [ -f "\(pdir)/output/digital_bouquet_preview.mp4" ]; then open "\(pdir)/output/digital_bouquet_preview.mp4"; elif [ -f "\(pdir)/output/digital_bouquet_preview.gif" ]; then qlmanage -p "\(pdir)/output/digital_bouquet_preview.gif" >/dev/null 2>&1; fi
                """ : ""
                script = """
                if [ ! -d "\(venv)" ]; then "\(pdir)/setup_mac.sh"; fi
                cd "\(pdir)" && UV_PROJECT_ENVIRONMENT="\(venv)" uv run python \(pyArgs)\(post)
                """
            } else if let bName = item.cppBuild, let exe = item.cppExe, let cDir = item.cppDir {
                let bdir = "\(homeDir)/.cache/cpp-builds/\(bName)"
                let pdir = "\(root)/\(cDir)"
                script = """
                if [ ! -x "\(bdir)/\(exe)" ]; then "\(pdir)/setup_mac.sh"; fi
                cd "\(bdir)" && ./\(exe)
                """
            } else {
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

            VStack(alignment: .leading, spacing: 12) {
                VStack(alignment: .leading, spacing: 4) {
                    Text("✨ VISUAL ART STUDIO")
                        .font(.system(size: 22, weight: .bold, design: .rounded))
                        .foregroundColor(.white)
                    Text("9 Procedural 3D & 2D Projects  •  Python (🐍) & C++17 (⚡)")
                        .font(.system(size: 12))
                        .foregroundColor(Color(white: 0.65))
                }
                .padding(.bottom, 2)

                ScrollView {
                    VStack(spacing: 8) {
                        ForEach(vm.projects) { item in
                            let ready = item.isReady(home: vm.home)
                            HStack(spacing: 12) {
                                HStack(spacing: 2) {
                                    Text(item.icon)
                                        .font(.system(size: 23))
                                    Text(item.langIcon)
                                        .font(.system(size: 15))
                                }
                                .frame(width: 52, alignment: .leading)

                                VStack(alignment: .leading, spacing: 2) {
                                    Text(item.title)
                                        .font(.system(size: 13.5, weight: .semibold))
                                        .foregroundColor(.white)
                                    Text(item.subtitle)
                                        .font(.system(size: 11))
                                        .foregroundColor(Color(white: 0.62))
                                }

                                Spacer()

                                Text(ready ? item.readyText : item.setupText)
                                    .font(.system(size: 11, weight: .semibold))
                                    .foregroundColor(ready ? Color(red: 0.29, green: 0.87, blue: 0.50) : Color(red: 0.98, green: 0.75, blue: 0.14))
                                    .frame(width: 60, alignment: .trailing)

                                Button(action: { vm.launch(item) }) {
                                    Text(vm.runningId == item.id ? "Running..." : "Launch")
                                        .font(.system(size: 12, weight: .bold))
                                        .foregroundColor(Color(red: 0.05, green: 0.07, blue: 0.10))
                                        .padding(.horizontal, 14)
                                        .padding(.vertical, 6)
                                        .background(item.accent)
                                        .cornerRadius(8)
                                }
                                .buttonStyle(.plain)
                                .disabled(vm.runningId != nil)
                            }
                            .padding(.horizontal, 14)
                            .padding(.vertical, 10)
                            .background(Color(red: 0.082, green: 0.106, blue: 0.149))
                            .overlay(
                                RoundedRectangle(cornerRadius: 12)
                                    .stroke(Color(red: 0.15, green: 0.19, blue: 0.26), lineWidth: 1)
                            )
                            .cornerRadius(12)
                        }
                    }
                    .padding(.trailing, 4)
                }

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
        .frame(width: 660, height: 640)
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
