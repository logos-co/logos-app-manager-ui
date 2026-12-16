import QtQuick
import QtQuick.Layouts

import Logos.Controls
import Logos.Theme

// A repository's section in the list: its title and how many apps it has,
// over a rule. The first section has no gap above it.
ColumnLayout {
    id: root

    property string title: ""
    property int count: 0
    property bool first: false
    // This repository's batch from Basecamp's link dialog, or undefined:
    // {state, total, done, failed, position, percent} (AppManager::batches()).
    property var progress: undefined

    QtObject {
        id: d

        readonly property bool hasProgress: !!root.progress && root.progress.total > 0
        readonly property bool installing: d.hasProgress && root.progress.state === "installing"
        readonly property string progressText: !d.hasProgress ? ""
            : d.installing ? qsTr("Installing %1 of %2 · %3%").arg(root.progress.position)
                                 .arg(root.progress.total).arg(root.progress.percent)
            : root.progress.failed > 0 ? qsTr("Installed %1 of %2 · %3 not installed")
                                             .arg(root.progress.done).arg(root.progress.total)
                                             .arg(root.progress.failed)
            : qsTr("Installed %1 of %2").arg(root.progress.done).arg(root.progress.total)
    }

    spacing: 0

    RowLayout {
        Layout.fillWidth: true
        Layout.topMargin: root.first ? 0 : Theme.spacing.large
        spacing: Theme.spacing.small

        LogosText {
            id: titleLabel
            objectName: "appSection.title"
            text: root.title
            font.pixelSize: Theme.typography.subtitleText
            font.weight: Theme.typography.weightMedium
            color: Theme.palette.textSecondary
            elide: Text.ElideRight
            Layout.fillWidth: true

            HoverHandler { id: titleHover }
            LogosToolTip {
                text: root.title
                placement: LogosToolTip.Top
                visible: titleHover.hovered && titleLabel.truncated
            }
        }

        // One line for the whole batch, on the title's own row.
        LogosProgressBar {
            objectName: "appSection.progressBar"
            Layout.preferredWidth: Theme.spacing.large * 4
            Layout.alignment: Qt.AlignVCenter
            visible: d.installing
            from: 0
            to: 100
            value: d.installing ? root.progress.percent : 0
        }

        LogosText {
            objectName: "appSection.progress"
            visible: d.hasProgress
            text: d.progressText
            font.pixelSize: Theme.typography.secondaryText
            color: d.hasProgress && !d.installing && root.progress.failed > 0
                   ? Theme.palette.error : Theme.palette.textSecondary
        }

        LogosText {
            objectName: "appSection.count"
            text: "(" + root.count + ")"
            font.pixelSize: Theme.typography.secondaryText
            color: Theme.palette.textTertiary
        }
    }

    Rectangle {
        Layout.fillWidth: true
        Layout.preferredHeight: Theme.size.borderWidth
        Layout.topMargin: Theme.spacing.medium
        Layout.bottomMargin: Theme.spacing.medium
        color: Theme.palette.borderSubtle
        opacity: 0.5
    }
}
