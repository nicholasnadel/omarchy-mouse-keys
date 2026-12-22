import QtQuick
import Quickshell
import Quickshell.Io
import qs.Commons
import qs.Commons as Commons
import qs.Ui

Column {
  id: pad
  property QtObject bar: null
  property bool opened: false
  property int cursor: 0
  property bool installed: false
  property bool loaded: false
  property bool running: false
  property bool failed: false
  property var tuning: [1, 8, 100, 100]
  readonly property string launcher: Quickshell.env("HOME") + "/.local/bin/thumbpoint-zone"
  readonly property color ink: bar ? bar.foreground : Commons.Color.foreground
  readonly property int lastRow: installed ? 3 : 1
  spacing: Style.space(12)

  Translations { id: trPad; directory: Qt.resolvedUrl("i18n") }

  function refresh() {
    if (opened && !read.running && !write.running && !saveTimer.running) read.running = true
  }
  function run(args) {
    if (write.running) return
    failed = false
    write.command = ["/usr/bin/python3", launcher].concat(args)
    write.running = true
  }
  function change(index, value) {
    var copy = tuning.slice()
    copy[index] = Math.round(value)
    tuning = copy
    saveTimer.restart()
  }
  function activate() {
    if (cursor === 1) {
      if (installed) toggle.toggled()
      else setup.clicked()
    } else if (installed && cursor === 3) reset.clicked()
  }
  function adjust(dx) {
    if (installed && cursor === 2) rate.adjust(dx)
  }

  onOpenedChanged: refresh()
  Component.onCompleted: refresh()
  Timer {
    interval: 3000
    repeat: true
    running: pad.opened
    onTriggered: pad.refresh()
  }
  Timer {
    id: saveTimer
    interval: 140
    onTriggered: {
      if (write.running) restart()
      else pad.run(["settings"].concat(pad.tuning.map(String)))
    }
  }
  Process {
    id: read
    command: ["/usr/bin/python3", pad.launcher, "panel"]
    stdout: StdioCollector { id: output; waitForEnd: true }
    onExited: function(code) {
      if (write.running || saveTimer.running) return
      pad.loaded = true
      try {
        var response = JSON.parse(output.text)
        if (code !== 0 || !Array.isArray(response.settings) || response.settings.length !== 4
            || !response.settings.every(Number.isInteger) || typeof response.active !== "boolean")
          throw new Error()
        pad.running = response.active
        pad.tuning = response.settings
        pad.installed = true
      } catch (_) {
        pad.installed = false
        pad.running = false
      }
    }
  }
  Process {
    id: write
    onExited: function(code) {
      pad.failed = code !== 0
      pad.refresh()
    }
  }

  component Label: Text {
    textFormat: Text.PlainText
    color: pad.ink
    font.family: pad.bar ? pad.bar.fontFamily : Style.font.family
    font.pixelSize: Style.font.bodySmall
    wrapMode: Text.WordWrap
  }
  component Scale: Column {
    id: scaleRow
    required property string title
    required property int index
    required property int row
    property int low: 4
    property int high: 16
    property int increment: 1
    property string format: trPad.t("pad.steps")
    width: parent.width
    spacing: Style.space(3)
    function adjust(dx) {
      pad.change(index, Math.max(low, Math.min(high, pad.tuning[index] + dx * increment)))
    }
    Row {
      width: parent.width
      Label {
        width: parent.width - amount.implicitWidth
        text: scaleRow.title
        color: pad.cursor === scaleRow.row ? Commons.Color.accent : pad.ink
      }
      Label {
        id: amount
        color: Qt.alpha(pad.ink, 0.78)
        text: scaleRow.format.arg(Commons.I18n.formatNumber(
            slider.dragging ? Math.round(slider.liveValue) : pad.tuning[scaleRow.index]))
      }
    }
    PanelSlider {
      id: slider
      bar: pad.bar
      width: parent.width
      minimum: scaleRow.low
      maximum: scaleRow.high
      integer: true
      step: scaleRow.increment
      value: pad.tuning[scaleRow.index]
      fillColor: Commons.Color.accent
      knobColor: pad.ink
      trackColor: Qt.alpha(pad.ink, 0.14)
      onReleased: function(value) { pad.change(scaleRow.index, value) }
    }
  }

  PanelSeparator { foreground: pad.ink }
  Row {
    width: parent.width
    Label {
      width: parent.width - toggle.width
      anchors.verticalCenter: parent.verticalCenter
      font.bold: true
      font.pixelSize: Style.font.body
      text: trPad.t("pad.title")
    }
    ToggleSwitch {
      id: toggle
      visible: pad.installed
      checked: pad.running
      busy: write.running
      hasCursor: pad.cursor === 1
      onToggled: pad.run([pad.running ? "off" : "on"])
    }
  }
  Row {
    width: parent.width
    spacing: Style.space(14)
    Rectangle {
      width: Style.space(100)
      height: Style.space(64)
      radius: Style.space(6)
      color: Qt.alpha(pad.ink, 0.035)
      border.color: Qt.alpha(pad.ink, 0.4)
      anchors.verticalCenter: parent.verticalCenter
      Rectangle {
        width: parent.width * 0.42
        height: parent.height * 0.32
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        anchors.topMargin: Style.space(3)
        color: Qt.alpha(Commons.Color.accent, 0.25)
        radius: Style.space(3)
        Label {
          anchors.centerIn: parent
          text: "↻"
          font.pixelSize: Style.font.subtitle
          color: Commons.Color.accent
        }
      }
    }
    Label {
      width: parent.width - Style.space(114)
      anchors.verticalCenter: parent.verticalCenter
      text: trPad.t("pad.hint")
    }
  }

  Scale {
    id: rate
    visible: pad.installed
    row: 2
    index: 1
    title: trPad.t("pad.rate")
  }

  Label {
    width: parent.width
    color: Qt.alpha(pad.ink, 0.78)
    text: pad.installed ? trPad.t("pad.session") : trPad.t("pad.install")
    visible: pad.loaded
  }
  Label {
    width: parent.width
    text: trPad.t("pad.failure")
    visible: pad.failed
  }
  Button {
    id: setup
    visible: pad.loaded && !pad.installed
    text: trPad.t("pad.guide")
    bordered: true
    hasCursor: pad.cursor === 1
    onClicked: Qt.openUrlExternally("https://github.com/nicholasnadel/omarchy-mouse-keys#trackpad")
  }
  Button {
    id: reset
    visible: pad.installed
    hasCursor: pad.cursor === 3
    bordered: true
    text: trPad.t("pad.reset")
    onClicked: { pad.tuning = [1, 8, 100, 100]; saveTimer.restart() }
  }
}
