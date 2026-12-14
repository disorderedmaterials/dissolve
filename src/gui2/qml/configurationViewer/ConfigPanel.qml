import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import "../DissolvePeriodicTableModule"

Rectangle {
    id: root

    property color background: "black"
    property var configuration: configPickerModel.configuration.configuration
    property var species: speciesPicker.species
    property bool filterSpecies: speciesToggle.checked == Qt.Checked
    property color defaultAtom: "white"
    required property var elementColours
    required property var graph
    property real scale: configurationScale.value

    function reset() {
        configPickerModel.reset();
    }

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
            text: "Filter By Species"
        }
        CheckBox {id: speciesToggle}
        Label {
            Layout.alignment: Qt.AlignVCenter
            Layout.fillWidth: false
            text: "Species"
        }
        ComboBox {
            id: speciesPicker

            Layout.fillWidth: false
            editable: true
            enabled: speciesToggle.checkState == Qt.Checked
            model: configPickerModel.configuration.species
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
            Layout.columnSpan: 2
            Layout.fillWidth: true
            title: "Element Colours"

            GridLayout {
                anchors.fill: parent
                columns: 3

                Repeater {
                    model: elementColours

                    Label {
                        required property color colour
                        required property string element
                        required property int index

                        Layout.column: 0
                        Layout.row: index
                        color: colour
                        text: element
                    }
                }
                Repeater {
                    model: elementColours

                    Button {
                        id: cb

                        required property color colour
                        required property string element
                        required property int index

                        Layout.column: 1
                        Layout.row: index
                        icon.source: "qrc:/DissolveIconsModule/palette.svg"

                        onClicked: {
                            colorDialog.open();
                        }

                        ColorDialog {
                            id: colorDialog

                            selectedColor: colour

                            onAccepted: {
                                elementColours.setData(elementColours.index(index, 0), selectedColor, Qt.UserRole + 2);
                            }
                        }
                    }
                }
                Repeater {
                    model: elementColours

                    Button {
                        Layout.column: 2
                        Layout.fillWidth: true
                        Layout.row: index
                        icon.source: "qrc:/DissolveIconsModule/trash.svg"

                        onClicked: elementColours.remove(symbol)
                    }
                }
                ElementComboBox {
                    id: elementBox

                }
                Button {
                    Layout.columnSpan: 2
                    Layout.fillWidth: true
                    icon.source: "qrc:/DissolveIconsModule/add.svg"

                    onClicked: {
                        elementColours.append(elementBox.currentText, Qt.rgba(1.0, 0.0, 1.0, 1.0));
                    }
                }
                Label {
                    text: "Defaults:"
                }
                Button {
                    text: "Atom"

                    onClicked: atomDialog.open()

                    ColorDialog {
                        id: atomDialog

                        selectedColor: root.defaultAtom

                        onSelectedColorChanged: root.defaultAtom = selectedColor
                    }
                }
                Button {
                    text: "Background"

                    onClicked: backgroundDialog.open()

                    ColorDialog {
                        id: backgroundDialog

                        selectedColor: root.background

                        onSelectedColorChanged: root.background = selectedColor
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
}
