import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Window {
    width: 720
    height: 731
    visible: true
    title: qsTr("nmgw entry")

    ColumnLayout {
        anchors.fill: parent
        spacing: 6

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            Text { text: "this entry id:" }    TextField { id: entryId;        text: cppTalk.entryId;          color: cppTalk.entryId        == text ? palette.text : "gray"; renderType: TextField.NativeRendering; Layout.fillWidth: true;}
            Text { text: "rendezvous IP:" }    TextField { id: rendezvousHost; text: cppTalk.rendezvousHost;   color: cppTalk.rendezvousHost == text ? palette.text : "gray"; renderType: TextField.NativeRendering; Layout.fillWidth: true;}
            Text { text: "port:" }             TextField { id: rendezvousPort; text: cppTalk.rendezvousPort;   color: cppTalk.rendezvousPort == text ? palette.text : "gray"; renderType: TextField.NativeRendering; Layout.fillWidth: true;}
        }

        Button {
            Layout.fillWidth: true
            text: "apply"
            onClicked: {
                cppTalk.entryId        = entryId.text
                cppTalk.rendezvousHost = rendezvousHost.text
                cppTalk.rendezvousPort = rendezvousPort.text
                cppTalk.applyStateRequested()
            }
        }

        GridLayout {
            Layout.fillWidth: true
            columns: 2
            Text { text: "rendezvous connectivity:" } Label { Layout.fillWidth: true; text: cppTalk.rendezvousConnectivity }
        }

        ListView {
            id: bridgesListView
            Layout.fillWidth: true
            Layout.fillHeight: true

            model: cppTalk.bridgesModel
            clip: true
            //interactive:false
            //Current item
            move: Transition {
                NumberAnimation { property: "y"; duration: 100 }
            }
            //Items to be exchanged
            moveDisplaced: Transition {
                NumberAnimation { property: "y"; duration: 250 }
            }
            delegate: Rectangle {
                id: bridgeDelegate

                width: ListView.view.width
                height: bridgeRow.implicitHeight
                border.color: palette.dark
                color: mouse_area.pressed ? palette.dark : palette.base
                z: mouse_area.pressed?10:1
                MouseArea {
                    id: mouse_area
                    anchors.fill: parent
                    //Prevent the event of being stolen by the view
                    preventStealing: true
                    onPositionChanged: {
                        //item in view position + mouse position in item, judge whether it is dragged to other item, if yes, exchange the two
                        var other_index = bridgesListView.indexAt(mouse_area.mouseX + bridgeDelegate.x, mouse_area.mouseY + bridgeDelegate.y);
                        if (other_index !== -1 && pressed) {
                            if (index !== other_index) {
                                cppTalk.bridgesModel.move(index, other_index);
                            }
                        }
                    }
                    onReleased: {
                        cppTalk.storeBridges();
                    }
                }
                RowLayout {
                    id: bridgeRow
                    anchors.left: parent.left
                    anchors.right: parent.right
                    spacing: 5
                    Rectangle {
                        height: enableCheckbox.height
                        width: height
                        color: "#00000000"
                        Rectangle {
                            anchors.centerIn: parent
                            height: parent.height * 0.8
                            width: parent.width * 0.8
                            color: palette.dark
                        }
                    }
                    TextField {
                        id: gateIdText
                        Layout.alignment: Qt.AlignVCenter
                        Layout.fillWidth: true
                        text: modelData.gateId
                        color: modelData.gateWorks ? "green" : palette.text
                        renderType: TextField.NativeRendering
                        readOnly: true
                    }
                    CheckBox {
                        id: enableCheckbox
                        Layout.alignment: Qt.AlignVCenter
                        checked: modelData.enabled
                        //text: "enable"
                        onClicked: {
                            modelData.enabled = checked
                            cppTalk.storeBridges();
                        }
                    }
                    TextField {
                        id: entrypointText
                        Layout.alignment: Qt.AlignVCenter
                        Layout.fillWidth: true
                        text: modelData.endpoint
                        color: {
                            if(modelData.endpointWorks)
                                return "green"
                            if(enableCheckbox.checked)
                                return "brown"
                            return palette.text
                        }
                        renderType: TextField.NativeRendering
                        readOnly: true
                    }
                    Text {
                        id: endpointSessionsText
                        Layout.alignment: Qt.AlignVCenter
                        text: modelData.endpointSessions
                        color: entrypointText.color
                    }
                    Button {
                        text: "del"
                        onClicked: {
                            cppTalk.bridgesModel.remove(index);
                            cppTalk.storeBridges();
                        }
                    }
                }
            }
        }
    }

    Connections {
        target: cppTalk
        function onEntryIdChanged() {
            entryId.text = cppTalk.entryId
        }
        function onRendezvousHostChanged() {
            rendezvousHost.text = cppTalk.rendezvousHost
        }
        function onRendezvousPortChanged() {
            rendezvousPort.text = cppTalk.rendezvousPort
        }
    }

    onClosing: cppTalk.closing()
}
