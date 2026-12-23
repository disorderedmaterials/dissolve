qt_add_library(configuration_viewer STATIC)

qt6_add_qml_module(
  configuration_viewer
  URI
  "DissolveConfigurationViewer"
  VERSION
  1.0
  QML_FILES
  DissolveConfigurationViewer.qml
  ConfigPanel.qml
  SOURCES
  atomMesh.h
  atomMesh.cpp
  bondMesh.h
  bondMesh.cpp
  configurationModel.h
  configurationModel.cpp
  elementColourModel.h
  elementColourModel.cpp
  meshModel.h
  meshModel.cpp
)

find_package(Qt6 REQUIRED COMPONENTS Core)
target_include_directories(configuration_viewer PRIVATE ${PROJECT_SOURCE_DIR}/src ${Qt6Quick3D_INCLUDE_DIRS})
target_link_libraries(configuration_viewer PRIVATE Qt6::Core)
