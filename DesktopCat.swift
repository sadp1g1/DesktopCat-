import AppKit

enum Config {
    static let walkSpeed: CGFloat = 45
    static let runSpeed: CGFloat = 190
    static let gravity: CGFloat = 1800
    static let dockSnapDistance: CGFloat = 40
    static let shakeDistance: CGFloat = 22
    static let shakeTurns = 3
    static let shakeWindow: TimeInterval = 1
    static let pounceTime: TimeInterval = 0.38
    static let spriteW = 44
    static let spriteH = 32
    static let padX = 12
    static let padTop = 18
    static let headroom = 12
    static let canvasW = spriteW + padX * 2
    static let canvasH = spriteH + padTop
}

typealias Palette = [Character: UInt32]

struct Layer {
    let x: Int
    let y: Int
    let rows: [[Character]]

    init(x: Int, y: Int, _ art: String) {
        self.x = x
        self.y = y
        self.rows = art.split(separator: "\n").map { Array($0) }
    }
}

enum Eyes { case open, closed, happy, wide }

struct Frame {
    let body: Layer
    let scarf: Layer?
    let scarfX: Int
    let scarfY: Int
    let headX: Int
    let headY: Int
    let eyes: Eyes
}

struct Coat {
    let id: String
    let name: String
    let palette: Palette
}

struct Hat {
    let id: String
    let name: String
    let front: Layer?
    let back: Layer?
    let palette: Palette
    let showsScarf: Bool
}

struct Canvas {
    var pixels = [UInt8](repeating: 0, count: Config.canvasW * Config.canvasH * 4)

    mutating func draw(_ layer: Layer, _ palette: Palette, x: Int = 0, y: Int = 0) {
        for (j, row) in layer.rows.enumerated() {
            let py = y + layer.y + j + Config.padTop
            guard py >= 0 && py < Config.canvasH else { continue }
            for (i, symbol) in row.enumerated() {
                let px = x + layer.x + i + Config.padX
                guard px >= 0 && px < Config.canvasW, let color = palette[symbol] else { continue }
                let k = (py * Config.canvasW + px) * 4
                pixels[k] = UInt8((color >> 16) & 0xFF)
                pixels[k + 1] = UInt8((color >> 8) & 0xFF)
                pixels[k + 2] = UInt8(color & 0xFF)
                pixels[k + 3] = 255
            }
        }
    }

    func makeImage() -> CGImage {
        let provider = CGDataProvider(data: Data(pixels) as CFData)!
        return CGImage(width: Config.canvasW, height: Config.canvasH,
                       bitsPerComponent: 8, bitsPerPixel: 32,
                       bytesPerRow: Config.canvasW * 4,
                       space: CGColorSpace(name: CGColorSpace.sRGB)!,
                       bitmapInfo: CGBitmapInfo(rawValue: CGImageAlphaInfo.premultipliedLast.rawValue),
                       provider: provider, decode: nil, shouldInterpolate: false,
                       intent: .defaultIntent)!
    }
}

func render(_ frame: Frame, coat: Coat, hat: Hat) -> CGImage {
    var canvas = Canvas()
    if let back = hat.back {
        canvas.draw(back, hat.palette, x: frame.headX, y: frame.headY)
    }
    canvas.draw(frame.body, coat.palette)
    if hat.showsScarf, let scarf = frame.scarf {
        canvas.draw(scarf, coat.palette, x: frame.scarfX, y: frame.scarfY)
    }
    let head: Layer
    switch frame.eyes {
    case .open: head = hat.front == nil ? Art.headOpenEars : Art.headOpen
    case .closed: head = hat.front == nil ? Art.headClosedEars : Art.headClosed
    case .happy: head = hat.front == nil ? Art.headHappyEars : Art.headHappy
    case .wide: head = hat.front == nil ? Art.headWideEars : Art.headWide
    }
    canvas.draw(head, coat.palette, x: frame.headX, y: frame.headY)
    if let front = hat.front {
        canvas.draw(front, hat.palette, x: frame.headX, y: frame.headY)
    }
    return canvas.makeImage()
}

struct ShakeAxis {
    private var extreme: CGFloat?
    private var direction: CGFloat = 0

    mutating func turned(_ value: CGFloat) -> Bool {
        guard let last = extreme else {
            extreme = value
            return false
        }
        if direction == 0 {
            if abs(value - last) >= Config.shakeDistance {
                direction = value > last ? 1 : -1
                extreme = value
            }
            return false
        }
        if (value - last) * direction > 0 {
            extreme = value
            return false
        }
        if (last - value) * direction >= Config.shakeDistance {
            direction = -direction
            extreme = value
            return true
        }
        return false
    }
}

struct ShakeDetector {
    private var horizontal = ShakeAxis()
    private var vertical = ShakeAxis()
    private var turns: [TimeInterval] = []

    mutating func add(_ point: NSPoint, at time: TimeInterval) -> Bool {
        let turnedX = horizontal.turned(point.x)
        let turnedY = vertical.turned(point.y)
        if turnedX || turnedY { turns.append(time) }
        turns.removeAll { time - $0 > Config.shakeWindow }
        return turns.count >= Config.shakeTurns
    }

    mutating func reset() { self = ShakeDetector() }
}

final class CatView: NSView {
    weak var cat: Cat?
    private var grabOffset = NSPoint.zero
    private var grabStart = NSPoint.zero
    private var dragged = false

    override func acceptsFirstMouse(for event: NSEvent?) -> Bool { true }

    override func draw(_ dirtyRect: NSRect) {
        guard let cat = cat, let ctx = NSGraphicsContext.current?.cgContext else { return }
        ctx.clear(bounds)
        let s = cat.scale
        let rect = CGRect(x: 0, y: 0, width: CGFloat(Config.canvasW) * s,
                          height: CGFloat(Config.canvasH) * s)
        ctx.interpolationQuality = .none
        ctx.saveGState()
        if !cat.facingRight {
            ctx.translateBy(x: rect.width, y: 0)
            ctx.scaleBy(x: -1, y: 1)
        }
        ctx.draw(cat.currentImage, in: rect)
        ctx.restoreGState()

        guard let symbol = cat.floatingSymbol else { return }
        let p = cat.floatingProgress
        let color = symbol == "z" ? NSColor.white : NSColor.systemPink
        let shadow = NSShadow()
        shadow.shadowColor = NSColor.black.withAlphaComponent(0.5 * (1 - p))
        shadow.shadowBlurRadius = 2
        let text = NSAttributedString(string: symbol, attributes: [
            .font: NSFont.boldSystemFont(ofSize: 7 * s),
            .foregroundColor: color.withAlphaComponent(1 - p),
            .shadow: shadow,
        ])
        let anchor = cat.headTop
        let x = cat.facingRight ? anchor.x : rect.width - anchor.x
        text.draw(at: NSPoint(x: x - text.size().width / 2, y: anchor.y + p * 8 * s))
    }

    override func mouseDown(with event: NSEvent) {
        guard let window = window else { return }
        let mouse = NSEvent.mouseLocation
        grabStart = mouse
        grabOffset = NSPoint(x: mouse.x - window.frame.minX, y: mouse.y - window.frame.minY)
        dragged = false
    }

    override func mouseDragged(with event: NSEvent) {
        let mouse = NSEvent.mouseLocation
        if !dragged && hypot(mouse.x - grabStart.x, mouse.y - grabStart.y) < 4 { return }
        dragged = true
        cat?.hold(windowOrigin: NSPoint(x: mouse.x - grabOffset.x, y: mouse.y - grabOffset.y))
    }

    override func mouseUp(with event: NSEvent) {
        if dragged { cat?.drop() } else { cat?.pet() }
    }

    override func rightMouseDown(with event: NSEvent) {
        guard let menu = cat?.menu else { return }
        NSMenu.popUpContextMenu(menu, with: event, for: self)
    }
}

@MainActor
final class Cat: NSObject {
    enum State { case sit, happy, sleep, walk, run, held, fall, stalk, pounce, pin }

    private let window: NSPanel
    private let view = CatView()
    private let defaults = UserDefaults.standard
    private var imageCache: [String: CGImage] = [:]
    private var timer: Timer?
    private var lastTick = ProcessInfo.processInfo.systemUptime

    private var coat = Art.coats[0]
    private var hat = Art.hats[0]
    private var state: State = .sit
    private var stateTime: TimeInterval = 0
    private var stateLimit: TimeInterval = 3
    private var position = NSPoint.zero
    private var targetX: CGFloat = 0
    private var fallSpeed: CGFloat = 0
    private var perched = false
    private var runAfterLanding = false
    private var timerFps: Double = 0

    private var playEnabled = true
    private var shake = ShakeDetector()
    private var lastShake: TimeInterval = -10
    private var pounces = 0
    private var caught = false
    private var returning = false
    private var homeX: CGFloat = 0
    private var pounceFrom: CGFloat = 0
    private var pounceTo: CGFloat = 0
    private var hop: CGFloat = 0

    private(set) var scale: CGFloat = 3
    private(set) var facingRight = true
    private(set) var floatingSymbol: String?
    private(set) var floatingProgress: CGFloat = 0

    let menu = NSMenu()
    private let coatMenu = NSMenu()
    private let hatMenu = NSMenu()
    private let sizeMenu = NSMenu()
    private var playItem: NSMenuItem?

    private var width: CGFloat { CGFloat(Config.spriteW) * scale }
    private var height: CGFloat { CGFloat(Config.spriteH) * scale }
    private var windowOrigin: NSPoint {
        NSPoint(x: position.x - CGFloat(Config.padX) * scale, y: position.y + hop)
    }

    override init() {
        window = NSPanel(contentRect: .zero, styleMask: [.borderless, .nonactivatingPanel],
                         backing: .buffered, defer: false)
        super.init()

        if let saved = Art.coats.first(where: { $0.id == defaults.string(forKey: "coat") }) {
            coat = saved
        }
        if let saved = Art.hats.first(where: { $0.id == defaults.string(forKey: "hat") }) {
            hat = saved
        }
        playEnabled = !defaults.bool(forKey: "playDisabled")
        let savedSize = defaults.integer(forKey: "size")
        if [2, 3, 5].contains(savedSize) { scale = CGFloat(savedSize) }

        window.isOpaque = false
        window.backgroundColor = .clear
        window.hasShadow = false
        window.level = .statusBar
        window.hidesOnDeactivate = false
        window.collectionBehavior = [.canJoinAllSpaces, .stationary, .fullScreenAuxiliary]
        view.cat = self
        window.contentView = view

        buildMenu()
        let area = currentArea()
        position = NSPoint(x: area.midX - width / 2, y: area.minY + 250)
        resizeWindow()
        window.orderFrontRegardless()
        change(to: .fall)
    }

    private func currentArea() -> NSRect {
        let center = NSPoint(x: position.x + width / 2, y: position.y + 10)
        let screen = NSScreen.screens.first { $0.frame.contains(center) }
            ?? NSScreen.main ?? NSScreen.screens.first
        return screen?.visibleFrame ?? NSRect(x: 0, y: 0, width: 1200, height: 800)
    }

    private func resizeWindow() {
        let size = NSSize(width: CGFloat(Config.canvasW) * scale,
                          height: CGFloat(Config.canvasH + Config.headroom) * scale)
        window.setFrame(NSRect(origin: windowOrigin, size: size), display: true)
    }

    private var currentFrame: (name: String, index: Int) {
        switch state {
        case .walk: return pick("walk", fps: 7)
        case .run: return pick("walk", fps: 16)
        case .sleep: return pick("sleep", fps: 0.8)
        case .happy: return pick("happy", fps: 4)
        case .held, .fall: return pick("held", fps: 1)
        case .stalk:
            if pounces == 0 && stateTime < 0.3 { return pick("notice", fps: 1) }
            return pick("stalk", fps: 8)
        case .pounce: return pick("pounce", fps: 6)
        case .pin: return pick("pin", fps: 4)
        case .sit:
            let blinking = stateTime.truncatingRemainder(dividingBy: 3.5) > 3.3
            return blinking ? pick("blink", fps: 1) : pick("sit", fps: 1.2)
        }
    }

    private func pick(_ name: String, fps: Double) -> (name: String, index: Int) {
        let count = Art.frames[name]!.count
        return (name, Int(stateTime * fps) % count)
    }

    var currentImage: CGImage {
        let current = currentFrame
        let key = "\(current.name)\(current.index)"
        if let cached = imageCache[key] { return cached }
        let image = render(Art.frames[current.name]![current.index], coat: coat, hat: hat)
        imageCache[key] = image
        return image
    }

    var headTop: NSPoint {
        let current = currentFrame
        let frame = Art.frames[current.name]![current.index]
        let top = frame.headY + (hat.front?.y ?? Art.headOpenEars.y)
        return NSPoint(x: CGFloat(frame.headX + Config.padX) * scale,
                       y: CGFloat(Config.spriteH - top) * scale)
    }

    private func change(to newState: State, for duration: TimeInterval = .infinity) {
        state = newState
        stateTime = 0
        stateLimit = duration
        hop = 0
        if newState == .fall { fallSpeed = 0 }
        if newState != .happy { floatingSymbol = nil }

        switch newState {
        case .walk, .run, .fall, .pounce: startTimer(fps: 60)
        case .happy, .stalk, .pin: startTimer(fps: 30)
        case .sit, .sleep, .held: startTimer(fps: 10)
        }
        lastTick = ProcessInfo.processInfo.systemUptime
        view.needsDisplay = true
    }

    private func startTimer(fps: Double) {
        timer?.invalidate()
        timerFps = fps
        let newTimer = Timer(timeInterval: 1 / fps, target: self, selector: #selector(tick),
                             userInfo: nil, repeats: true)
        RunLoop.main.add(newTimer, forMode: .common)
        timer = newTimer
    }

    @objc private func tick() {
        let now = ProcessInfo.processInfo.systemUptime
        let dt = min(now - lastTick, 0.2)
        lastTick = now
        stateTime += dt
        let area = currentArea()

        switch state {
        case .walk, .run:
            let speed = state == .run ? Config.runSpeed : Config.walkSpeed
            let distance = targetX - position.x
            let step = speed * CGFloat(dt)
            facingRight = distance >= 0
            position.y = area.minY
            if abs(distance) <= step {
                position.x = targetX
                change(to: .sit, for: .random(in: 3...8))
            } else {
                position.x += distance > 0 ? step : -step
            }
        case .fall:
            fallSpeed += Config.gravity * CGFloat(dt)
            position.y -= fallSpeed * CGFloat(dt)
            if position.y <= area.minY {
                position.y = area.minY
                position.x = clampX(position.x, in: area)
                change(to: .sit, for: 2)
                if runAfterLanding {
                    runAfterLanding = false
                    runToMouse()
                }
            }
        case .sit:
            settle(in: area)
            lookAtMouse()
        case .sleep:
            settle(in: area)
            floatingSymbol = "z"
            floatingProgress = CGFloat(stateTime.truncatingRemainder(dividingBy: 2.5) / 2.5)
        case .happy:
            settle(in: area)
            floatingProgress = CGFloat(min(stateTime / stateLimit, 1))
        case .stalk:
            settle(in: area)
            lookAtMouse()
        case .pounce:
            settle(in: area)
            let t = CGFloat(min(stateTime / Config.pounceTime, 1))
            position.x = pounceFrom + (pounceTo - pounceFrom) * t
            hop = 40 * scale * t * (1 - t)
            if t >= 1 {
                if returning {
                    finishPlay()
                } else {
                    change(to: .pin, for: 1)
                }
            }
        case .pin:
            settle(in: area)
            checkCatch()
        case .held:
            break
        }

        trackPlay(at: now)
        if stateTime > stateLimit { chooseNextAction(in: area) }
        window.setFrameOrigin(windowOrigin)
        view.needsDisplay = true
    }

    private func settle(in area: NSRect) {
        position.x = clampX(position.x, in: area)
        if perched {
            position.y = min(max(position.y, area.minY), max(area.minY, area.maxY - height))
        } else {
            position.y = area.minY
        }
    }

    private func clampX(_ x: CGFloat, in area: NSRect) -> CGFloat {
        let inset: CGFloat = hat.front == nil ? 0 : 8 * scale
        let low = area.minX + inset
        return min(max(x, low), max(low, area.maxX - width - inset))
    }

    private func lookAtMouse() {
        let dx = NSEvent.mouseLocation.x - (position.x + width / 2)
        if abs(dx) > width / 2 { facingRight = dx > 0 }
    }

    private var cursorInReach: Bool {
        let mouse = NSEvent.mouseLocation
        let level = mouse.y - position.y
        let dx = mouse.x - (position.x + width / 2)
        return abs(level) <= height * 0.9 && abs(dx) <= width * 3
    }

    private func trackPlay(at now: TimeInterval) {
        let reachable = playEnabled && NSEvent.pressedMouseButtons == 0 && cursorInReach
        if state == .sit || state == .sleep {
            let fps: Double = reachable ? 30 : 10
            if fps != timerFps { startTimer(fps: fps) }
        }
        guard reachable else {
            shake.reset()
            return
        }
        let mouse = NSEvent.mouseLocation
        guard shake.add(mouse, at: now) else { return }
        lastShake = now
        let inFront = abs(mouse.x - (position.x + width / 2)) > width * 0.35
        switch state {
        case .sit, .sleep, .walk, .run, .happy:
            guard inFront else { return }
            homeX = position.x
            pounces = 0
            caught = false
            change(to: .stalk, for: 0.9)
        default:
            break
        }
    }

    private func pounce() {
        let mouse = NSEvent.mouseLocation
        facingRight = mouse.x >= position.x + width / 2
        let direction: CGFloat = facingRight ? 1 : -1
        var distance = (mouse.x - width / 2 - direction * 15 * scale - position.x) * direction
        distance = min(max(distance, 0), width * 2.2)
        jump(to: clampX(position.x + direction * distance, in: currentArea()))
        pounces += 1
    }

    private func jump(to x: CGFloat) {
        pounceFrom = position.x
        pounceTo = x
        change(to: .pounce)
    }

    private func checkCatch() {
        let mouse = NSEvent.mouseLocation
        let pawX = position.x + width / 2 + (facingRight ? 15 : -15) * scale
        let pawY = position.y + 6 * scale
        if hypot(mouse.x - pawX, mouse.y - pawY) < 14 * scale { caught = true }
    }

    private func finishPlay() {
        if returning {
            returning = false
        } else if perched && abs(position.x - homeX) > 2 * scale {
            returning = true
            facingRight = homeX > position.x
            jump(to: homeX)
            return
        }
        if caught { celebrate() } else { change(to: .sit, for: 3) }
    }

    private func chooseNextAction(in area: NSRect) {
        if state == .stalk || state == .pin {
            let wantsMore = ProcessInfo.processInfo.systemUptime - lastShake < 1.3
            if playEnabled && cursorInReach && wantsMore {
                if state == .stalk { pounce() } else { change(to: .stalk, for: 0.45) }
            } else {
                finishPlay()
            }
            return
        }
        let roll = Int.random(in: 0..<100)
        if perched {
            if roll < 25 {
                change(to: .sleep, for: .random(in: 15...40))
            } else {
                change(to: .sit, for: .random(in: 5...12))
            }
            return
        }
        switch roll {
        case 0..<50:
            go(to: .random(in: area.minX...area.maxX), state: .walk, in: area)
        case 50..<65:
            runToMouse()
        case 65..<80:
            change(to: .sleep, for: .random(in: 15...40))
        default:
            change(to: .sit, for: .random(in: 3...8))
        }
    }

    private func go(to x: CGFloat, state: State, in area: NSRect) {
        targetX = clampX(x, in: area)
        change(to: state)
    }

    func pet() {
        guard state != .fall else { return }
        returning = false
        celebrate()
    }

    private func celebrate() {
        change(to: .happy, for: 1.6)
        floatingSymbol = "♥"
        floatingProgress = 0
    }

    func hold(windowOrigin origin: NSPoint) {
        if state != .held { change(to: .held) }
        runAfterLanding = false
        returning = false
        position = NSPoint(x: origin.x + CGFloat(Config.padX) * scale, y: origin.y)
        window.setFrameOrigin(origin)
    }

    func drop() {
        let area = currentArea()
        if position.y <= area.minY + Config.dockSnapDistance {
            perched = false
            change(to: .fall)
        } else {
            perched = true
            change(to: .sit, for: 6)
        }
    }

    @objc private func returnToDock() {
        guard perched else { return }
        perched = false
        change(to: .fall)
    }

    @objc private func runToMouse() {
        if state == .fall || perched {
            runAfterLanding = true
            if perched { returnToDock() }
            return
        }
        go(to: NSEvent.mouseLocation.x - width / 2, state: .run, in: currentArea())
    }

    @objc private func toggleSleep() {
        guard state != .fall else { return }
        if state == .sleep { change(to: .sit, for: 4) } else { change(to: .sleep, for: 600) }
    }

    @objc private func togglePlay() {
        playEnabled.toggle()
        defaults.set(!playEnabled, forKey: "playDisabled")
        shake.reset()
        updateCheckmarks()
    }

    @objc private func setCoat(_ sender: NSMenuItem) {
        coat = Art.coats[sender.tag]
        defaults.set(coat.id, forKey: "coat")
        appearanceChanged()
    }

    @objc private func setHat(_ sender: NSMenuItem) {
        hat = Art.hats[sender.tag]
        defaults.set(hat.id, forKey: "hat")
        appearanceChanged()
    }

    @objc private func setSize(_ sender: NSMenuItem) {
        scale = CGFloat(sender.tag)
        defaults.set(sender.tag, forKey: "size")
        appearanceChanged()
    }

    private func appearanceChanged() {
        imageCache.removeAll()
        let area = currentArea()
        position.x = clampX(position.x, in: area)
        targetX = clampX(targetX, in: area)
        resizeWindow()
        updateCheckmarks()
        view.needsDisplay = true
    }

    private func updateCheckmarks() {
        playItem?.state = playEnabled ? .on : .off
        for item in coatMenu.items {
            item.state = Art.coats[item.tag].id == coat.id ? .on : .off
        }
        for item in hatMenu.items {
            item.state = Art.hats[item.tag].id == hat.id ? .on : .off
        }
        for item in sizeMenu.items {
            item.state = item.tag == Int(scale) ? .on : .off
        }
    }

    private func addItem(_ title: String, _ action: Selector, to target: NSMenu, tag: Int = 0) {
        let item = NSMenuItem(title: title, action: action, keyEquivalent: "")
        item.target = self
        item.tag = tag
        target.addItem(item)
    }

    private func addSubmenu(_ title: String, _ submenu: NSMenu) {
        let item = NSMenuItem(title: title, action: nil, keyEquivalent: "")
        item.submenu = submenu
        menu.addItem(item)
    }

    private func buildMenu() {
        addItem("Return to Dock", #selector(returnToDock), to: menu)
        addItem("Call to cursor", #selector(runToMouse), to: menu)
        addItem("Sleep / wake up", #selector(toggleSleep), to: menu)
        addItem("Play with cursor", #selector(togglePlay), to: menu)
        playItem = menu.items.last
        menu.addItem(.separator())

        for (index, option) in Art.coats.enumerated() {
            addItem(option.name, #selector(setCoat(_:)), to: coatMenu, tag: index)
        }
        for (index, option) in Art.hats.enumerated() {
            addItem(option.name, #selector(setHat(_:)), to: hatMenu, tag: index)
        }
        addItem("Small", #selector(setSize(_:)), to: sizeMenu, tag: 2)
        addItem("Medium", #selector(setSize(_:)), to: sizeMenu, tag: 3)
        addItem("Large", #selector(setSize(_:)), to: sizeMenu, tag: 5)
        addSubmenu("Cat", coatMenu)
        addSubmenu("Hat", hatMenu)
        addSubmenu("Size", sizeMenu)
        updateCheckmarks()

        menu.addItem(.separator())
        menu.addItem(NSMenuItem(title: "Quit", action: #selector(NSApplication.terminate(_:)),
                                keyEquivalent: "q"))
    }
}

enum Art {
    static let headOpenEars = Layer(x: -11, y: -12, """
        .....k...........k.....
        ....kgk.........kqk....
        ...kgggk.......kqqqk...
        ..kggpggk.....kqqpqqk..
        ..kggpggkkkkkkkqqpqqk..
        .kggpppgggdgdqqqpppqqk.
        .kggpgggggdgdqqqqqpqqk.
        .kggggggggdgdqqqqqqqqk.
        ..kggggggggggqqqqqqqk..
        .kgggggggggggqqqqqqqqk.
        .kgggiuiggggggqiuiqqqk.
        kgggihhuigggggihhuiqqqk
        kgggihhuigggggihhuigggk
        kgggiuuuigggggiuuuigggk
        .kgggiuhgwwpwwgiuhgggk.
        .kppggggwwwbwwwggggppk.
        ..kggggwwwbwbwwwggggk..
        ...kggggwwwwwwwggggk...
        ....kggggwwwwwggggk....
        .....kkgggggggggkk.....
        .......kkkkkkkkk.......
        """)

    static let headOpen = Layer(x: -11, y: -8, """
        .......kkkkkkkkk.......
        .....kkgggdgdqqqkk.....
        ....kgggggdgdqqqqqk....
        ...kggggggdgdqqqqqqk...
        ..kggggggggggqqqqqqqk..
        .kgggggggggggqqqqqqqqk.
        .kgggiuiggggggqiuiqqqk.
        kgggihhuigggggihhuiqqqk
        kgggihhuigggggihhuigggk
        kgggiuuuigggggiuuuigggk
        .kgggiuhgwwpwwgiuhgggk.
        .kppggggwwwbwwwggggppk.
        ..kggggwwwbwbwwwggggk..
        ...kggggwwwwwwwggggk...
        ....kggggwwwwwggggk....
        .....kkgggggggggkk.....
        .......kkkkkkkkk.......
        """)

    static let headClosedEars = Layer(x: -11, y: -12, """
        .....k...........k.....
        ....kgk.........kqk....
        ...kgggk.......kqqqk...
        ..kggpggk.....kqqpqqk..
        ..kggpggkkkkkkkqqpqqk..
        .kggpppgggdgdqqqpppqqk.
        .kggpgggggdgdqqqqqpqqk.
        .kggggggggdgdqqqqqqqqk.
        ..kggggggggggqqqqqqqk..
        .kgggggggggggqqqqqqqqk.
        .kggggggggggggqqqqqqqk.
        kgggbgggbgggggbqqqbqqqk
        kggggbbbgggggggbbbqgggk
        kgggggggggggggggggggggk
        .kgggggggwwpwwgggggggk.
        .kppggggwwwbwwwggggppk.
        ..kggggwwwbwbwwwggggk..
        ...kggggwwwwwwwggggk...
        ....kggggwwwwwggggk....
        .....kkgggggggggkk.....
        .......kkkkkkkkk.......
        """)

    static let headClosed = Layer(x: -11, y: -8, """
        .......kkkkkkkkk.......
        .....kkgggdgdqqqkk.....
        ....kgggggdgdqqqqqk....
        ...kggggggdgdqqqqqqk...
        ..kggggggggggqqqqqqqk..
        .kgggggggggggqqqqqqqqk.
        .kggggggggggggqqqqqqqk.
        kgggbgggbgggggbqqqbqqqk
        kggggbbbgggggggbbbqgggk
        kgggggggggggggggggggggk
        .kgggggggwwpwwgggggggk.
        .kppggggwwwbwwwggggppk.
        ..kggggwwwbwbwwwggggk..
        ...kggggwwwwwwwggggk...
        ....kggggwwwwwggggk....
        .....kkgggggggggkk.....
        .......kkkkkkkkk.......
        """)

    static let headHappyEars = Layer(x: -11, y: -12, """
        .....k...........k.....
        ....kgk.........kqk....
        ...kgggk.......kqqqk...
        ..kggpggk.....kqqpqqk..
        ..kggpggkkkkkkkqqpqqk..
        .kggpppgggdgdqqqpppqqk.
        .kggpgggggdgdqqqqqpqqk.
        .kggggggggdgdqqqqqqqqk.
        ..kggggggggggqqqqqqqk..
        .kgggggggggggqqqqqqqqk.
        .kggggggggggggqqqqqqqk.
        kggggggggggggggqqqqqqqk
        kggggbbbgggggggbbbqgggk
        kgggbgggbgggggbgggbgggk
        .kgggggggwwpwwgggggggk.
        .kppggggwwwbwwwggggppk.
        ..kggggwwwbwbwwwggggk..
        ...kggggwwwwwwwggggk...
        ....kggggwwwwwggggk....
        .....kkgggggggggkk.....
        .......kkkkkkkkk.......
        """)

    static let headHappy = Layer(x: -11, y: -8, """
        .......kkkkkkkkk.......
        .....kkgggdgdqqqkk.....
        ....kgggggdgdqqqqqk....
        ...kggggggdgdqqqqqqk...
        ..kggggggggggqqqqqqqk..
        .kgggggggggggqqqqqqqqk.
        .kggggggggggggqqqqqqqk.
        kggggggggggggggqqqqqqqk
        kggggbbbgggggggbbbqgggk
        kgggbgggbgggggbgggbgggk
        .kgggggggwwpwwgggggggk.
        .kppggggwwwbwwwggggppk.
        ..kggggwwwbwbwwwggggk..
        ...kggggwwwwwwwggggk...
        ....kggggwwwwwggggk....
        .....kkgggggggggkk.....
        .......kkkkkkkkk.......
        """)

    static let headWideEars = Layer(x: -11, y: -12, """
        .....k...........k.....
        ....kgk.........kqk....
        ...kgggk.......kqqqk...
        ..kggpggk.....kqqpqqk..
        ..kggpggkkkkkkkqqpqqk..
        .kggpppgggdgdqqqpppqqk.
        .kggpgggggdgdqqqqqpqqk.
        .kggggggggdgdqqqqqqqqk.
        ..kggggggggggqqqqqqqk..
        .kgggiiigggggqqiiiqqqk.
        .kggihhuigggggihhuiqqk.
        kgggihhuigggggihhuiqqqk
        kgggiuuuigggggiuuuigggk
        kgggiuuhigggggiuuhigggk
        .kgggiiigwwpwwgiiigggk.
        .kppggggwwwbwwwggggppk.
        ..kggggwwwbwbwwwggggk..
        ...kggggwwwwwwwggggk...
        ....kggggwwwwwggggk....
        .....kkgggggggggkk.....
        .......kkkkkkkkk.......
        """)

    static let headWide = Layer(x: -11, y: -8, """
        .......kkkkkkkkk.......
        .....kkgggdgdqqqkk.....
        ....kgggggdgdqqqqqk....
        ...kggggggdgdqqqqqqk...
        ..kggggggggggqqqqqqqk..
        .kgggiiigggggqqiiiqqqk.
        .kggihhuigggggihhuiqqk.
        kgggihhuigggggihhuiqqqk
        kgggiuuuigggggiuuuigggk
        kgggiuuhigggggiuuhigggk
        .kgggiiigwwpwwgiiigggk.
        .kppggggwwwbwwwggggppk.
        ..kggggwwwbwbwwwggggk..
        ...kggggwwwwwwwggggk...
        ....kggggwwwwwggggk....
        .....kkgggggggggkk.....
        .......kkkkkkkkk.......
        """)

    static let walkBody0 = Layer(x: 2, y: 8, """
        ..kkk..........................
        .kwwwk.........................
        .kwwwk.........................
        kwwwwk.........................
        kwwwwk.........................
        kwwwwk.........................
        kwwwk..........................
        kgggk..........................
        kgggdk.......kkkkkkkkkkk.......
        kgggdk.....kkqqqqqggggggkk.....
        .kdddgkk.kkqqqqqqqqgggggggkk...
        .kdddggdkqqqqqqqqqggggggggggk..
        ..kggggkgqqqqqqqqqgggggggggggk.
        ...kgggkggqqqqqqqggggggggggggk.
        ....kkkggggggqggggggggggggggggk
        ......kkgggggggggggggggggggggk.
        .......kggkkkkgggggggggkkkkggk.
        ........kkggggkwwwwwwwkggggkk..
        ........kkggggkwwwwwwwkggggk...
        ........kkggggkwwwwwwwkggggk...
        ........kkggggkkkkkkkkkggggk...
        ........kkggggk.......kggggk...
        ........kkwwwwk.......kwwwwk...
        .........kkkkk.........kkkk....
        """)

    static let scarf11 = Layer(x: -1, y: -1, """
        .kkkkkkkkkkk.
        ksssssssssssk
        ksssssssssssk
        .kktttkkkkkk.
        ..ktttk......
        ..ktttk......
        ...kkk.......
        """)

    static let walkBody1 = Layer(x: 3, y: 9, """
        ..kkk.........................
        .kwwwk........................
        kwwwwk........................
        kwwwwk........................
        kwwwwk........................
        kwwwk.........................
        kwwwk.......kkkkkkkkkkk.......
        kgggk.....kkqqqqqggggggkk.....
        kggggkk.kkqqqqqqqqgggggggkk...
        kgggggdkqqqqqqqqqggggggggggk..
        kdddggkgqqqqqqqqqgggggggggggk.
        .kggggkggqqqqqqqggggggggggggk.
        ..kkdkggggggqggggggggggggggggk
        ....kkkgggggggggggggggggggggk.
        ......kgggggggggggggggggggggk.
        .......kkkkggwwwwwwwkkkkgggkk.
        ......kggggkwwwwwwwkggggkkkdk.
        ......kggggkwwwwwwwkggggkdddk.
        ......kggggkkkkkkkkkggggkdddk.
        ......kggggkddk....kggggkdddk.
        ......kwwwwkddk....kwwwwkdddk.
        .......kkkkwwwk.....kkkkwwwwk.
        ..........kkkk..........kkkk..
        """)

    static let walkBody2 = Layer(x: 2, y: 8, """
        ..kkk...........................
        .kwwwk..........................
        .kwwwk..........................
        kwwwwk..........................
        kwwwwk..........................
        kwwwwk..........................
        kwwwk...........................
        kgggk...........................
        kgggdk.......kkkkkkkkkkk........
        kgggdk.....kkqqqqqggggggkk......
        .kdddgkk.kkqqqqqqqqgggggggkk....
        .kdddggdkqqqqqqqqqggggggggggk...
        ..kggggkgqqqqqqqqqgggggggggggk..
        ...kgggkggqqqqqqqggggggggggggk..
        ....kkkggggggqggggggggggggggggk.
        ......kkgggggggggggggggggggggkk.
        ......kkkkgggggggggkkkkggggggkdk
        .....kggggkgggwwwwkggggkwgggkddk
        .....kggggkgwwwwwwkggggkwwkkdddk
        .....kggggkkkwwwwwkggggkkkkddddk
        .....kggggk.kkkkkkkggggk..kddddk
        .....kggggk.kddddkkggggk..kddddk
        .....kwwwwk.kwwwwkkwwwwk..kwwwwk
        ......kkkk...kkkk..kkkk....kkkk.
        """)

    static let sitBody0 = Layer(x: 3, y: 14, """
        ....................k.......
        .................kkkgkkk....
        ................kgggggggk...
        ...............kgggggggggk..
        ...............kgggggggggk..
        ..............kgggggggggggk.
        .............kgggggggwggggk.
        ............kqqqggggwwwgggk.
        ...........kqqqqqggwwwwwgggk
        ..........kqqqqqqggwwwwwggk.
        ..........kqqqqqqqwwwwwwwgk.
        .........kqqqqqqqgwwwwwwwggk
        .kkkk.....kqqqqqkkkkwwkkkkk.
        kwwwwkkkkkkqqqqkggggkkggggk.
        kwwwwggdggdkgqgkggggkkggggk.
        kwwwwggdggdgkggkggggkkggggk.
        .kwwwggdggdgkkgkwwwwkkwwwwk.
        ..kkkkkkkkkk..kkkkkkkkkkkk..
        """)

    static let scarf12 = Layer(x: -1, y: -1, """
        .kkkkkkkkkkkk.
        kssssssssssssk
        kssssssssssssk
        .kktttkkkkkkk.
        ..ktttk.......
        ..ktttk.......
        ...kkk........
        """)

    static let sitBody1 = Layer(x: 3, y: 14, """
        ....................k.......
        .................kkkgkkk....
        ................kgggggggk...
        ...............kgggggggggk..
        ...............kgggggggggk..
        ..............kgggggggggggk.
        .............kgggggggwggggk.
        .kkk........kqqqggggwwwgggk.
        kwwwk......kqqqqqggwwwwwgggk
        kwwwwk....kqqqqqqggwwwwwggk.
        kwwwwk....kqqqqqqqwwwwwwwgk.
        kwwwwgk..kqqqqqqqgwwwwwwwggk
        .kwwwgdkk.kqqqqqkkkkwwkkkkk.
        .kggggdggkkqqqqkggggkkggggk.
        ..kgggdgggdkgqgkggggkkggggk.
        ...kdddgggdgkggkggggkkggggk.
        ....kkggggdgkkgkwwwwkkwwwwk.
        ......kkkkkk..kkkkkkkkkkkk..
        """)

    static let sleepBody0 = Layer(x: 4, y: 19, """
        .........kkkkkkkkkkk.........
        .....kkkkqqqqgggggggkkkk.....
        ....kqqqqqqqqgggggggggggk....
        ..kkqqqqqqqqqqgggggggggggkk..
        .kggqqqqqqqqqggggggggggggggk.
        .kggqqqqqqqqqggggggggggggggk.
        kggggqqqqqqqggggggggggggggggk
        .kkkkkggqggggggggggggggggggk.
        kggdddkkkkkkkkkkkkkggggggggk.
        kggdgggddggggwwwwwwkgggggkk..
        kggdgggddggggwwwwwwkggggk....
        .kkdgggddggggwwwwwwkkkkk.....
        ...kkkkkkkkkkkkkkkkk.........
        """)

    static let sleepBody1 = Layer(x: 4, y: 18, """
        .........kkkkkkkkkkk........
        ......kkkqqqggggggggkkk.....
        ....kkqqqqqqqggggggggggkk...
        ...kqqqqqqqqqggggggggggggk..
        ..kqqqqqqqqqqqggggggggggggk.
        .kggqqqqqqqqqggggggggggggggk
        .kggqqqqqqqqqggggggggggggggk
        .kgggqqqqqqqgggggggggggggggk
        .kkkkkggqggggggggggggggggggk
        kggdddkkkkkkkkkkkkkgggggggk.
        kggdgggddggggwwwwwwkgggggk..
        kggdgggddggggwwwwwwkgggkk...
        .kkdgggddggggwwwwwwkkkk.....
        ...kkkkkkkkkkkkkkkkk........
        """)

    static let heldBody0 = Layer(x: 8, y: 14, """
        .............kkkkk.......
        ............kgggggk......
        ...........kgggggggk.....
        ..........kgggggggggk....
        ..........kggggwwgggk....
        .......kkkkgggwwwwggkkkk.
        ......kggggkgwwwwwwkggggk
        ......kggggkgwwwwwwkggggk
        .kkk..kggggkgwwwwwwkggggk
        kwwwk.kggggkgwwwwwwkggggk
        kwwwwkkwwwwkgwwwwwwkwwwwk
        kwwwwk.kkkkggwwwwwwgkkkk.
        kwwwwgkk..kkkkwwwkkkk....
        .kwwwggdkkggggkwkggggk...
        ..kggggddkggggkwkggggk...
        ...kgggddkggggkgkggggk...
        ....kddddkwwwwkkkwwwwk...
        .....kkkkkkkkk...kkkk....
        """)

    static let stalkBody0 = Layer(x: 5, y: 4, """
        .......kkk..........................
        ......kwwwk.........................
        .....kwwwwk.........................
        ....kwwwwwk.........................
        ...kwwwwwk..........................
        ..kgwwwwk...........................
        .kggwwwk............................
        .kggggk.............................
        kdggggk.............................
        kdgggk..............................
        kdgggk..k...........................
        kdddkkkkgkkk........................
        kggkkgqqqgggkk......................
        kgkgqqqqqqqgggk.....................
        .kggqqqqqqqggggk....................
        .kgqqqqqqqqqgggk....................
        kgggqqqqqqqgggggkkkkkk..............
        kgggqqqqqqqgggggggggggkk............
        kgggggqqqgggggggggggggggk...........
        kggggggggggggggggggggggggk..........
        kggggggggggggggggggggggggk..........
        .kggggggggggggggggggggkkkkkkkkk.....
        .kgggkkkkggggggggggggkgggggggggkkkk.
        ..kgkggggkgggggggggggkgggggggwwwwwwk
        ...kkggggkgggggggggggkgggggggwwwwwwk
        ....kggggkgggggggggggkgggggggwwwwwwk
        ....kwwwwkkkkkkgkkkkkkkkkkkggwwwwwwk
        .....kkkk......k......kkkk.kkkkkkkk.
        """)

    static let stalkBody1 = Layer(x: 1, y: 4, """
        .kkk....................................
        kwwwk...................................
        kwwwk...................................
        kwwwk...................................
        kwwwk...................................
        kwwwk...................................
        kwwwgk..................................
        kggggk..................................
        kggggk..................................
        .kgggdk.................................
        .kgggdk...k.............................
        .kddddgkkkgkkk..........................
        ..kggkkgqqqgggkk........................
        ..kgkgqqqqqqqgggk.......................
        ...kggqqqqqqqggggk......................
        ...kgqqqqqqqqqgggk.k....................
        ..kgggqqqqqqqgggggkgkkkkkk..............
        ..kgggqqqqqqqgggggggggggggkk............
        ..kgggggqqqgggggggggggggggggk...........
        ..kggggggggggggggggggggggggggk..........
        ..kggggggggggggggggggggggggggk..........
        ...kggggggggggggggggggggggkkkkkkkkk.....
        ...kgggkkkkggggggggggggggkgggggggggkkkk.
        ....kgkggggkgggggggggggggkgggggggwwwwwwk
        .....kkggggkgggggggggggggkgggggggwwwwwwk
        ......kggggkkggggggggggggkgggggggwwwwwwk
        ......kwwwwk.kkkkkkgkkkkkkkkkkkggwwwwwwk
        .......kkkk........k......kkkk.kkkkkkkk.
        """)

    static let pounceBody0 = Layer(x: 0, y: 10, """
        .kkk....................................
        kwwwk...................................
        kwwwk...................................
        kwwwwk..................................
        kwwwwk.........kkkkkkkkk................
        kwwwwk........kgggggggggk...............
        .kwwwgk...kkkkgggggggggggk..............
        .kggggk.kkqqqqggggggggggggk.............
        .kggggdkqqqqqqqggggggggggggk............
        ..kgggdkqqqqqqqqggggggggggkkkkk.........
        ..kdddkgqqqqqqqgggggggggkkkkgggkkk......
        ...kggkggqqqqqggggwwwwwkggggkkkgggkk....
        ....kkgggggqggggwwwwwwwkgggggggkwwwwkk..
        .....kkggggggggwwwwwwwwkggggggggkkwwwwk.
        ......kggggggkkkkkwwwwwwkgggwwwwwwkwwwwk
        ......kkggggkgggggkwwwwgkkkgwwwwwwwkwwwk
        .....kwkggkkggggggkkkkkk...kwwwwwwwwkkk.
        ....kwwwkkwwwwwgggk.........kkkwwwwwk...
        ....kwwwkwwwwwwggk.............kkkkk....
        ....kwwwkwwwwwwkk.......................
        .....kkkkwwwwwk.........................
        .........kkkkk..........................
        """)

    static let pounceBody1 = Layer(x: 0, y: 12, """
        .kkk....................................
        kwwwk...................................
        kwwwk..........kkkkkkkkk................
        kwwwwk........kgggggggggk...............
        kwwwwk....kkkkgggggggggggk..............
        .kwwwgk.kkqqqqggggggggggggk.............
        .kdddgdkqqqqqqqggggggggggggk............
        .kggggdkqqqqqqqqggggggggggkkkkk.........
        ..kgggkgqqqqqqqgggggggggkkkkgggkkk......
        ...kddkggqqqqqggggwwwwwkggggkkkgggkk....
        ....kkgggggqggggwwwwwwwkgggggggkwwwwkk..
        .....kkggggggggwwwwwwwwkggggggggkkwwwwk.
        ......kggggggkkkkkwwwwwwkgggwwwwwwkwwwwk
        .......kggggkgggggkwwwwgkkkgwwwwwwwkwwwk
        ......kkggkkggggggkkkkkk...kwwwwwwwwkkk.
        .....kwwkkwwwwwgggk.........kkkwwwwwk...
        ....kwwwkwwwwwwggk.............kkkkk....
        ....kwwwkwwwwwwkk.......................
        ....kwwwkwwwwwk.........................
        .....kkkkkkkkk..........................
        """)

    static let pinBody0 = Layer(x: 3, y: 2, """
        ........kkk..............................
        .......kwwwk.............................
        ......kwwwwk.............................
        .....kwwwwwk.............................
        ....kwwwwwk..............................
        ...kgwwwwk...............................
        ..kggwwwk................................
        ..kggggk.................................
        ..kggggk.................................
        .kdgggk..................................
        .kddddk.k................................
        .kdddkkkgkkk.............................
        .kggkgggggggk............................
        .kgkggqqqggggk...........................
        .kkgqqqqqqqgggk..........................
        .kggqqqqqqqggggk.........................
        .kgqqqqqqqqqgggkkkkkkk...................
        .kggqqqqqqqgggggggggggkk.................
        kgggqqqqqqqgggggggggggggkk...............
        kgggggqqqgggggggggggggggggk..............
        kggggggggggggggggggggggggggk.............
        .kgggggggggggggggggggggggggk.............
        .kggggggggggggggggggggggggggk............
        .kggggkkkkggggggggggggggkkkkkkk..........
        ..kggkggggkggggggggggggkgggggggkkkkk.....
        ...kgkggggkggggggggggggkgggggggwwwwwkkk..
        ....kkggggkggggggggggggkgggggggwwwwwwwwk.
        .....kggggkkkgggggggggkkkkkggggwwwwwwwwwk
        .....kwwwwk..kkkkkkkkk.....kkkkkwwwwwwwwk
        ......kkkk......................kkkkkkkk.
        """)

    static let pinBody1 = Layer(x: 0, y: 2, """
        .kkk........................................
        kwwwk.......................................
        kwwwk.......................................
        kwwwk.......................................
        kwwwdk......................................
        kwwwdk......................................
        kwwwdk......................................
        .kggggk.....................................
        .kggggk.....................................
        .kggggk.....................................
        ..kdddgk...k................................
        ..kdddggkkkgkkk.............................
        ...kgggkgggggggk............................
        ...kggkggqqqggggk...........................
        ....kkgqqqqqqqgggk..........................
        ....kggqqqqqqqggggk.........................
        ....kgqqqqqqqqqgggkkkkkkk...................
        ....kggqqqqqqqgggggggggggkk.................
        ...kgggqqqqqqqgggggggggggggkk...............
        ...kgggggqqqgggggggggggggggggk..............
        ...kggggggggggggggggggggggggggk.............
        ....kgggggggggggggggggggggggggk.............
        ....kggggggggggggggggggggggggggk............
        ....kggggkkkkggggggggggggggkkkkkkk..........
        .....kggkggggkggggggggggggkgggggggkkkkk.....
        ......kgkggggkggggggggggggkgggggggwwwwwkkk..
        .......kkggggkggggggggggggkgggggggwwwwwwwwk.
        ........kggggkkkgggggggggkkkkkggggwwwwwwwwwk
        ........kwwwwk..kkkkkkkkk.....kkkkkwwwwwwwwk
        .........kkkk......................kkkkkkkk.
        """)

    static let walkFrames: [Frame] = [
        Frame(body: walkBody0, scarf: scarf11, scarfX: 26, scarfY: 22, headX: 32, headY: 14, eyes: .open),
        Frame(body: walkBody1, scarf: scarf11, scarfX: 26, scarfY: 21, headX: 32, headY: 13, eyes: .open),
        Frame(body: walkBody2, scarf: scarf11, scarfX: 26, scarfY: 22, headX: 32, headY: 14, eyes: .open),
        Frame(body: walkBody1, scarf: scarf11, scarfX: 26, scarfY: 21, headX: 32, headY: 13, eyes: .open),
    ]

    static let sitFrames: [Frame] = [
        Frame(body: sitBody0, scarf: scarf12, scarfX: 18, scarfY: 21, headX: 24, headY: 13, eyes: .open),
        Frame(body: sitBody1, scarf: scarf12, scarfX: 18, scarfY: 21, headX: 24, headY: 13, eyes: .open),
    ]

    static let blinkFrames: [Frame] = [
        Frame(body: sitBody0, scarf: scarf12, scarfX: 18, scarfY: 21, headX: 24, headY: 13, eyes: .closed),
    ]

    static let happyFrames: [Frame] = [
        Frame(body: sitBody0, scarf: scarf12, scarfX: 18, scarfY: 21, headX: 24, headY: 13, eyes: .happy),
        Frame(body: sitBody1, scarf: scarf12, scarfX: 18, scarfY: 21, headX: 24, headY: 13, eyes: .happy),
    ]

    static let sleepFrames: [Frame] = [
        Frame(body: sleepBody0, scarf: nil, scarfX: 0, scarfY: 0, headX: 31, headY: 22, eyes: .closed),
        Frame(body: sleepBody1, scarf: nil, scarfX: 0, scarfY: 0, headX: 31, headY: 22, eyes: .closed),
    ]

    static let heldFrames: [Frame] = [
        Frame(body: heldBody0, scarf: scarf11, scarfX: 18, scarfY: 20, headX: 23, headY: 12, eyes: .open),
    ]

    static let noticeFrames: [Frame] = [
        Frame(body: sitBody0, scarf: scarf12, scarfX: 18, scarfY: 21, headX: 24, headY: 13, eyes: .wide),
    ]

    static let stalkFrames: [Frame] = [
        Frame(body: stalkBody0, scarf: scarf11, scarfX: 26, scarfY: 26, headX: 31, headY: 20, eyes: .wide),
        Frame(body: stalkBody1, scarf: scarf11, scarfX: 26, scarfY: 26, headX: 31, headY: 20, eyes: .wide),
    ]

    static let pounceFrames: [Frame] = [
        Frame(body: pounceBody0, scarf: scarf11, scarfX: 21, scarfY: 20, headX: 27, headY: 13, eyes: .wide),
        Frame(body: pounceBody1, scarf: scarf11, scarfX: 21, scarfY: 20, headX: 27, headY: 13, eyes: .wide),
    ]

    static let pinFrames: [Frame] = [
        Frame(body: pinBody0, scarf: scarf11, scarfX: 25, scarfY: 25, headX: 30, headY: 19, eyes: .wide),
        Frame(body: pinBody1, scarf: scarf11, scarfX: 25, scarfY: 25, headX: 30, headY: 20, eyes: .wide),
    ]

    static let frames: [String: [Frame]] = [
        "walk": walkFrames,
        "sit": sitFrames,
        "blink": blinkFrames,
        "happy": happyFrames,
        "sleep": sleepFrames,
        "held": heldFrames,
        "notice": noticeFrames,
        "stalk": stalkFrames,
        "pounce": pounceFrames,
        "pin": pinFrames,
    ]

    static let coats: [Coat] = [
        Coat(id: "cream", name: "Cream", palette: [
            "k": 0x7E5C58,
            "g": 0xFFF2DE,
            "q": 0xFAD4A8,
            "d": 0xFAD4A8,
            "w": 0xFFFFFF,
            "p": 0xFFACB6,
            "b": 0x46323A,
            "i": 0x46323A,
            "u": 0x46323A,
            "h": 0xFFFFFF,
            "s": 0x96CEEE,
            "t": 0x6CAAD6,
        ]),
        Coat(id: "orange", name: "Orange", palette: [
            "s": 0x96CEEE,
            "t": 0x6CAAD6,
            "h": 0xFFFFFF,
            "k": 0x8A4828,
            "g": 0xF6A65C,
            "q": 0xF6A65C,
            "d": 0xE2863E,
            "w": 0xFCBE7E,
            "p": 0xFA847C,
            "b": 0x462A26,
            "i": 0x462A26,
            "u": 0x462A26,
        ]),
        Coat(id: "white", name: "White", palette: [
            "s": 0x96CEEE,
            "t": 0x6CAAD6,
            "h": 0xFFFFFF,
            "k": 0x8C808C,
            "g": 0xFFFFFF,
            "q": 0xFFFFFF,
            "d": 0xE8E4EC,
            "w": 0xFFFFFF,
            "p": 0xFFB2BE,
            "b": 0x423846,
            "i": 0x423846,
            "u": 0x423846,
        ]),
        Coat(id: "gray", name: "Gray", palette: [
            "s": 0x96CEEE,
            "t": 0x6CAAD6,
            "h": 0xFFFFFF,
            "k": 0x545668,
            "g": 0xB8BECC,
            "q": 0xB8BECC,
            "d": 0x9CA2B4,
            "w": 0xCED3DE,
            "p": 0xFAA4B2,
            "b": 0x343240,
            "i": 0x343240,
            "u": 0x343240,
        ]),
        Coat(id: "black", name: "Black", palette: [
            "s": 0x96CEEE,
            "t": 0x6CAAD6,
            "h": 0xFFFFFF,
            "k": 0x1A1720,
            "g": 0x464252,
            "q": 0x464252,
            "d": 0x363242,
            "w": 0x585466,
            "p": 0xE28698,
            "b": 0xD6CEDC,
            "i": 0xF8D460,
            "u": 0x1A1720,
        ]),
    ]

    static let princessFront = Layer(x: -9, y: -25, """
        .....AA............
        ....ABCA...........
        ....ABDCA..........
        ....ABDCA..........
        ...ADDBCCA.........
        ...ADDBECA.........
        ...ADDBCCCA........
        ...ADDBCECCA.......
        ...ADDBCCCCA.......
        ..ADDDCBCECCA......
        ..ADDDCBCCCCA......
        ..ADDDCBCCECCA.....
        ..ADDDDBCCCCCA.....
        ..ADDDDBCCCECCA....
        .ADDDDCBCCCCCFGA...
        .ADDDDCCBCCCEGGA...
        .AHHBHHHBHHHBHHHA..
        AEEEEEEEEEEEEEEEEA.
        AEEEEEEEEEEEEEEEEA.
        AEEAEEAEEAEEAEEAEEA
        .AA.AA.AA.AA.AA.AA.
        ...................
        ...................
        ...................
        ...................
        ...................
        ...................
        ...................
        ...................
        ...................
        .....II.....II.....
        ....IJJIIIIIJJI....
        ....IJJJKKKJJJI....
        ....IJJKKKKKJJI....
        ....IJJJKKKJJJI....
        ....IJJJIIIJJJI....
        .....IJJI.IJJI.....
        ....IJJI...IJJI....
        ....IJJI...IJJI....
        ...IJJI.....IJJI...
        ...IJJI.....IJJI...
        ....II.......II....
        """)

    static let princessBack = Layer(x: -22, y: -25, """
        ..................LL...
        .................LMNL..
        .................LMNL..
        ................LMNNL..
        ................LMNNL..
        ................LMNNL..
        ...............LMNNOL..
        ...............LMNNOL..
        ...............LMNNOL..
        ..............LMNNONL..
        ..............LMNNONNL.
        ..............LMNNONNL.
        .............LMNNONNNL.
        .............LMNNONNNL.
        .............LMNNONNNL.
        ............LMNNONNNNL.
        ............LMNNONNNNL.
        ...........LMNNONNNNOL.
        ...........LMNNONNNNOL.
        ..........LMNNONNNNONL.
        ..........LMNNONNNNONL.
        .........LMNNONNNNONNL.
        .........LMNNONNNNONNL.
        ........LMNNONNNNONNNL.
        ........LMNNONNNNONNNL.
        .......LMNNONNNNONNNNL.
        ......LMNNONNNNONNNNOL.
        ......LMNNONNNNONNNNOL.
        .....LMNNONNNNONNNNONNL
        .....LMNNONNNNONNNNONNL
        ....LMNNONNNNONNNNONNNL
        ...LMNNONNNNONNNNONNNNL
        ...LMNNONNNNONNNNONNNNL
        ..LMNNONNNNONNNNONNNNOL
        .LMNNONNNNONNNNONNNNONL
        .LMNNONNNNONNNNONNNNONL
        LMNMOMNMNMNMNMOMNMNMNML
        .LMLMLMLMLMLMLMLMLMLML.
        ..L.L.L.L.L.L.L.L.L.L..
        """)

    static let princessPalette: Palette = [
        "A": 0x8E5560,
        "B": 0xFFF0CF,
        "C": 0xDE8E98,
        "D": 0xC87482,
        "E": 0xFFFFFF,
        "F": 0xE3CBFA,
        "G": 0xA777D6,
        "H": 0xF7B6C2,
        "I": 0x74539A,
        "J": 0xC9A2E6,
        "K": 0xA97DCF,
        "L": 0xBFA3AE,
        "M": 0xF2DDB8,
        "N": 0xFBF3EE,
        "O": 0xEBDDE2,
    ]

    static let knittedFront = Layer(x: -12, y: -15, """
        ...........AAA...........
        .......AAAABBBAAAA.......
        ......ABBBCBBBCBBBA......
        ....AABBCCBCBCBCCBBAA....
        ...ABBBCBBCBCBCBBCBBBA...
        ..ABBBBBCBBCCCBBCBBBBBA..
        ..ABBBCBBCCBCBCCBBCBBBA..
        .ABBBBBBCBBCCCBBCBBBBBBA.
        .ACCCCCCCCCCCCCCCCCCCCCA.
        ABBBCBBBCBBBCBBBCBBBCBBBA
        ABCBBBCBBBCBBBCBBBCBBBCBA
        ACDCDCDCDCDCDCDCDCDCDCDCA
        .AAAAAAAAAAAAAAAAAAAAAAA.
        """)

    static let knittedPalette: Palette = [
        "A": 0x66102A,
        "B": 0xA81E3E,
        "C": 0xFFF3E2,
        "D": 0xE9CFC0,
    ]

    static let bonnetFront = Layer(x: -13, y: -15, """
        .....A...............A.....
        ....ABA.............ABA....
        ...ABBBA...........ABBBA...
        ..ABBBBBA.........ABBBBBA..
        ..ABBCBBA.........ABBCBBA..
        .ABBBCBBBAAAAAAAAABBBCBBBA.
        .ABBCCCBBBBBBBBBBBBBCCCBBA.
        ABBBCCCBBBBBBBBBBBBBCCCBBBA
        ABBBBBBBBBBBBBBBBBBBBBBBBBA
        .AAABBBBBBDDBBBDDBBBBBBAAA.
        ..ABBBBBDD.DBBBD.DDBBBBBA..
        .ABBBBDD....DBD....DDBBBBA.
        .ABBBD.......D.......DBBBA.
        .ABBD.................DBBA.
        .ABBD.................DBBA.
        .ABD...................DBA.
        .ABD...................DBA.
        .ABD...................DBA.
        .ABD...................DBA.
        ..ABD.................DBA..
        ...AB....AA.....AA....BA...
        ....AB..ABBAAAAABBA..BA....
        .....ABBABBBCCCBBBABBA.....
        ......AAABBCCCCCBBAAA......
        ........ABBBCCCBBBA........
        ........ABBBAAABBBA........
        .........ABBA.ABBA.........
        ........ABBA...ABBA........
        ........ABBA...ABBA........
        .......ABBA.....ABBA.......
        .......ABBA.....ABBA.......
        ........AA.......AA........
        """)

    static let bonnetPalette: Palette = [
        "A": 0x7A0E18,
        "B": 0xE0242E,
        "C": 0xB5141F,
        "D": 0xFFF4E4,
    ]

    static let frogFront = Layer(x: -12, y: -16, """
        ....AAA...........AAA....
        ...ABBBA.........ABBBA...
        ..ABBCBBA.......ABBCBBA..
        .ABCDDDCBA.....ABCDDDCBA.
        ABBDCCDDBBA...ABBDCCDDBBA
        ABCDCDDDCBA...ABCDCDDDCBA
        ABBDDDDDBBAAAAABBDDDDDBBA
        .ABCDDDCBAEBBBEABCDDDCBA.
        ..ABBCBBABBBEBBBABBCBBA..
        ...ABBBABBEBBBEBBABBBA...
        ..ABAAABEFFFFFFFEBAAABA..
        .AEBBBEFF.......FFEBBBEA.
        ABBBEFF...........FFEBBBA
        ABEBF...............FBEBA
        ABBF.................FBBA
        ABEF.................FEBA
        ABF...................FBA
        ABF...................FBA
        ABF...................FBA
        ABF...................FBA
        .ABF.................FBA.
        ..AF.................FA..
        ...AF...............FA...
        ....AFF...........FFA....
        .....AAAF.......FAAA.....
        ........A.......A........
        """)

    static let frogPalette: Palette = [
        "A": 0x23652F,
        "B": 0x4FB85A,
        "C": 0xFFFFFF,
        "D": 0x2B2730,
        "E": 0x3E9F4B,
        "F": 0x7ED486,
    ]

    static let candyPinkFront = Layer(x: -19, y: -16, """
        .A...................................A.
        ABA.................................ABA
        ABBA...............................ABBA
        ABCCA..........AAAAAAAAA..........ABBBA
        ACCCBA.......AABBBCCCBBBAA.......ABBBCA
        ACCBBBA....AACBBBCCCBBBCCCAA....ABBBCCA
        ACBBBCA...ACCBBBCCCBBBCCCBBBA...ABBCCCA
        ABBBCCCA.ACCBBBCCCBBBCCCBBBCCA.ABBCCCBA
        ABBCCCBBAACBBBCCCBBBCCCBBBCCCAABBCCCBBA
        ABCCCBABCABBBCCCBBBCCCBBBCCCBABBACCBBBA
        ACCCBBBCCABBCCCBBBCACBBBCCCBBABCCCBBBCA
        ACCBBBAACABCCCAAAAA.AAAAACBBBACAABBBCCA
        ACBBBCCCBACCCA...........ABBCACCBBBCCCA
        ABBBCCCBBACC...............CCACBBBCCCBA
        ABBCCCBAAAA.................AAAABCCCBBA
        ABCAAAA.........................AAAABBA
        .AA.................................AA.
        """)

    static let candyPinkPalette: Palette = [
        "A": 0xB04E62,
        "B": 0xFFFFFF,
        "C": 0xF58A9B,
    ]

    static let candyBlueFront = Layer(x: -19, y: -16, """
        .A...................................A.
        ABA.................................ABA
        ABBA...............................ABBA
        ABCCA..........AAAAAAAAA..........ABBBA
        ACCCBA.......AABBBCCCBBBAA.......ABBBCA
        ACCBBBA....AACBBBCCCBBBCCCAA....ABBBCCA
        ACBBBCA...ACCBBBCCCBBBCCCBBBA...ABBCCCA
        ABBBCCCA.ACCBBBCCCBBBCCCBBBCCA.ABBCCCBA
        ABBCCCBBAACBBBCCCBBBCCCBBBCCCAABBCCCBBA
        ABCCCBABCABBBCCCBBBCCCBBBCCCBABBACCBBBA
        ACCCBBBCCABBCCCBBBCACBBBCCCBBABCCCBBBCA
        ACCBBBAACABCCCAAAAA.AAAAACBBBACAABBBCCA
        ACBBBCCCBACCCA...........ABBCACCBBBCCCA
        ABBBCCCBBACC...............CCACBBBCCCBA
        ABBCCCBAAAA.................AAAABCCCBBA
        ABCAAAA.........................AAAABBA
        .AA.................................AA.
        """)

    static let candyBluePalette: Palette = [
        "A": 0x3A86A0,
        "B": 0xFFFFFF,
        "C": 0x6FCBE6,
    ]

    static let candyYellowFront = Layer(x: -19, y: -16, """
        .A...................................A.
        ABA.................................ABA
        ABCA...............................ACBA
        ABCBA..........AAAAAAAAA..........ABCBA
        ABCBCA.......AABBBBBBBBBAA.......ACBCBA
        ABCBCBA....AABBBBBBBBBBBBBAA....ABCBCBA
        ABCBCBA...ABBBBBBBBBBBBBBBBBA...ABCBCBA
        ABCBCBBA.ABBBBBBBBBBBBBBBBBBBA.ABBCBCBA
        ABCBCBBBAABBBBBBBBBBBBBBBBBBBAABBBCBCBA
        ABCBCBABBABBBBBBBBBBBBBBBBBBBABBABCBCBA
        ABCBCBBBBABBBBBBBBBABBBBBBBBBABBBBCBCBA
        ABCBCBAABABBBBAAAAA.AAAAABBBBABAABCBCBA
        ABCBCBBBBABBBA...........ABBBABBBBCBCBA
        ABCBCBBBBABB...............BBABBBBCBCBA
        ABCBCBBAAAA.................AAAABBCBCBA
        ABCAAAA.........................AAAACBA
        .AA.................................AA.
        """)

    static let candyYellowPalette: Palette = [
        "A": 0xB07A14,
        "B": 0xFBC23C,
        "C": 0x8ADBE6,
    ]

    static let candyMintFront = Layer(x: -19, y: -16, """
        .A...................................A.
        ABA.................................ABA
        ABCA...............................ACBA
        ABCBA..........AAAAAAAAA..........ABCBA
        ABCBCA.......AABBBBBBBBBAA.......ACBCBA
        ABCBCBA....AABBBBBBBBBBBBBAA....ABCBCBA
        ABCBCBA...ABBBBBBBBBBBBBBBBBA...ABCBCBA
        ABCBCBBA.ABBBBBBBBBBBBBBBBBBBA.ABBCBCBA
        ABCBCBBBAABBBBBBBBBBBBBBBBBBBAABBBCBCBA
        ABCBCBABBABBBBBBBBBBBBBBBBBBBABBABCBCBA
        ABCBCBBBBABBBBBBBBBABBBBBBBBBABBBBCBCBA
        ABCBCBAABABBBBAAAAA.AAAAABBBBABAABCBCBA
        ABCBCBBBBABBBA...........ABBBABBBBCBCBA
        ABCBCBBBBABB...............BBABBBBCBCBA
        ABCBCBBAAAA.................AAAABBCBCBA
        ABCAAAA.........................AAAACBA
        .AA.................................AA.
        """)

    static let candyMintPalette: Palette = [
        "A": 0x4F9468,
        "B": 0xA4DDB4,
        "C": 0xFFFFFF,
    ]

    static let candyLemonFront = Layer(x: -19, y: -16, """
        .A...................................A.
        ABA.................................ACA
        ABCA...............................ADCA
        ACCCA..........AAAAAAAAA..........ACCCA
        ACCCCA.......AABBCCCDDCCAA.......ACCCCA
        ADCCCBA....AACCBBCCCDDCCCBAA....ACCBBCA
        ADCCCBA...ACCCCCCCCCCCCCCCCCA...ACCBBCA
        ACCCCCCA.ACCCCCCCCCCCCCCCCCCCA.ACCCCCCA
        ACCCCCCCAABBCCCDDCCCBBCCCDDCCAACCCCCCCA
        ABCCCDACCABBCCCDDCCCBBCCCDDCCABBACCDDCA
        ABCCCDDCCACCCCCCCCCACCCCCCCCCABBCCCDDCA
        ACCCCCAACACCCCAAAAA.AAAAACCCCACAACCCCCA
        ACCCCCCCCADDCA...........ABCCACCCCCCCCA
        ADCCCBBCCADD...............CCADDCCCBBCA
        ADCCCBBAAAA.................AAAACCCBBCA
        ACCAAAA.........................AAAACCA
        .AA.................................AA.
        """)

    static let candyLemonPalette: Palette = [
        "A": 0xB98A3A,
        "B": 0xF59A3C,
        "C": 0xFFFFFF,
        "D": 0xFBC93A,
    ]

    static let candyDotsFront = Layer(x: -19, y: -16, """
        .A...................................A.
        ABA.................................ACA
        ABCA...............................ADCA
        ACCCA..........AAAAAAAAA..........ACCCA
        ACCCCA.......AABBCCCDDCCAA.......ACCCCA
        ADCCCBA....AACCBBCCCDDCCCBAA....ACCBBCA
        ADCCCBA...ACCCCCCCCCCCCCCCCCA...ACCBBCA
        ACCCCCCA.ACCCCCCCCCCCCCCCCCCCA.ACCCCCCA
        ACCCCCCCAABBCCCDDCCCBBCCCDDCCAACCCCCCCA
        ABCCCDACCABBCCCDDCCCBBCCCDDCCABBACCDDCA
        ABCCCDDCCACCCCCCCCCACCCCCCCCCABBCCCDDCA
        ACCCCCAACACCCCAAAAA.AAAAACCCCACAACCCCCA
        ACCCCCCCCADDCA...........ABCCACCCCCCCCA
        ADCCCBBCCADD...............CCADDCCCBBCA
        ADCCCBBAAAA.................AAAACCCBBCA
        ACCAAAA.........................AAAACCA
        .AA.................................AA.
        """)

    static let candyDotsPalette: Palette = [
        "A": 0xA8566A,
        "B": 0x74CFD2,
        "C": 0xFFFFFF,
        "D": 0xEE6F86,
    ]

    static let hats: [Hat] = [
        Hat(id: "none", name: "None", front: nil, back: nil, palette: [:], showsScarf: true),
        Hat(id: "princess", name: "Princess", front: princessFront, back: princessBack, palette: princessPalette, showsScarf: false),
        Hat(id: "knitted", name: "Knitted", front: knittedFront, back: nil, palette: knittedPalette, showsScarf: true),
        Hat(id: "bonnet", name: "Bonnet", front: bonnetFront, back: nil, palette: bonnetPalette, showsScarf: false),
        Hat(id: "frog", name: "Frog", front: frogFront, back: nil, palette: frogPalette, showsScarf: true),
        Hat(id: "candyPink", name: "Candy: Pink", front: candyPinkFront, back: nil, palette: candyPinkPalette, showsScarf: true),
        Hat(id: "candyBlue", name: "Candy: Blue", front: candyBlueFront, back: nil, palette: candyBluePalette, showsScarf: true),
        Hat(id: "candyYellow", name: "Candy: Yellow", front: candyYellowFront, back: nil, palette: candyYellowPalette, showsScarf: true),
        Hat(id: "candyMint", name: "Candy: Mint", front: candyMintFront, back: nil, palette: candyMintPalette, showsScarf: true),
        Hat(id: "candyLemon", name: "Candy: Lemon", front: candyLemonFront, back: nil, palette: candyLemonPalette, showsScarf: true),
        Hat(id: "candyDots", name: "Candy: Dots", front: candyDotsFront, back: nil, palette: candyDotsPalette, showsScarf: true),
    ]
}

MainActor.assumeIsolated {
    let app = NSApplication.shared
    app.setActivationPolicy(.accessory)
    let cat = Cat()
    let statusItem = NSStatusBar.system.statusItem(withLength: NSStatusItem.variableLength)
    statusItem.button?.title = "🐈"
    statusItem.menu = cat.menu
    withExtendedLifetime((cat, statusItem)) {
        app.run()
    }
}
