import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The struggle wall: what students say they're stuck on, anonymously, and the
// morning summary of it. Posts arrive from pim into struggles.md; nobody, the
// teacher included, sees who wrote them.
ColumnLayout {
    id: view
    spacing: 12
    readonly property var wall: backend.struggles
    readonly property var posts: wall.posts || []

    RowLayout {
        Layout.fillWidth: true
        spacing: 8
        Label {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            textFormat: Text.PlainText
            color: win.dim
            text: {
                if (view.posts.length === 0)
                    return view.wall.sample ? qsTr("No posts yet.")
                                            : qsTr("No posts yet. Students will post here anonymously from pim, the school messenger.")
                let parts = [qsTr("%n post(s) in the last 7 days", "", view.wall.week || 0),
                             qsTr("%1 new since the last summary").arg(view.wall.fresh || 0)]
                if ((view.wall.forTeacher || 0) > 0)
                    parts.push(qsTr("%n to read yourself", "", view.wall.forTeacher))
                return parts.join("  ·  ")
            }
        }
        Switch {
            text: qsTr("Every morning")
            checked: backend.morningOn
            // Shows what systemd says, not just the click, so a failure flips it back.
            onToggled: {
                backend.setMorningOn(checked)
                checked = Qt.binding(() => backend.morningOn)
            }
            ToolTip.visible: hovered
            ToolTip.text: qsTr("At 6:30 on school days, a summary for every class with posts")
        }
        Button {
            text: backend.summarizing ? qsTr("Summarizing…") : qsTr("Summarize now")
            highlighted: true
            Material.foreground: theme.accentForeground
            enabled: !backend.summarizing && view.posts.length > 0
            onClicked: backend.summarizeStruggles()
            ToolTip.visible: hovered
            ToolTip.text: view.wall.ai ? qsTr("Your AI agent reads this week's posts and writes the trends")
                                       : qsTr("Groups this week's posts by objective, on this computer. No AI reads a real class's posts until your school's AI policy allows it")
        }
    }

    GridLayout {
        Layout.fillWidth: true
        Layout.fillHeight: true
        columns: win.width < 1000 ? 1 : 2
        columnSpacing: 16
        rowSpacing: 16

        // ---- The morning summary ----
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 3
            radius: theme.radius
            color: win.surface
            border.color: win.line

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 20
                spacing: 8
                Label {
                    text: qsTr("Summary")
                    font.pixelSize: 18
                    font.weight: Font.DemiBold
                    color: win.ink
                }
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    textFormat: Text.PlainText
                    color: win.dim
                    font.pixelSize: 13
                    text: view.wall.summaryWhen ? qsTr("Written %1").arg(view.wall.summaryWhen)
                          : view.wall.ai ? qsTr("None yet. Press Summarize now, or turn on Every morning.")
                          : qsTr("None yet. A real class's summary is worked out by code until your school's AI policy allows your agent to read posts.")
                }
                ScrollView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    visible: (view.wall.summary || "") !== ""
                    TextArea {
                        objectName: "struggleSummary"
                        readOnly: true
                        wrapMode: Text.WordWrap
                        // Markdown that Backend has made inert: no images or HTML.
                        textFormat: Text.MarkdownText
                        text: view.wall.summary || ""
                        color: win.ink
                        background: null
                    }
                }
                Item { Layout.fillHeight: true; visible: (view.wall.summary || "") === "" }
            }
        }

        // ---- Every post, newest first ----
        Rectangle {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 2
            radius: theme.radius
            color: win.surface
            border.color: win.line

            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 20
                spacing: 8
                Label {
                    text: qsTr("Posts")
                    font.pixelSize: 18
                    font.weight: Font.DemiBold
                    color: win.ink
                }
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    textFormat: Text.PlainText
                    color: win.dim
                    font.pixelSize: 13
                    text: qsTr("Anonymous: no names are kept, not even for you. Outlined posts may be about more than schoolwork. Delete a line in struggles.md to remove a post.")
                }
                ListView {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    clip: true
                    spacing: 6
                    model: view.posts
                    ScrollBar.vertical: ScrollBar {}
                    section.property: "day"
                    section.delegate: Label {
                        required property string section
                        width: ListView.view.width
                        topPadding: 8
                        textFormat: Text.PlainText
                        text: section
                        color: win.dim
                        font.pixelSize: 12
                        font.weight: Font.DemiBold
                        font.capitalization: Font.AllUppercase
                    }
                    delegate: Rectangle {
                        id: post
                        required property var modelData
                        width: ListView.view.width - 12
                        implicitHeight: postColumn.implicitHeight + 16
                        radius: Math.min(6, theme.radius)
                        color: modelData.fresh ? Qt.rgba(1, 1, 1, 0.05) : "transparent"
                        border.color: modelData.forTeacher ? theme.accent : win.line

                        ColumnLayout {
                            id: postColumn
                            anchors.left: parent.left
                            anchors.right: parent.right
                            anchors.top: parent.top
                            anchors.margins: 8
                            spacing: 2
                            Label {
                                Layout.fillWidth: true
                                textFormat: Text.PlainText
                                font.pixelSize: 12
                                color: post.modelData.forTeacher ? theme.accent : win.dim
                                text: post.modelData.forTeacher
                                      ? qsTr("%1 · Read this yourself").arg(post.modelData.time)
                                      : post.modelData.fresh ? qsTr("%1 · new").arg(post.modelData.time) : post.modelData.time
                                elide: Text.ElideRight
                            }
                            Label {
                                Layout.fillWidth: true
                                wrapMode: Text.WordWrap
                                textFormat: Text.PlainText
                                text: post.modelData.text
                                color: win.ink
                            }
                        }
                    }
                }
            }
        }
    }
}
