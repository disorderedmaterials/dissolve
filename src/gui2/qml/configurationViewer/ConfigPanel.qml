import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import "../DissolvePeriodicTableModule"

Rectangle {
    id: root
    property real scale: configurationScale.value
    property var configuration: configPickerModel.configuration.configuration
    property var colours: elementColours.colours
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



        GroupBox {
            Layout.fillWidth: true
            Layout.columnSpan: 2
            title: "ElementColours"
            GridLayout {
                anchors.fill: parent
                columns: 3
                Repeater {
                    model: elementColours
                    Label {
                        required property string element
                        required property color colour
                        required property int index

                        Layout.column: 0
                        Layout.row: index
                        text: element
                        color: colour
                    }
                }
                Repeater {
                    model: elementColours
                    Button {
                        id: cb
                        required property string element
                        required property color colour
                        required property int index

                        Layout.column: 1
                        Layout.row: index
                        icon.source: "qrc:/DissolveIconsModule/palette.svg"
                        onClicked: {
                            colorDialog.open()
                        }

                        ColorDialog {
                            id: colorDialog
                            selectedColor: colour
                            onAccepted: {
                                elementColours.setData(elementColours.index(index, 0), selectedColor, Qt.UserRole + 2)
                            }
                        }
                    }
                }
                Repeater {
                    model: elementColours
                    Button {
                        Layout.fillWidth: true
                        Layout.column: 2
                        Layout.row: index
                        icon.source: "qrc:/DissolveIconsModule/trash.svg"
                        onClicked: elementColours.remove(element)
                    }
                }

                ElementComboBox {id: elementBox}

                Button {
                    icon.source: "qrc:/DissolveIconsModule/add.svg"
                    Layout.fillWidth: true
                    Layout.columnSpan: 2
                    onClicked: {
                        elementColours.append( elementBox.currentText,  Qt.rgba(1.0, 0.0, 1.0, 1.0))
                    }
                }
            }
        }
    }

    ConfigurationPickerModel {
        id: configPickerModel

        graph: root.graph
        name: configurationPicker.currentText
    }

    ElementColourModel {
        id: elementColours
    }

    function reset() { configPickerModel.reset(); }
}
