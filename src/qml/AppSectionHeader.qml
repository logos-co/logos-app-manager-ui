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

    spacing: 0

    QtObject {
        id: d

        readonly property bool hasProgress: !!root.progress && root.progress.total > 0
        readonly property bool installing: d.hasProgress && root.progress.state === "installing"

        function progressText() {
            if (!d.hasProgress) return ""
            const p = root.progress
            if (d.installing)
                return qsTr("Installing %1 of %2 · %3%").arg(p.position).arg(p.total).arg(p.percent)
            if (p.failed > 0)
                return qsTr("Installed %1 of %2 · %3 not installed").arg(p.done).arg(p.total).arg(p.failed)
            return qsTr("Installed %1 of %2").arg(p.done).arg(p.total)
        }
    }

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

        LogosText {
            objectName: "appSection.count"
            text: "(" + root.count + ")"
            font.pixelSize: Theme.typography.secondaryText
            color: Theme.palette.textTertiary
        }
    }

    // The batch, on a line of its own under the title, so at a phone's width
    // neither the repository's name nor the count gives way to the other.
    RowLayout {
        Layout.fillWidth: true
        Layout.topMargin: Theme.spacing.small
        visible: d.hasProgress
        spacing: Theme.spacing.small

        LogosProgressBar {
            objectName: "appSection.progressBar"
            Layout.preferredWidth: 80
            Layout.alignment: Qt.AlignVCenter
            visible: d.installing
            from: 0
            to: 100
            value: d.installing ? root.progress.percent : 0
        }

        LogosText {
            objectName: "appSection.progress"
            text: d.progressText()
            elide: Text.ElideRight
            Layout.fillWidth: true
            font.pixelSize: Theme.typography.secondaryText
            color: d.hasProgress && !d.installing && root.progress.failed > 0
                   ? Theme.palette.error : Theme.palette.textSecondary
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
