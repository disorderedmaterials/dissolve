import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root
    property real scale: configurationScale.value
    property var configuration: configPickerModel.configuration.configuration
    required property var graph

    width: body.implicitWidth
    GridLayout {
        id: body
        anchors.fill: parent
        columns: 2

        Label {
            Layout.alignment: Qt.AlignVCenter
            Layout.fillWidth: false
            text: "Configuration"
        }
        ComboBox {
            id: configurationPicker

            Layout.fillWidth: false
            editable: true
            model: configPickerModel
            textRole: "display"
        }

        Label {
            Layout.alignment: Qt.AlignVCenter
            Layout.fillWidth: false
            text: "Scale"
        }
        Slider {
            id: configurationScale

            Layout.fillWidth: true
            from: 1.0
            to: 200.0
            value: 100.0
        }
    }

    ConfigurationPickerModel {
        id: configPickerModel

        graph: root.graph
        name: configurationPicker.currentText
    }

    function reset() { configPickerModel.reset(); }
}
