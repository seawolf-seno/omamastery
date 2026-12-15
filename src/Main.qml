import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1180
    height: 760
    minimumWidth: 640
    minimumHeight: 520
    visible: true
    title: backend.current.name ? backend.current.name + " · OmaMastery" : "OmaMastery"
    color: "#0e0e10"

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius

    property bool helpVisible: false
    property bool setupVisible: startInSetup
    // Archive or delete, waiting for the teacher to confirm.
    property var classAction: ({ kind: "", id: "", name: "" })
    function confirmClassAction(kind, id, name) {
        win.classAction = { kind: kind, id: id, name: name }
        classActionDialog.open()
    }
    function openSetup() { setup.start(""); win.setupVisible = true }
    function whenText(c) {
        if (!c.day && !c.block) return qsTr("Day and block not set")
        return qsTr("%1 day · Block %2").arg(c.day || "?").arg(c.block || "?")
    }
    property int tab: 0
    readonly property color ink: "#e8e8ea"
    readonly property color dim: "#9a9aa2"
    readonly property color line: "#2a2a30"
    readonly property color surface: "#16161a"

    // Levels shade the accent from faint to full; none of them is red,
    // because "not yet" isn't a failure.
    function levelFill(level) {
        const i = backend.levelNames.indexOf(level)
        if (i <= 0) return "transparent"
        const c = Qt.color(theme.accent)
        return Qt.rgba(c.r, c.g, c.b, [0, 0.16, 0.36, 0.62, 0.92][i])
    }
    function levelInk(level) {
        return backend.levelNames.indexOf(level) >= 3 ? theme.accentForeground : win.ink
    }
    function levelOf(student, objective) {
        return backend.levels[student + "|" + objective] || ""
    }

    Shortcut { sequence: "?"; context: Qt.ApplicationShortcut; enabled: !win.setupVisible; onActivated: win.helpVisible = !win.helpVisible }
    Shortcut { sequence: "Esc"; context: Qt.ApplicationShortcut; enabled: win.helpVisible; onActivated: win.helpVisible = false }
    Shortcut { sequence: "Q"; context: Qt.ApplicationShortcut; enabled: !win.setupVisible; onActivated: Qt.quit() }
    Shortcut { sequence: "1"; context: Qt.ApplicationShortcut; enabled: !win.setupVisible; onActivated: win.tab = 0 }
    Shortcut { sequence: "2"; context: Qt.ApplicationShortcut; enabled: !win.setupVisible; onActivated: win.tab = 1 }
    Shortcut { sequence: "3"; context: Qt.ApplicationShortcut; enabled: !win.setupVisible; onActivated: win.tab = 2 }
    Shortcut { sequence: "4"; context: Qt.ApplicationShortcut; enabled: !win.setupVisible; onActivated: win.tab = 3 }
    Shortcut { sequences: ["J", "Down"]; context: Qt.ApplicationShortcut; enabled: !win.setupVisible; onActivated: backend.selectClass(backend.currentIndex + 1) }
    Shortcut { sequences: ["K", "Up"]; context: Qt.ApplicationShortcut; enabled: !win.setupVisible; onActivated: backend.selectClass(backend.currentIndex - 1) }
    Shortcut { sequence: "N"; context: Qt.ApplicationShortcut; enabled: !win.setupVisible; onActivated: backend.goToNow() }
    Shortcut { sequence: "Space"; context: Qt.ApplicationShortcut; enabled: !win.setupVisible; onActivated: backend.askAgent("next") }
    Shortcut { sequence: "O"; context: Qt.ApplicationShortcut; enabled: !win.setupVisible; onActivated: backend.openFolder() }

    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: Qt.application.layoutDirection === Qt.RightToLeft
        LayoutMirroring.childrenInherit: true

        // ---- First run: nothing in ~/Classes yet ----
        Column {
            anchors.centerIn: parent
            spacing: 16
            visible: backend.classes.length === 0
            width: 460

            Label {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                text: qsTr("No classes yet")
                font.pixelSize: 26
                font.weight: Font.DemiBold
                color: win.ink
            }
            Label {
                width: parent.width
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WordWrap
                textFormat: Text.PlainText
                text: qsTr("OmaMastery keeps each class as plain files in %1, so you and your agent can both work on them. Bring in your classes from Canvas, or try made-up sample classes first.").arg(backend.root)
                color: win.dim
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Connect to Canvas")
                highlighted: true
                Material.foreground: theme.accentForeground
                onClicked: win.openSetup()
            }
            Button {
                anchors.horizontalCenter: parent.horizontalCenter
                text: qsTr("Try sample classes")
                flat: true
                onClicked: backend.setUpSample()
            }
        }

        RowLayout {
            anchors.fill: parent
            spacing: 0
            visible: backend.classes.length > 0

            ClassRail {
                Layout.fillHeight: true
                Layout.preferredWidth: win.width < 1000 ? 190 : 250
            }

            Rectangle { Layout.fillHeight: true; width: 1; color: win.line }

            ColumnLayout {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.margins: win.width < 1000 ? 16 : 24
                spacing: 16

                // ---- Header: the class, when it meets, the agent ----
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 12

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 2
                        Label {
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            textFormat: Text.PlainText
                            text: backend.current.name || ""
                            font.pixelSize: win.width < 1000 ? 22 : 28
                            font.weight: Font.DemiBold
                            color: win.ink
                        }
                        Label {
                            textFormat: Text.PlainText
                            color: win.dim
                            text: {
                                const c = backend.current
                                let parts = [win.whenText(c),
                                             qsTr("%n students", "", backend.students.length)]
                                if (backend.currentIndex === backend.nowIndex) parts.push(backend.nowText.split(" · ").slice(2).join(" · "))
                                if (c.sample) parts.push(qsTr("sample class, made-up students"))
                                return parts.filter(p => p).join("  ·  ")
                            }
                        }
                    }

                }

                Label {
                    Layout.fillWidth: true
                    visible: backend.error !== ""
                    wrapMode: Text.WordWrap
                    textFormat: Text.PlainText
                    text: qsTr("Couldn't read a file: %1").arg(backend.error)
                    color: theme.accent
                }

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 8

                    TabBar {
                        id: tabs
                        currentIndex: win.tab
                        onCurrentIndexChanged: win.tab = currentIndex
                        background: Rectangle { color: "transparent" }
                        TabButton { text: qsTr("Today"); width: implicitWidth + 16 }
                        TabButton { text: qsTr("Mastery"); width: implicitWidth + 16 }
                        TabButton { text: qsTr("Plan"); width: implicitWidth + 16 }
                        TabButton {
                            text: (backend.struggles.forTeacher || 0) > 0 ? qsTr("Struggles •") : qsTr("Struggles")
                            width: implicitWidth + 16
                        }
                    }
                    Item { Layout.fillWidth: true }
                    Button {
                        text: qsTr("Open folder")
                        flat: true
                        visible: win.width >= 900
                        onClicked: backend.openFolder()
                    }
                    Button {
                        text: qsTr("Finish strong")
                        flat: true
                        enabled: backend.students.length > 0
                        onClicked: finishStrongDialog.open()
                        ToolTip.visible: hovered
                        ToolTip.text: qsTr("A card for each student: where their effort counts most before finals")
                    }
                    Button {
                        text: qsTr("Plan next steps")
                        highlighted: true
                        Material.foreground: theme.accentForeground
                        onClicked: backend.askAgent("next")
                        ToolTip.visible: hovered
                        ToolTip.text: qsTr("Opens your AI agent in this class's folder to suggest next steps")
                    }
                }

                StackLayout {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    currentIndex: win.tab
                    TodayView {}
                    MasteryView {}
                    PlanView {}
                    StrugglesView {}
                }

                Label {
                    Layout.fillWidth: true
                    textFormat: Text.PlainText
                    text: backend.status
                    color: win.dim
                    elide: Text.ElideRight
                    font.pixelSize: 13
                }
            }
        }

        // ---- Archive or delete a class: always confirmed first ----
        Dialog {
            id: classActionDialog
            anchors.centerIn: parent
            width: Math.min(parent.width - 48, 440)
            modal: true
            title: win.classAction.kind === "archive" ? qsTr("Archive %1?").arg(win.classAction.name)
                                                      : qsTr("Delete %1?").arg(win.classAction.name)
            Label {
                width: parent.width
                wrapMode: Text.WordWrap
                textFormat: Text.PlainText
                color: win.dim
                text: win.classAction.kind === "archive"
                      ? qsTr("It leaves OmaMastery and OmaClass. Every file stays, in ~/Classes/archive/%1/%2.").arg(backend.schoolYear).arg(win.classAction.id)
                      : qsTr("Its folder, roster, plan and mastery levels move to the Trash. You can restore them from the Trash until you empty it.")
            }
            footer: DialogButtonBox {
                Button {
                    text: qsTr("Cancel")
                    flat: true
                    DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
                }
                Button {
                    text: win.classAction.kind === "archive" ? qsTr("Archive") : qsTr("Delete")
                    highlighted: true
                    Material.foreground: theme.accentForeground
                    DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
                }
            }
            onAccepted: {
                if (win.classAction.kind === "archive") backend.archiveClass(win.classAction.id)
                else if (win.classAction.kind === "delete") backend.deleteClass(win.classAction.id)
            }
        }

        // ---- Finish Strong: a card per student before finals ----
        Dialog {
            id: finishStrongDialog
            anchors.centerIn: parent
            width: Math.min(parent.width - 48, 560)
            height: Math.min(parent.height - 48, implicitHeight)
            modal: true
            title: qsTr("Finish strong in %1").arg(backend.current.name || "")
            property var preview: ({})
            function refresh() { preview = backend.finishStrongPreview(whenField.text, noteField.text) }
            onAboutToShow: refresh()

            ColumnLayout {
                anchors.fill: parent
                spacing: 10
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    textFormat: Text.PlainText
                    color: win.dim
                    text: qsTr("Each student gets their own card: up to three objectives below Proficient, the level they're at and the one to aim for. Students at Proficient everywhere get a stretch toward Extending.")
                }
                TextField {
                    id: whenField
                    Layout.fillWidth: true
                    placeholderText: qsTr("When can they show it? (Thursday, Dec 10, in class)")
                    onTextChanged: finishStrongDialog.refresh()
                }
                TextField {
                    id: noteField
                    Layout.fillWidth: true
                    placeholderText: qsTr("A line of your own (optional)")
                    onTextChanged: finishStrongDialog.refresh()
                }
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    textFormat: Text.PlainText
                    readonly property var p: finishStrongDialog.preview
                    text: qsTr("%1 cards: %2 to work on first, %3 to stretch, %4 at Extending.").arg(p.cards || 0).arg(p.focus || 0).arg(p.stretch || 0).arg(p.extending || 0)
                          + ((p.noLevels || 0) > 0 ? " " + qsTr("%1 with no levels yet get no card.").arg(p.noLevels) : "")
                }
                Label {
                    text: qsTr("One of the cards:")
                    color: win.dim
                    visible: (finishStrongDialog.preview.example || "") !== ""
                }
                ScrollView {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 200
                    visible: (finishStrongDialog.preview.example || "") !== ""
                    TextArea {
                        readOnly: true
                        wrapMode: Text.WordWrap
                        textFormat: Text.PlainText
                        text: (finishStrongDialog.preview.subject || "") + "\n\n" + (finishStrongDialog.preview.example || "")
                    }
                }
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    textFormat: Text.PlainText
                    color: win.dim
                    readonly property var p: finishStrongDialog.preview
                    text: p.sample ? qsTr("A sample class: you can print its cards, but nothing is sent.")
                          : !p.canvas ? qsTr("Connect to Canvas (setup) to send cards as messages.")
                          : qsTr("Send in Canvas: each of %1 students gets only their own card, as a private message from you.").arg(p.withCanvas || 0)
                }
            }
            footer: DialogButtonBox {
                Button {
                    text: qsTr("Close")
                    flat: true
                    DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
                }
                Button {
                    text: qsTr("Print cards")
                    flat: true
                    enabled: (finishStrongDialog.preview.cards || 0) > 0
                    onClicked: backend.printFinishStrong(whenField.text, noteField.text)
                }
                Button {
                    text: backend.sending ? qsTr("Sending…") : qsTr("Send in Canvas…")
                    highlighted: true
                    Material.foreground: theme.accentForeground
                    readonly property var p: finishStrongDialog.preview
                    enabled: !backend.sending && !p.sample && p.canvas && (p.withCanvas || 0) > 0
                    onClicked: sendConfirm.open()
                }
            }
        }

        Dialog {
            id: sendConfirm
            anchors.centerIn: parent
            width: Math.min(parent.width - 48, 420)
            modal: true
            title: qsTr("Send %1 messages?").arg(finishStrongDialog.preview.withCanvas || 0)
            Label {
                width: parent.width
                wrapMode: Text.WordWrap
                textFormat: Text.PlainText
                color: win.dim
                text: qsTr("Each student in %1 gets their own card in Canvas Inbox. Sent messages can't be taken back.").arg(backend.current.name || "")
            }
            footer: DialogButtonBox {
                Button {
                    text: qsTr("Cancel")
                    flat: true
                    DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
                }
                Button {
                    text: qsTr("Send")
                    highlighted: true
                    Material.foreground: theme.accentForeground
                    DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
                }
            }
            onAccepted: {
                backend.sendFinishStrong(whenField.text, noteField.text)
                finishStrongDialog.close()
            }
        }

        // ---- One-time setup (omamastery://setup) ----
        SetupView {
            anchors.fill: parent
            visible: win.setupVisible
            onClosed: win.setupVisible = false
        }

        // ---- Keyboard help ----
        Rectangle {
            anchors.fill: parent
            visible: win.helpVisible
            color: Qt.rgba(0, 0, 0, 0.7)
            MouseArea { anchors.fill: parent; onClicked: win.helpVisible = false }

            Rectangle {
                anchors.centerIn: parent
                width: 520
                height: helpColumn.implicitHeight + 48
                radius: theme.radius
                color: win.surface
                border.color: win.line

                Column {
                    id: helpColumn
                    anchors.fill: parent
                    anchors.margins: 24
                    spacing: 8
                    Label { text: qsTr("Keyboard"); font.pixelSize: 20; font.weight: Font.DemiBold; color: win.ink }
                    Repeater {
                        model: [
                            ["1 2 3 4", qsTr("Today, Mastery, Plan, Struggles")],
                            ["J / K", qsTr("Next or previous class")],
                            ["N", qsTr("The class happening now")],
                            ["Space", qsTr("Plan next steps with your agent")],
                            ["O", qsTr("Open the class folder")],
                            [qsTr("Click / right-click"), qsTr("Raise or lower a mastery level")],
                            [qsTr("Arrows"), qsTr("Move between cells (after clicking one)")],
                            ["N B D P E", qsTr("Not yet, Beginning, Developing, Proficient, Extending")],
                            [qsTr("Click a group"), qsTr("Show or hide its objectives")],
                            [qsTr("Click an objective"), qsTr("Fill its empty cells")],
                            [qsTr("Click a name"), qsTr("That student's progress and next steps")],
                            ["?", qsTr("This help")],
                            ["Q", qsTr("Quit")]
                        ]
                        delegate: Row {
                            required property var modelData
                            spacing: 16
                            Label { width: 140; text: modelData[0]; color: theme.accent; font.family: "monospace" }
                            Label { text: modelData[1]; color: win.ink }
                        }
                    }
                }
            }
        }
    }
}
