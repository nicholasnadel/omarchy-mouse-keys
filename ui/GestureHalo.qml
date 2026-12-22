import QtQuick
import Quickshell
import Quickshell.Io
import Quickshell.Wayland
import qs.Commons as Commons

// One instance per bar. Only the screen under the pointer maps a surface.
PanelWindow {
  id: halo
  required property var output
  property real px: 0
  property real py: 0
  property bool scrolling: false
  property double lastSignal: 0
  property string pending: ""
  property color tint: Commons.Color.accent
  screen: output
  visible: pulse.running && !!output
  implicitWidth: 88
  implicitHeight: 88
  color: "transparent"
  anchors { top: true; left: true }
  margins.left: output ? Math.max(0, Math.min(output.width - 88, Math.round(px) - 44)) : 0
  margins.top: output ? Math.max(0, Math.min(output.height - 88, Math.round(py) - 44)) : 0
  exclusionMode: ExclusionMode.Ignore
  WlrLayershell.namespace: "mouse-keys-halo"
  WlrLayershell.layer: WlrLayer.Overlay
  WlrLayershell.keyboardFocus: WlrKeyboardFocus.None
  mask: Region {}

  FileView {
    path: Quickshell.env("XDG_RUNTIME_DIR") + "/thumbpoint-zone-pulse"
    watchChanges: true
    printErrors: false
    onFileChanged: reload()
    onLoaded: {
      const parts = text().trim().split(" ")
      const time = Number(parts[0])
      if (!Number.isFinite(time) || time <= halo.lastSignal || Math.abs(Date.now() - time) > 300) return
      if (parts[1] !== "scroll" && parts[1] !== "point") return
      halo.lastSignal = time
      halo.pending = parts[1]
      if (!cursor.running) cursor.running = true
    }
  }
  Process {
    id: cursor
    command: ["/usr/bin/hyprctl", "-j", "cursorpos"]
    stdout: StdioCollector { id: pos; waitForEnd: true }
    onExited: function(code) {
      if (code || !halo.output || Date.now() - halo.lastSignal > 300) return
      let point
      try { point = JSON.parse(pos.text) } catch (_) { return }
      const x = point.x - halo.output.x
      const y = point.y - halo.output.y
      if (!(x >= 0 && y >= 0 && x < halo.output.width && y < halo.output.height)) return
      halo.px = x
      halo.py = y
      halo.scrolling = halo.pending === "scroll"
      glyph.requestPaint()
      pulse.restart()
    }
  }

  Canvas {
    id: glyph
    width: 88
    height: 88
    x: halo.px - halo.margins.left - 44
    y: halo.py - halo.margins.top - 44
    opacity: 0
    onPaint: {
      const c = getContext("2d")
      c.reset()
      c.translate(44, 44)
      c.lineCap = "round"
      function arc(r, a, b, weight, color, alpha) {
        c.beginPath()
        c.lineWidth = weight
        c.strokeStyle = Qt.alpha(color, alpha)
        c.arc(0, 0, r, a, b)
        c.stroke()
      }
      const accent = halo.tint
      const bg = Commons.Color.background
      arc(27, 0, 2*Math.PI, 1, accent, 0.25)
      const count = halo.scrolling ? 2 : 1
      for (let i = 0; i < count; ++i) {
        const start = halo.scrolling ? i*Math.PI - 0.95 : -3.7
        const end = start + (halo.scrolling ? 1.9 : 4.55)
        arc(27, start, end, 4, bg, 0.52)
        arc(27, start, end, 7, accent, 0.12)
        arc(27, start, end, 2, accent, 1)
        arc(27, end - 0.12, end, 2.6, Commons.Color.foreground, 1)
      }
    }
  }
  ParallelAnimation {
    id: pulse
    NumberAnimation { target: glyph; property: "scale"; from: 0.58; to: 1.16; duration: 430; easing.type: Easing.OutCubic }
    NumberAnimation { target: glyph; property: "rotation"; from: -28; to: 18; duration: 430; easing.type: Easing.OutQuad }
    SequentialAnimation {
      NumberAnimation { target: glyph; property: "opacity"; from: 0; to: 0.9; duration: 65 }
      PauseAnimation { duration: 85 }
      NumberAnimation { target: glyph; property: "opacity"; to: 0; duration: 280; easing.type: Easing.InQuad }
    }
  }
}
